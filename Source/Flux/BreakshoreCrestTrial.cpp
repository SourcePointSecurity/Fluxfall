#include "BreakshoreCrest.h"
#include "Field.h"
#include "Tactics.h"
#include "Wildhunt.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCrestMotion,"Flux.Breakshore.Crests",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxCrestMotion::RunTest(const FString&)
{
    namespace C=BreakshoreCrest;
    int Seats=0,Moves=0;
    for(int Type=0;Type<40;++Type){
        const int Key=C::Index(Type);
        if(Key<0)continue;
        if(Key>=C::Kinds||C::Roles[Key]!=Type)return TestTrue(TEXT("Crest assignment"),false);
        ++Seats;
        for(int K=0;K<2;++K)for(bool Still:{false,true}){
            C::FInput I{};I.Type=Type;I.Alternation=1;
            const auto Rest=C::Pose(I,0,Still,K);
            I.Clock=4;I.Phase=2;
            const auto Drift=C::Pose(I,0,Still,K);
            if(Still&&(Drift.Pitch!=Rest.Pitch||Drift.Roll!=Rest.Roll||Drift.Z!=Rest.Z))
                return TestTrue(TEXT("Reduced motion suppresses idle sway"),false);
            I.Wind=1;
            const auto Tell=C::Pose(I,0,Still,K);
            I.Wind=0;I.Strike=.34f;
            const auto Cast=C::Pose(I,0,Still,K);
            if(Tell.Pitch!=Cast.Pitch||Tell.Z!=Cast.Z||Tell.Roll!=Cast.Roll||Tell.Yaw!=Cast.Yaw)
                return TestTrue(TEXT("Continuous attack hand-off"),false);
            if(FMath::Abs(Rest.Pitch-Tell.Pitch)+FMath::Abs(Rest.Z-Tell.Z)+FMath::Abs(Rest.Roll-Tell.Roll)+
                FMath::Abs(Rest.Yaw-Tell.Yaw)<10.f)return TestTrue(TEXT("Readable tell"),false);
            for(int J=0;J<241;++J){
                I.Strike=.34f*(1.f-float(J)/240.f);
                if(!J)I.Stun=.4f;
                else I.Stun=0;
                const auto P=C::Pose(I,0,Still,K);
                if(!FMath::IsFinite(P.Pitch)||!FMath::IsFinite(P.Roll)||!FMath::IsFinite(P.Yaw)||
                    FMath::Abs(P.Y)<16||FMath::Abs(P.Y)>26||P.Z<2||P.Z>26)return TestTrue(TEXT("Finite gimbal travel"),false);
                ++Moves;
            }
        }
    }
    return TestTrue(TEXT("Six distinct roles in full and reduced motion"),Seats==C::Kinds&&Moves==C::Kinds*4*241);
}
#endif

#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace FluxContact {bool Path(AField*,FVector,FVector);void Tell(AField*,const FHostile&,float);}
namespace BreakshoreCrest
{
namespace Rehearsal
{
struct FRun
{
    TWeakObjectPtr<AField> Owner;
    FVector Stand=FVector::ZeroVector;
    FTransform Home[2],Raised[2];
    int Seat=0,Checks=0,Visible=0,Draws=0,Views=0,Signals=0,Tells=0,Releases=0,Stuns=0,Tiers=0,Joints=0;
    bool Ready=false,Done=false,Placed=false,Told=false,Shown=false;
    float Elapsed=0;
};
static void Reset(AField& F)
{
    for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
    F.Bots.Reset();F.ClearHazards();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
    F.HP=F.P->MaxHP();F.SinceHit=6;
    F.Shield=F.Evade=F.ToastTime=F.Bind=F.Fire=F.Reload=F.Swap=0;
}
static bool Cost(AField& F,FRun& R)
{
    // Give the production allocator nine contenders and exercise every
    // transitional frame. Each visible extra section is one base-pass draw.
    const auto Aim=F.GetControlRotation().Vector().GetSafeNormal2D();
    const auto Spot=F.GetActorLocation();
    for(int J=0;J<9;++J){
        F.AddBot(Roles[(J+1)%Kinds]);
        if(F.Bots.Num()!=J+1)return false;
        auto& B=F.Bots.Last();
        B.Pos=Spot+Aim*(240.+30.*J);B.Pos.Z=Spot.Z-85;
        if(B.Sight.Tier<0)return false;
    }
    for(int J=0;J<36;++J){
        F.LodTimer=0;SightlineVisual::Balance(F,.12f);
        int Living=0,Extra=0;
        for(auto& B:F.Bots){
            Living+=int(!B.Sight.Tier);
            for(auto* Piece:B.Sight.Crest){
                if(IsValid(Piece)!=(!B.Sight.Tier))return false;
                if(Piece)Extra+=Piece->GetNumSections();
            }
        }
        if(Living>4||Extra>8||Extra!=Living*2)return false;
        R.Visible=FMath::Max(R.Visible,Living);R.Draws=FMath::Max(R.Draws,Extra);
        if(J==17)for(int I=0;I<4;++I)F.Bots[I].Pos+=Aim*2400.;
    }
    return R.Visible==4&&R.Draws==8;
}
static bool Place(AField& F,FHostile& B)
{
    const FVector Eye=F.GetActorLocation();
    const float Distance=B.Type==0?132.f:B.Type==2?222.f:B.Flying()?458.f:372.f;
    const auto Ground=F.Nav.OnFloor(Eye);
    for(int K=0;K<24;++K){
        const auto Axis=FRotator(0.,K*15.,0.).Vector();
        const auto Spot=F.Nav.OnFloor(Eye+Distance*Axis);
        if(FMath::Abs(Ground.Z-Spot.Z)>10||!F.Nav.Walkable(Spot)||
            !FluxContact::Path(&F,Spot+FVector(0,0,45),Eye)||!FluxContact::Path(&F,Spot+FVector(0,0,185+B.Lift),Eye))continue;
        B.Pos=B.Prev=Spot;B.Lock=Eye;B.Turn=float((Eye-Spot).Rotation().Yaw);
        B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
        return true;
    }
    return false;
}
static bool Bound(const FHostile& B)
{
    auto* Head=B.Sight.Part[5];
    const auto Sample=Wildhunt::Sample(B,3);
    if(!IsValid(Head)||!Sample.Critical||!Sample.Center.Equals(B.At(164),.01)||
        FMath::Abs(Sample.Radius-28*B.Scale)>.01||!B.Sight.Signal.IsValid())return false;
    const auto Eye=Head->GetComponentTransform().TransformPosition(FVector(18,0,13));
    if(FVector::Dist(Eye,Sample.Center)>=Sample.Radius)return false;
    int Signals=0;
    for(int J=0;J<Head->GetNumSections();++J)if(Head->GetMaterial(J)==B.Sight.Signal.Get()){
        auto* Section=Head->GetProcMeshSection(J);
        if(!Section||Section->ProcIndexBuffer.Num()<=24*3)return false;
        ++Signals;
    }
    for(auto* P:B.Sight.Crest){
        if(!IsValid(P)||P->GetAttachParent()!=Head||P->GetOwner()!=B.Actor||
            !P->IsRegistered()||!P->IsVisible()||P->GetComponentTransform().ContainsNaN()||
            P->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
            P->GetNumSections()!=1||!P->GetMaterial(0))return false;
        const auto* Mesh=P->GetProcMeshSection(0);
        if(!Mesh||Mesh->bEnableCollision||Mesh->ProcIndexBuffer.Num()<600||Mesh->ProcIndexBuffer.Num()>1440)return false;
    }
    return Signals==1;
}
static bool Rebuild(AField& F,FHostile& B,FRun& R)
{
    auto* Root=B.Limb[0];
    TWeakObjectPtr<UProceduralMeshComponent> Earlier;
    for(int Tier:{0,2,1,0,1,0}){
        if(!SightlineVisual::Retier(B,Tier)||B.Limb[0]!=Root||B.Sight.Tier!=Tier)return false;
        F.Anim(B,.016f,0);
        if(Tier){
            if(Earlier.IsValid()||B.Sight.Crest[0]||B.Sight.Crest[1])return false;
        }else{
            if(!Bound(B))return false;
            Earlier=B.Sight.Crest[0];
        }
        ++R.Tiers;
    }
    ++R.Signals;
    for(int K=0;K<2;++K){R.Home[K]=B.Sight.Crest[K]->GetRelativeTransform();++R.Joints;}
    B.Stun=.4f;F.Anim(B,.016f,0);
    for(int K=0;K<2;++K)if(R.Home[K].Equals(B.Sight.Crest[K]->GetRelativeTransform(),.002))return false;
    ++R.Stuns;B.Stun=0;
    F.Anim(B,.016f,0);
    return Bound(B);
}
}
void Trial(AField& F,float Previous)
{
    static Rehearsal::FRun R;
    if(Previous<=0||R.Owner.Get()!=&F){R={};R.Owner=&F;}
    if(R.Done)return;
    const auto* Args=FCommandLine::Get();
    const bool Film=FReel::Filming(),Screens=!Film&&FParse::Param(Args,TEXT("FluxShots"));
    auto* PC=Cast<APlayerController>(F.GetController());
    auto End=[&](bool Valid){
        R.Done=true;F.TrialFail|=!Valid;
        UE_LOG(LogTemp,Display,TEXT("CrestTrial complete %s foes=%d joints=%d signals=%d tells=%d releases=%d stuns=%d tiers=%d active=%d draws=%d views=%d checks=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.Seat,R.Joints,R.Signals,R.Tells,R.Releases,R.Stuns,R.Tiers,R.Visible,R.Draws,R.Views,R.Checks,F.P?int(F.P->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* Reason){
        ++R.Checks;
        if(!OK){
            UE_LOG(LogTemp,Error,TEXT("CrestTrial FAIL %s role=%d elapsed=%.3f bodies=%d tiers=%d joints=%d"),
                Reason,R.Seat,R.Elapsed,F.Bots.Num(),R.Tiers,R.Joints);
            End(false);
        }
        return OK;
    };
    auto View=[&](const TCHAR* Label){
        ++R.Views;
        if(Screens)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Crest%02d_%s.png"),Roles[R.Seat],Label),false,false);
    };
    if(!Check(F.TrialMode&&F.Test&&!F.Automation&&!F.Practice&&!F.Proof.Active&&F.P&&PC&&F.Eye&&
        F.P->GetOuter()==GetTransientPackage()&&!F.SaveFail&&!F.P->SaveRevision()&&!F.TrialFail&&
        FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&F.Clock<80.f,
        TEXT("isolated disposable field")))return;
    F.Ready=true;F.Menu=false;F.Wait=.45f;
    if(F.Clock<.32f||(Screens&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
    if(!R.Ready){
        auto& P=*F.P;
        P.Wave=3;F.Seed=P.CampaignSeed=757;F.Sector();F.Wait=.45f;
        F.Opening.Active=false;F.Left=100;F.Spawn=999;F.HasBoss=F.BossPending=false;
        F.GetCharacterMovement()->StopMovementImmediately();F.GetCharacterMovement()->DisableMovement();
        F.EnemyMotion.Active=false;F.Age=3.f;F.Aim=1;F.Tune[6]=1;
        R.Stand=F.GetActorLocation();F.Nav.Update(R.Stand);
        Rehearsal::Reset(F);
        if(!Check(Rehearsal::Cost(F,R),TEXT("bounded close-rig sections across nine seats")))return;
        Rehearsal::Reset(F);R.Ready=true;
        return;
    }
    if(R.Seat==Kinds){
        End(R.Tells==Kinds&&R.Releases==Kinds&&R.Stuns==Kinds&&R.Joints==2*Kinds&&R.Signals==Kinds&&
            R.Tiers==6*Kinds&&R.Views==2*Kinds&&R.Visible==4&&R.Draws==8);return;
    }
    if(!R.Placed){
        Rehearsal::Reset(F);
        F.SetActorLocation(R.Stand);
        F.AddBot(Roles[R.Seat]);
        if(!Check(F.Bots.Num()==1&&F.Bots[0].Sight.Tier>=0&&F.Bots[0].Type==Roles[R.Seat],TEXT("ordinary opponent")))return;
        auto& B=F.Bots[0];B.HP=B.Max=10000.f;B.Pattern=0;B.Variant=0;
        B.Wind=B.Stun=B.Flash=B.Guard=B.Stride=B.Strike=B.Dash=0;B.Attack=40;
        if(!Check(Rehearsal::Place(F,B),TEXT("clear firing lane")))return;
        if(!Check(Rehearsal::Rebuild(F,B,R),TEXT("head, weak point, signal, attachment, stun or tier retirement")))return;
        R.Told=R.Shown=false;R.Placed=true;R.Elapsed=0;
    }
    const float Dt=FMath::Clamp(F.Clock-Previous,.001f,.05f);
    F.Age+=Dt;F.SinceHit+=Dt;R.Elapsed+=Dt;F.HP=F.P->MaxHP();
    auto& B=F.Bots[0];
    B.Strike=FMath::Max(0.f,B.Strike-Dt);
    // Hold the actor on its mark. Use the game's actual tell duration,
    // release, projectiles, blast countdown, recoil and hit processing.
    if(B.Wind<=0&&((B.Pattern==0&&R.Elapsed>.86f)||(Film&&B.Pattern==1&&R.Elapsed>3.12f))){
        B.Wind=B.WindMax=FluxTactics::Warning(B.Type);
        B.Lock=F.GetActorLocation();
    }
    if(B.Wind>0){
        const float Before=B.Wind;
        B.Wind=FMath::Max(0.f,B.Wind-Dt);
        if(B.Wind>0)FluxContact::Tell(&F,B,Before);
        else{
            const int Old=B.Pattern;
            F.EnemyAttack(B);
            const int Shots=B.Type==20?3:(B.Type==1||B.Type==3?1:0);
            const int Rings=B.Type==8||B.Type==2?1:0;
            if(!Check(B.Pattern==Old+1&&B.Strike>0&&F.Bolts.Num()>=Shots&&F.Zones.Num()>=Rings,TEXT("live release")))return;
            if(!Old)++R.Releases;
        }
    }
    F.Anim(B,Dt,0);F.UpdateFX(Dt);
    if(!Check(Rehearsal::Bound(B),TEXT("critical volume during movement")))return;
    const FVector Center=B.At(B.Flying()?132:127);
    const FVector Camera=F.Eye->GetComponentLocation();
    PC->SetControlRotation((Center-Camera).Rotation());
    const float Half=FMath::RadiansToDegrees(FMath::Atan(190.f*B.Scale/FMath::Max(100.f,float(FVector::Dist(Center,Camera)))));
    F.Eye->SetFieldOfView(FMath::Clamp(2.f*Half,35.f,113.f));
    if(Film)FReel::Capture(F,FReel::Foe(FirstFilm+R.Seat),R.Elapsed-.19f,88,18,B.Pattern>0);
    if(!R.Told&&B.Wind>0&&B.Wind<=B.WindMax*.24f){
        for(int K=0;K<2;++K){
            R.Raised[K]=B.Sight.Crest[K]->GetRelativeTransform();
            if(!Check(!R.Home[K].Equals(R.Raised[K],.002),TEXT("visible wind-up")))return;
        }
        ++R.Tells;R.Told=true;View(TEXT("Tell"));
    }
    if(!R.Shown&&B.Pattern==1&&B.Strike>0&&B.Strike<.22f){
        for(int K=0;K<2;++K)if(!Check(!R.Raised[K].Equals(B.Sight.Crest[K]->GetRelativeTransform(),.002),TEXT("visible release")))return;
        R.Shown=true;View(TEXT("Release"));
    }
    if(R.Elapsed>(Film?5.28f:2.42f)){
        if(!Check(R.Told&&R.Shown&&B.Pattern==(Film?2:1),TEXT("complete strike cycle")))return;
        ++R.Seat;R.Placed=false;
    }
}
}
#endif
