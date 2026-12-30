#include "Field.h"
#include "EscortPrivate.h"
#include "EscortTerrain.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPetFootprintTest,"Flux.Escort.Course",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FPetFootprintTest::RunTest(const FString&)
{
    using namespace Escort;
    struct FOpen
    {
        double Slope=0;
        bool Supported(FVector)const{return true;}
        bool Path(FVector,FVector)const{return true;}
        bool Fit(FVector,FVector B,FVector& Q)const{Q=B;Q.Z=Slope*Q.X;return true;}
        bool Pocket(FVector)const{return true;}
        bool Move(FVector A,FVector B,FVector& Q)const{return Fit(A,B,Q);}
        bool Obscures(FVector,double)const{return false;}
        bool Crowded(FVector)const{return false;}
        FVector Avoid(FVector,FVector)const{return FVector::ZeroVector;}
        double Toe(int,FVector P)const{return Slope*P.X;}
        void Refresh(){}
        void Probe(FVector,double,double,double){}
    };
    for(int Id=1;Id<=FieldPet::Count;++Id)
    for(int Hz:{20,30,60,120,240})
    {
        FOpen W;W.Slope=Id%2?.25:-.25;
        FCourse M;FSense X;X.Dt=1./Hz;X.Look=Face(0);
        for(int Step=0;Step<Hz*6;++Step)
        {
            X.Travel=Step<Hz*3?FVector(620,0,0):FVector::ZeroVector;
            X.Floor+=X.Travel*X.Dt;
            X.Floor.Z=X.Floor.X*W.Slope;
            X.Eye=X.Floor+Lift(160);
            M.Tick(W,X,Id);
            if(!M.Placed||FMath::Abs(M.Feet.Z-M.Feet.X*W.Slope)>.01||M.Speed>1511||
                M.Pose.Stride<0||M.Pose.Stride>1||M.Root.ContainsNaN())
            {
                AddError(TEXT("Footprint escaped sloped path"));return false;
            }
        }
        TestTrue(TEXT("Settle without warping"),M.Shown&&M.Pose.Settle>.93f&&M.Recoveries==0);
        X.Armed=true;
        X.Look=(M.Feet+Lift(EyeHeight(Id))-X.Eye).GetSafeNormal();
        TestFalse(TEXT("Never hide the reticle"),M.Tick(W,X,Id));
        X.Floor.X+=2400.;
        TestFalse(TEXT("Clear stale root on discontinuity"),M.Tick(W,X,Id));
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "PolarGallery.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "UObject/Package.h"

bool FluxPartnerRoom(AField& F,FEscortRuntime& R);

void FluxPetEscortTrial(AField& F,float Previous)
{
    struct FRun
    {
        TWeakObjectPtr<AField> Pawn;
        TWeakObjectPtr<AActor> Old;
        bool Finished=false,Images=false,Ramp=false;
        int32 Checks=0,Views=0,Low=0,Contacts=0,Climb=0,Apex=0,Drop=0,Walk=0;
        int32 Ticks=0,PeakQueries=0;
        double Us=0;
        float LastShot=-1,StopAt=-1;
    };
    static FRun S;
    if(S.Pawn.Get()!=&F||Previous<=0){S={};S.Pawn=&F;}
    if(S.Finished)return;
    const float Now=F.Clock,Dt=Now-Previous;
    const bool Partners=FParse::Param(FCommandLine::Get(),TEXT("FluxPartnerView"));
    auto* PC=Cast<APlayerController>(F.GetController());
    float Forward=0;
    bool Send=false;
    ON_SCOPE_EXIT
    {
        if(Send&&PC)
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                EKeys::Gamepad_LeftY,S.Finished?0.f:Forward,Dt,1,FPlatformTime::Cycles64()));
    };
    auto& R=F.PetEscort.State;
    auto Finish=[&](bool Passed,const TCHAR* Why)
    {
        S.Finished=true;F.TrialFail|=!Passed;
        if(F.TrialFail)
        {
            UE_LOG(LogTemp,Error,TEXT("PetEscort complete FAIL %s checks=%d t=%.3f pet=%d age=%.2f pos=%s root=%s idle=%.2f hits=%d vis=%d lane=%d"),
                Why,S.Checks,Now,F.Pets.Id,F.Age,*F.GetActorLocation().ToString(),
                R?*R->Motion.Root.ToString():TEXT("-"),R?R->Motion.Settle:0.,F.Pets.Contacts,
                R&&!R->Hidden,R?R->Motion.Route.Choice:-1);
        }
        else UE_LOG(LogTemp,Display,TEXT("PetEscort complete PASS checks=%d views=%d species=5 strikes=%d far=%d walk=%d slope=%d/%d/%d tickUs=%.2f peakQueries=%d saves=0 t=%.2f"),
            S.Checks,S.Views,S.Contacts,S.Low,S.Walk,S.Climb,S.Apex,S.Drop,S.Us/FMath::Max(1,S.Ticks),S.PeakQueries,Now);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Valid,const TCHAR* Why){++S.Checks;if(!Valid)Finish(false,Why);return Valid;};
    const auto* Flags=FCommandLine::Get();
    if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.Story&&PC&&
        F.P&&F.Eye&&!F.Dead&&Now<58.f&&!F.TrialFail&&!F.SaveFail&&F.P->GetOuter()==GetTransientPackage()&&
        !F.P->ReadOnly()&&!F.P->SaveRevision()&&FParse::Param(Flags,TEXT("FluxPetEscort"))&&
        FParse::Param(Flags,TEXT("NoGamepad"))&&FParse::Param(Flags,TEXT("RenderOffscreen")),
        TEXT("isolated trial or timeout")))return;
    Send=true;
    auto At=[&](float T){return Previous<T&&T<=Now;};
    auto View=[&](const TCHAR* Name)
    {
        if(!S.Images||Now-S.LastShot<.16f)return;
        const auto File=FString::Printf(TEXT("Escort%02d%s.png"),++S.Views,Name);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        S.LastShot=Now;
    };
    auto Stats=[&]()
    {
        if(!R)return;
        S.Us+=R->TickUs;S.Ticks+=R->Samples;S.PeakQueries=FMath::Max(S.PeakQueries,R->PeakQueries);
    };
    auto& P=*F.P;
    auto Live=[&](int32 Id)
    {
        return R&&R->Live()&&R->Species==Id&&!R->Hidden&&R->Motion.Placed&&
            !R->Actor->GetActorEnableCollision()&&!R->Actor->IsActorTickEnabled()&&
            !R->Mouth.ContainsNaN()&&(R->Mouth-R->Motion.Root).Size()<200.&&
            !F.PetEscort.Source(F).IsNearlyZero();
    };
    auto Begin=[&](int32 Id,bool Ascent)
    {
        F.Ready=true;P.CampaignSeed=F.Seed=757;P.Equipped=0;P.Level=8;
        P.Wave=Ascent?30:1;P.PetSlot=Id;
        P.PetTrees.Init(0,FieldPet::Count);P.PetXP.Init(0,FieldPet::Count);
        P.PetXP[Id-1]=FieldPet::Threshold(Id%2?6:12)-6;
        if(Ascent)PolarGallery::Restore44(P);
        F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
        F.Pets.Cooldown=F.Pets.Period=100;
        if(!Check(!R&&F.Pets.Id==Id&&F.Bots.Num()==1,TEXT("fresh sector, one target")))return false;
        auto& B=F.Bots[0];B.HP=B.Max=25000;B.Stun=100;B.Attack=99;
        B.Pos=B.Prev=F.Nav.OnFloor(FVector(2020,30,0));B.Turn=180;F.Anim(B,.016f,0);
        return true;
    };
    auto Settle=[&](FVector Place,FRotator Look)
    {
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(Look);
    };

    constexpr float Start=.30f,Length=6.60f;
    if(Now<Start)return;
    S.Images=FParse::Param(Flags,TEXT("FluxShots"));
    const int First=Partners?FieldPet::Rime:FieldPet::Faro;
    for(int Id=First;Id<First+5;++Id)
    {
        const float From=Start+(Id-First)*Length;
        if(Now<From||Now>=From+Length)continue;
        if(At(From)){if(!Begin(Id,false))return;}
        if(At(From+.59f))
        {
            if(!Check(Live(Id)&&R->Motion.Pose.Call>0,TEXT("entry visible and emitting")))return;
            TInlineComponentArray<UPrimitiveComponent*> Pieces;
            R->Actor->GetComponents(Pieces);
            if(!Check(Pieces.Num()>=12,TEXT("articulated parts bound")))return;
            if(Partners&&!Check(bool(R->Air)==Escort::Sky(Id)&&bool(R->Ground)!=Escort::Sky(Id)&&
               (Id!=FieldPet::Rime||Pieces.Num()==24)&&(Id!=FieldPet::Brim||Pieces.Num()==26)&&
               (Id!=FieldPet::Mica||Pieces.Num()==26)&&(Id!=FieldPet::Fin||Pieces.Num()==17)&&
               (Id!=FieldPet::Lux||Pieces.Num()==18),TEXT("new companion joint count and locomotion")))return;
            for(auto* Piece:Pieces)
                if(!Check(Piece&&Piece->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
                    !Piece->CanEverAffectNavigation()&&!Piece->GetGenerateOverlapEvents(),
                    TEXT("nonphysical rig geometry")))return;
            // Line of sight is rechecked at the actual shot without adding
            // a component to the player. The test wall exists for one query.
            auto* Screen=F.GetWorld()->SpawnActor<AActor>();
            if(!Check(IsValid(Screen),TEXT("test occluder")))return;
            auto* Box=NewObject<UBoxComponent>(Screen);
            Screen->SetRootComponent(Box);Box->InitBoxExtent(FVector(19.));
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetCollisionResponseToAllChannels(ECR_Ignore);
            Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Box->SetCanEverAffectNavigation(false);Box->RegisterComponent();
            Screen->SetActorLocation((F.Eye->GetComponentLocation()+R->Mouth)*.5);
            const bool Fallback=F.PetEscort.Source(F).IsNearlyZero();
            if(Partners)
            {
                // A short obstacle at the paws, or an intervening shutter
                // at wing height, must block this pose without a physics body.
                const auto Offset=Escort::Face(R->Motion.Yaw)*36.;
                const auto Height=Escort::Sky(Id)?R->Motion.Offset:12.;
                Box->SetBoxExtent(FVector(6,6,8));
                Screen->SetActorLocation(R->Motion.Feet+Offset+Escort::Lift(Height));
                if(!Check(!FluxPartnerRoom(F,*R),TEXT("partner sweep rejects obstacle")))return;
            }
            Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Screen->Destroy();
            if(!Check(Fallback&&Live(Id),TEXT("wall fallback and removal")))return;
            if(Partners&&!Check(FluxPartnerRoom(F,*R),TEXT("partner sweep clears after removal")))return;
        }
        if(At(From+1.30f))
        {
            if(!Check(Live(Id)&&R->Motion.Pose.Settle>.87f,TEXT("at rest")))return;
            View(TEXT("Rest"));
        }
        if(Now>=From+1.50f&&Now<From+2.92f)Forward=.82f;
        if(At(From+2.53f))
        {
            if(!Check(Live(Id)&&F.GetActorLocation().X>160&&R->Motion.Pose.Speed>115,TEXT("controller follow")))return;
            ++S.Walk;View(TEXT("Run"));
        }
        if(At(From+3.14f))F.Pets.Cooldown=.06f;
        if(At(From+3.45f)&&!Check(Live(Id)&&R->Motion.Pose.Wind>.1f,TEXT("aimed preparation")))return;
        if(At(From+3.71f))
        {
            if(!Check(Live(Id)&&R->Motion.Pose.Strike>0&&F.Pets.Assists==1&&F.Pets.Contacts==1&&
                !F.Bots.IsEmpty()&&F.Bots[0].HP<25000,TEXT("assist released")))return;
            ++S.Contacts;View(TEXT("Assist"));
        }
        if(At(From+4.05f))
        {
            if(!Check(Live(Id),TEXT("ready for tier upgrade")))return;
            S.Old=R->Actor;Stats();F.Pets.Credit(F,false);
        }
        if(At(From+4.34f))
        {
            if(!Check(Live(Id)&&!S.Old.IsValid()&&R->Motion.Pose.Joy>.3f&&
                R->Tier==(Id%2?1:2),TEXT("promotion rebind and joy")))return;
            if(Id==First)View(TEXT("Promotion"));
        }
        // Reproducible displacement comparable with a travel skill. The walk
        // and the later full bridge crossing are driven by controller events.
        if(At(From+4.84f))
        {
            const auto Here=F.GetActorLocation();
            Settle(Here-FVector(FMath::Min(610.,Here.X+50.),0,0),FRotator::ZeroRotator);
        }
        if(At(From+4.94f))
        {
            if(!Check(R&&R->Motion.Pose.Low,TEXT("far detail threshold")))return;
            ++S.Low;if(Id==First+3)View(TEXT("Distance"));
        }
        if(At(From+5.75f))
        {
            if(!Check(Live(Id)&&!R->Motion.Pose.Low,TEXT("catch-up and high detail")))return;
            S.Old=R->Actor;Stats();
            P.PetSlot=0;F.Pets.Sync(F);
        }
        if(At(From+6.04f)&&!Check(!R&&!S.Old.IsValid()&&F.PetEscort.Source(F).IsNearlyZero(),TEXT("clean dismissal")))return;
        return;
    }
    if(!S.Ramp)
    {
        if(!Begin(First,true))return;
        if(!Check(!F.Nav.Spans.IsEmpty()&&!F.Nav.Layered(),TEXT("authored incline")))return;
        const auto& Span=F.Nav.Spans[0];
        Settle(Span.At(-Span.Outer()-205,0,99),FRotator(0,Span.Vertical?90:0,0));
        S.Ramp=true;return;
    }
    if(S.StopAt<0)
    {
        const auto& Span=F.Nav.Spans[0];
        const auto Walk=Span.Local(F.GetActorLocation());
        if(Walk.X<Span.Outer()+78.)Forward=.85f;
        else S.StopAt=Now;
        if(!R||!R->Motion.Placed||R->Hidden)return;
        const auto& D=R->Motion;
        const auto U=Span.Local(D.Feet);
        const auto Ground=F.Nav.OnFloor(D.Feet);
        if(!Check(FMath::Abs(D.Feet.Z-Ground.Z)<22&&D.Pose.Speed<1512&&
            FMath::Abs(D.Roll)<=8.01&&FMath::Abs(D.Pitch)<=8.01,TEXT("slope registration")))return;
        if(U.Z>120&&U.Z<264&&U.X<0&&D.Pitch>3)
        {
            if(!S.Climb)View(TEXT("Rise"));
            ++S.Climb;
        }
        if(U.Z>348&&FMath::Abs(U.X)<250)++S.Apex;
        if(U.Z>95&&U.Z<258&&U.X>0&&D.Pitch< -3)++S.Drop;
        return;
    }
    if(Now<S.StopAt+.35f)return;
    if(At(S.StopAt+.35f))
    {
        if(!Check(S.Climb>1&&S.Apex>1&&S.Drop>1&&S.Walk==5&&S.Contacts==5&&S.Low==5,TEXT("full traversal")))return;
        if(!Check(R&&R->Live(),TEXT("actor before hide")))return;
        Stats();S.Old=R->Actor;F.Menu=F.HeroPage=true;
    }
    if(At(S.StopAt+.55f))
    {
        if(!Check(R&&R->Hidden&&F.PetEscort.Source(F).IsNearlyZero(),TEXT("inspect mask")))return;
        F.Menu=F.HeroPage=false;F.ReturnHome();
        if(!Check(!R&&!S.Old.IsValid(),TEXT("return home cleanup")))return;
    }
    if(Now>S.StopAt+.96f)Finish(!S.Images||S.Views==18,TEXT("frame count"));
}
#endif
