#include "Field.h"
#include "ImpactRig.h"
#include "Campaign.h"

#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace ImpactCheck
{
struct FSequence
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<AActor> Killed[3];
    int32 Scene=0,Views=0,Removed=0,Samples=0;
    float Start=0,Shot=0,Before=0;
    bool Ready=false,Fired=false,Down=false,Stopped=false;
};
static constexpr int32 Roles[][3]={
    {0,-1,-1},{1,2,7},{9,10,15},{16,18,19},{1,15,19},{9,7,18},{2,-1,-1},{7,-1,-1},{16,-1,-1}};
static constexpr const TCHAR* Names[]={
    TEXT("Rest"),TEXT("Squad"),TEXT("Deck"),TEXT("Ramp"),TEXT("Middle"),TEXT("Distant"),TEXT("Calm"),TEXT("Crest"),TEXT("Toe")};
static_assert(UE_ARRAY_COUNT(Roles)==UE_ARRAY_COUNT(Names));

static bool CheckPose(const FWreck& W,bool Legacy,int32 Tier,bool Slope,bool Raised,bool Seam)
{
    if(!IsValid(W.Body))return false;
    if(Legacy)return !W.Fall.IsValid();
    if(!W.Fall||W.Fall->Start.Tier!=Tier)return false;
    const auto& R=*W.Fall;
    const auto WorldUp=W.Body->GetActorUpVector();
    const auto Normal=R.Plane.RotateVector(FVector::UpVector);
    if(Seam!=R.Seam)return false;
    if(W.Age>=(Seam?.68f:.2f))
    {
        if(!WorldUp.Equals(Normal,.0001)||R.Tilt!=(Slope||Seam))return false;
        if(Slope&&!FMath::IsNearlyEqual(Normal.Size2D(),.3/FMath::Sqrt(1.09),.0001))return false;
        if(Raised&&!FMath::IsNearlyEqual(R.FloorPivot.Z,Highline::Rise,.1))return false;
    }
    if(W.Age>ImpactMotion::Duration(R.Start.Type))
    {
        if(!R.Settled||R.Level!=0)return false;
        if(auto* Lamp=R.Signal.Get())
        {
            const auto Dim=Lamp->K2_GetVectorParameterValue(TEXT("Color"));
            if(Dim.R+Dim.G+Dim.B>(R.Initial.R+R.Initial.G+R.Initial.B)*.05f)return false;
        }
        // Both ankle pivots should be 10 local centimetres over the plane.
        if(Tier==0)
        {
            for(int32 I:{8,9})
            {
                auto* Boot=R.Part[I].Get();
                if(!Boot)return false;
                const double Above=FVector::DotProduct(Boot->GetComponentLocation()-R.FloorPivot,WorldUp);
                if(FMath::Abs(Above-10*W.Body->GetActorScale3D().Z)>.05)return false;
            }
        }
    }
    for(int32 I=0;I<SightlineVisual::Count(Tier);++I)
    {
        auto* Part=R.Part[I].Get();
        if(!Part||!Part->IsRegistered()||Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
            Part->GetComponentTransform().ContainsNaN())return false;
    }
    return true;
}
}

// Measured only in the offscreen trial, in stance and at the rest marker.
// Check actual component transforms and vertices, independent of the rig solver.
static double ImpactClearance(const FFluxNav& Nav,AActor* Body)
{
    double Gap=1.e6;
    TInlineComponentArray<UProceduralMeshComponent*> Pieces;
    Body->GetComponents(Pieces);
    for(auto* M:Pieces)
    {
        if(!IsValid(M)||!M->IsRegistered())continue;
        const FTransform T=M->GetComponentTransform();
        for(int32 I=0;I<M->GetNumSections();++I)
        {
            if(const auto* Section=M->GetProcMeshSection(I))
            {
                for(const auto& Vertex:Section->ProcVertexBuffer)
                {
                    const FVector Point=T.TransformPosition(FVector(Vertex.Position));
                    Gap=FMath::Min(Gap,Point.Z-Nav.OnFloor(Point).Z);
                }
            }
        }
    }
    return Gap;
}

// The trial owns its disposable profile. Freeze steering to present matched
// silhouettes while running Shoot, Damage, Anim and normal wreck expiry.
void FluxImpactTrial(AField& F,float Previous)
{
    using namespace ImpactCheck;
    static FSequence S;
    if(S.Owner.Get()!=&F){S=FSequence{};S.Owner=&F;}
    if(S.Stopped)return;
    const bool Legacy=ImpactRig::Classic();
    const bool Photos=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Finish=[&](const TCHAR* Error)
    {
        S.Stopped=true;
        if(Error)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Impact FAIL %s scene=%d t=%.3f alive=%d wrecks=%d"),Error,S.Scene,F.Clock,F.Bots.Num(),F.Wrecks.Num());
        }
        else UE_LOG(LogTemp,Display,TEXT("Impact complete PASS legacy=%d views=%d removed=%d sampled=%d"),int32(Legacy),S.Views,S.Removed,S.Samples);
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||!PC||!F.Eye||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Finish(TEXT("requires isolated offscreen trial"));return;}
    if(F.Clock>32){Finish(TEXT("timeout"));return;}
    F.Ready=true;F.Wait=.35f;
    if(F.Clock<.18f)return;
    if(S.Scene==int32(UE_ARRAY_COUNT(Roles)))
    {
        Finish(S.Removed==19&&S.Views==17&&S.Samples>=60?nullptr:TEXT("missing views or cleanup"));
        return;
    }
    auto Snap=[&](const TCHAR* Label)
    {
        ++S.Views;
        const FString Name=FString(Legacy?TEXT("OldImpact"):TEXT("Impact"))+Label;
        if(Photos)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("Impact view=%s scene=%d age=%.3f"),*Name,S.Scene,F.Wrecks.Num()?F.Wrecks[0].Age:0.f);
    };
    const float Dt=F.Clock-Previous;
    const int32 V=S.Scene,Count=Roles[V][1]<0?1:3,Tier=V==4?1:V==5?2:0;
    if(!S.Ready)
    {
        if(V==2)
        {
            // Find the actual modern selection, independent of an older layout era.
            int32 Wave=1;
            while(Wave<=900&&(FluxRun::SummitSlot(F.Seed,Wave)!=INDEX_NONE||
                  FluxFreshDistrictName(F.Seed,Wave)!=TEXT("Kestrel Dam")))++Wave;
            if(Wave>900){Finish(TEXT("no raised sector"));return;}
            F.P->CacheWave=0;F.P->Wave=Wave;F.Sector();F.Ready=true;F.Wait=.35f;
            if(F.District!=TEXT("Kestrel Dam")||!F.Nav.Spans.Num()){Finish(TEXT("missing ramp"));return;}
        }
        for(auto& Bot:F.Bots)if(IsValid(Bot.Actor))Bot.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Spawn=999;F.Left=80;F.Anomaly=0;
        F.HasBoss=F.BossPending=F.SavePending=false;
        F.Fire=F.Reload=F.Swap=F.Kick=F.ToastTime=0;
        F.Tune[6]=V==6?0.f:1.f;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
        F.Weapon->SetHiddenInGame(true,true);
        const double Depth=Count==1?322.:V==4?640.:V==5?900.:458.;
        auto Site=[&](double Side,bool Viewer)->FVector
        {
            if(V<2)return FVector(Viewer?0:Depth,Side,0);
            const auto& Span=F.Nav.Spans[0];
            const double X=V==7?Span.HalfDeck():V==8?Span.Outer():V==3?(Span.HalfDeck()+Span.Outer())*.5:0.;
            return F.Nav.OnFloor(Span.At(X-(Viewer?Depth:0.),Side,0));
        };
        const FVector Viewer=Site(0,true);
        F.SetActorLocation(Viewer+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Site(0,false)+FVector(0,0,100)-F.Eye->GetComponentLocation()).Rotation());
        for(int32 I=0;I<Count;++I)
        {
            F.AddBot(Roles[V][I]);
            if(F.Bots.Num()!=I+1){Finish(TEXT("spawn"));return;}
            auto& B=F.Bots[I];
            B.Pos=B.Prev=Site(Count==1?0.:(I-1)*212.,false);
            B.Turn=float((Viewer-B.Pos).Rotation().Yaw)+(I==1?-25.f:33.f);
            B.Variant=0;B.HP=B.Max=2000;B.Attack=90;
            B.Strike=B.Dash=B.Guard=B.Flash=B.Stun=0;
            B.WindMax=.8f;B.Wind=V==1?.07f:0.f;
            B.Phase=.75f+I;B.Stride=.7f;B.Lock=F.GetActorLocation();
            if(!SightlineVisual::Retier(B,Tier)){Finish(TEXT("missing rig"));return;}
            F.Anim(B,0.f,0.f);
            if(!F.Nav.Walkable(B.Pos)||!B.Actor->GetActorLocation().Equals(B.At(85),.1))
            {Finish(TEXT("pose or clearance"));return;}
            if(V==2||V==3)
            {
                FHitResult FloorHit;
                const FCollisionQueryParams Params(NAME_None,false,&F);
                if(!F.GetWorld()->LineTraceSingleByChannel(FloorHit,B.Pos+FVector(0,0,245),
                    B.Pos-FVector(0,0,105),ECC_Visibility,Params)||!F.GetCharacterMovement()->IsWalkable(FloorHit)||
                    FMath::Abs(FloorHit.ImpactPoint.Z-B.Pos.Z)>1.)
                {Finish(TEXT("raised actor physics support"));return;}
            }
        }
        if(V==3||V==7||V==8)
        {
            for(const auto& B:F.Bots)
            {
                const double Gap=ImpactClearance(F.Nav,B.Actor);
                UE_LOG(LogTemp,Display,TEXT("Impact live contact scene=%d role=%d rate=%.3f cm=%.3f"),
                    V,B.Type,B.Sight.FeetSurface.Rate,Gap);
                if(!Legacy&&(!FMath::IsFinite(Gap)||B.Sight.FeetSurface.Rate<.24f||Gap<-.25||Gap>2.))
                {Finish(TEXT("live stance on ramp"));return;}
            }
            Snap(V==3?TEXT("Climb"):V==7?TEXT("Brow"):TEXT("Entry"));
        }
        S.Start=F.Clock;S.Ready=true;
        return;
    }
    const float T=F.Clock-S.Start;
    if(!S.Down)
    {
        if(F.Bots.Num()!=Count){Finish(TEXT("population"));return;}
        if(!V)
        {
            auto& B=F.Bots[0];
            if(!S.Fired)
            {
                if(T<.18f)return;
                Snap(TEXT("Stance"));
                S.Fired=true;S.Shot=F.Clock;S.Before=B.HP;
                return;
            }
            if(S.Before>0)
            {
                PC->SetControlRotation((B.At(112)-F.Eye->GetComponentLocation()).Rotation());
                F.Aim=1.f;
                F.Shoot();F.Aim=0;
                if(F.Bots.Num()!=1||B.HP>=S.Before||B.HP<=0||B.Sight.Pulse.Active()==Legacy)
                {Finish(TEXT("real rifle response"));return;}
                S.Shot=F.Clock;S.Before=0;
            }
            const float Elapsed=F.Clock-S.Shot;
            const FVector Before=Wildhunt::Sample(B,3).Center;
            B.Flash=FMath::Max(0.f,.13f-Elapsed);
            F.Anim(B,Elapsed==0?0.f:Dt,0.f);
            if(!Before.Equals(Wildhunt::Sample(B,3).Center,.001))
            {Finish(TEXT("target drift"));return;}
            if(Elapsed>=.049f&&S.Views==1)Snap(TEXT("Hit"));
            if(Elapsed>=.23f&&S.Views==2)Snap(TEXT("Recover"));
            if(Elapsed<.39f)return;
            if(B.Sight.Pulse.Active()){Finish(TEXT("stale impulse"));return;}
        }
        else if(T<.2f)return;
        for(int32 I=Count-1;I>=0;--I)
        {
            const auto& B=F.Bots[I];
            S.Killed[I]=B.Actor;
            const auto Torso=B.Sight.Part[4]->GetComponentTransform();
            F.Damage(I,B.Max*3,I!=1);
            if(F.Bots.Num()!=I||!F.Wrecks.Num()){Finish(TEXT("lethal handoff"));return;}
            const auto& W=F.Wrecks.Last();
            if(W.Body!=S.Killed[I].Get()||W.Fall.IsValid()==Legacy){Finish(TEXT("fall selection"));return;}
            if(!Legacy&&(!W.Fall->Part[4].IsValid()||!Torso.Equals(W.Fall->Part[4]->GetComponentTransform(),.001)))
            {Finish(TEXT("pose snap"));return;}
        }
        S.Down=true;
        return;
    }
    if(!F.Wrecks.Num())
    {
        for(int32 I=0;I<Count;++I)if(S.Killed[I].IsValid()){Finish(TEXT("leaked actor"));return;}
        S.Removed+=Count;S.Ready=S.Down=false;++S.Scene;
        return;
    }
    if(F.Wrecks.Num()!=Count){Finish(TEXT("partial expiry"));return;}
    const float Age=F.Wrecks[0].Age;
    for(auto& W:F.Wrecks)
    {
        if(!CheckPose(W,Legacy,Tier,V==3,V==2,V>=7)){Finish(TEXT("geometry, lamp or floor"));return;}
        ++S.Samples;
    }
    if(V==0&&Age>=.12f&&S.Views==3)Snap(TEXT("Transfer"));
    if(V==0&&Age>=.29f&&S.Views==4)Snap(TEXT("Plant"));
    if(Age>=.68f&&S.Views==V+5+int32(V>=3)+int32(V>=7)+int32(V>=8))
    {
        for(const auto& W:F.Wrecks)
        {
            const double Gap=ImpactClearance(F.Nav,W.Body);
            UE_LOG(LogTemp,Display,TEXT("Impact contact scene=%d tier=%d at=%.3f cm=%.3f"),V,Tier,Age,Gap);
            if(!FMath::IsFinite(Gap)||(Legacy?Gap> -10.:FMath::Abs(Gap)>1.))
            {Finish(TEXT("mesh contact"));return;}
        }
        Snap(Names[V]);
    }
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxImpactMotionTest,"Flux.Studio.Impact",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxImpactMotionTest::RunTest(const FString&)
{
    using namespace ImpactMotion;
    TestTrue(TEXT("Airborne and boss exclusion"),Role(3)<0&&Role(11)<0&&Role(20)<0&&Role(32)<0);
    FResponse Pulse;
    Pulse.Catch(.13f,false,false,true);
    TestEqual(TEXT("Continuous onset"),Pulse.Read(),0.f);
    Pulse.Step(.05f,false);
    const float Peak=Pulse.Read();
    Pulse.Catch(.9f,true,false,true);
    TestEqual(TEXT("Chained hit"),Pulse.Read(),Peak);
    Pulse.Step(.016f,true);
    TestFalse(TEXT("Tell takes priority"),Pulse.Active());
    const auto Grade=Fit(80,-24,24,0,0);
    const auto Edge=Fit(80,-512,0,0,0);
    TestTrue(TEXT("Reject lower deck"),Grade.X==.3f&&Edge.X==0&&Edge.Raise==0);
    for(int Type:{0,1,2,7,9,10,15,16,18,19})for(int Tier:{0,1,2})
    for(int Hz:{20,30,60,90,120,144,240})for(bool Wall:{false,true})
    {
        FStart Src;
        Src.Type=Type;Src.Tier=Tier;Src.Compact=Wall;
        Src.Calm=Hz==30;Src.Hard=true;
        const SightlineMotion::FInput Input={Type,Tier,.72f,.88f,.5f,.13f,.9f,0,0,0,-8,-1};
        if(Type<=2)SightlineMotion::Evaluate(Input,Src.J);
        else BattalionMotion::Evaluate(Input,0,0,Src.J);
        SightlineMotion::FJoint Rest[12];
        Pose(Src,.84f,Rest);
        for(int Frame=0;Frame<=int(.84f*Hz);++Frame)
        {
            const float Time=float(Frame)/Hz;
            SightlineMotion::FJoint J[12];
            Pose(Src,Time,J);
            if(!Frame&&FMemory::Memcmp(Src.J,J,sizeof(J[0])*SightlineVisual::Count(Tier))!=0)
                return TestTrue(TEXT("Initial pose"),false);
            if(Time>=Duration(Type)&&FMemory::Memcmp(Rest,J,sizeof(J[0])*SightlineVisual::Count(Tier))!=0)
                return TestTrue(TEXT("Rest must stay planted"),false);
            if(!Tier)
            {
                for(int K:{0,1})
                {
                    const auto Shin=At(J[6+K],0,0,-42);
                    const auto& Heel=J[8+K];
                    const double Error=FVector(Shin.X-Heel.X,Shin.Y-Heel.Y,Shin.Z-Heel.Z).Size();
                    if(!FMath::IsFinite(Error)||Error>.1||Heel.Z< -75.01f)
                        return TestTrue(TEXT("Ankle separation"),false);
                }
            }
        }
    }
    return true;
}
#endif
