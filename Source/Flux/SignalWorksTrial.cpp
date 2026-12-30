#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "ImpactRig.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Exercise real Attack, projectile, zone, guard, leap and wreck code on both
// body finishes. There are no synthetic projectiles and no profile writes.
namespace SignalCheck
{
constexpr int32 Roles[]={0,1,2,4,7,9,10,15,16,18,19};
constexpr float Dt=1.f/60.f;
struct FProof
{
    int32 Scene=0,Frame=0,Checks=0,Shots=0,Hits=0,Zones=0,Melee=0,Contacts=0,Rebuilt=0,Down=0;
    float Gap=0;
    bool Care=false;
};
static FVector Socket(const FHostile& B)
{
    if(!B.Sight.Tier)
        return B.Sight.Implement->GetComponentTransform().TransformPosition(FVector(RivetArms::Barrel(B.Type),0,11));
    const auto V=RivetArms::SimplePort(B.Type);
    return B.Sight.Part[3]->GetComponentTransform().TransformPosition(FVector(V.X,V.Y,V.Z));
}
static const TCHAR* Pose(const FHostile& B,FProof& S,bool Stock)
{
    ++S.Checks;
    const auto& Rig=B.Sight;
    const int32 Q=Rig.Tier;
    if(!IsValid(B.Actor)||Q<0||!Rig.Signal.IsValid()||Rig.Mount.Armed==Stock)return TEXT("binding");
    if(Stock)return Rig.Implement?TEXT("legacy component"):nullptr;
    if(Q>0)
    {
        if(Rig.Implement||!IsValid(Rig.Part[3])||Rig.Part[3]->GetNumSections()<1)return TEXT("compact stock");
        return nullptr;
    }
    auto* M=Rig.Implement;
    if(!IsValid(M)||M->GetAttachParent()!=B.Actor->GetRootComponent()||M->GetOwner()!=B.Actor||
       M->GetNumSections()!=2||M->GetMaterial(1)!=Rig.Signal.Get()||M->GetGenerateOverlapEvents()||
       M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||!M->IsVisible()||!M->IsRegistered()||
       M->GetComponentTransform().ContainsNaN())return TEXT("grip mesh, material or collision");
    int32 Faces=0;
    for(int32 K=0;K<2;++K)
    {
        const auto* G=M->GetProcMeshSection(K);
        if(!G||G->bEnableCollision||G->ProcIndexBuffer.IsEmpty()||!M->GetMaterial(K))return TEXT("section");
        Faces+=G->ProcIndexBuffer.Num()/3;
    }
    if(Faces>1600)return TEXT("casting budget");
    for(int32 K=RivetArms::Pair(B.Type)?0:1;K<2;++K)
    {
        const auto* Shoulder=Rig.Part[2+K];
        const auto* Fore=Rig.Part[10+K];
        if(!IsValid(Shoulder)||!IsValid(Fore)||Fore->GetNumSections()!=2||
           Fore->GetMaterial(1)!=Rig.Signal.Get())return TEXT("forearm lamp");
        const auto Knuckle=K?FVector::ZeroVector:FVector(15,-10,0);
        const auto Palm=M->GetComponentTransform().TransformPosition(Knuckle);
        const auto Hand=Fore->GetComponentTransform().TransformPosition({0,0,-34});
        const auto Elbow=Shoulder->GetComponentTransform().TransformPosition({0,0,-29});
        const float Gap=float(FVector::Dist(Palm,Hand));
        S.Gap=FMath::Max(S.Gap,Gap);
        if(Gap>.07f||!Elbow.Equals(Fore->GetComponentLocation(),.07))return TEXT("wrist or elbow separated");
        ++S.Contacts;
    }
    return nullptr;
}
static const TCHAR* Fire(AField& F,FHostile& B,FProof& S,bool Stock)
{
    const int32 T=B.Type;
    const auto Aim=B.Lock;
    const auto Start=B.At(T>=15?114:128);
    const bool Gun=RivetArms::Shooter(T);
    const FVector Before=!Stock&&Gun?Socket(B):Start;
    const int32 Count=T==9||T==15?3:T==1||T==10||T==19?1:0;
    const int32 Marks=T==18?3:T==7||T==2||T==16?1:0;
    const auto Pattern=B.Pattern;
    if(B.Sight.Mount.Pressure()!=0)return TEXT("recoil ahead of release");
    const auto Left=F.Left;
    B.Wind=0;
    F.EnemyAttack(B);
    if(B.Pattern!=Pattern+1||B.Strike<=0||B.Attack<=0||F.Left!=Left||!B.Lock.Equals(Aim,.0001))
        return TEXT("combat timing, roster or aim");
    if(F.Bolts.Num()!=Count||F.Zones.Num()!=Marks)return TEXT("wrong projectile or blast count");
    if(T==15&&B.Guard<=0)return TEXT("guard");
    if((T==4||T==16)&&B.Dash<=0)return TEXT("charge");
    for(int32 K=0;K<Count;++K)
    {
        const auto& V=F.Bolts[K];
        if(!V.Pos.Equals(Before,.08))
        {
            UE_LOG(LogTemp,Display,TEXT("SignalWorks expected %s observed %s stock %s target %s"),
                *Before.ToString(),*V.Pos.ToString(),*Start.ToString(),*Aim.ToString());
            return TEXT("muzzle origin");
        }
        const float Spread=T==15?9.f:T==9?15.f:0.f;
        const auto Direction=(Aim-Before).GetSafeNormal().RotateAngleAxis(Spread*(K-1),FVector::UpVector);
        if((Direction|V.Velocity.GetSafeNormal())<.99996)return TEXT("spread changed");
        const int32 Speed=T==1?1380:T==9?920:T==10?900:T==15?660:930;
        if(FMath::Abs(V.Velocity.Size()-Speed)>.1)return TEXT("projectile speed");
        ++S.Hits;
    }
    S.Zones+=Marks;
    F.Anim(B,Dt,0);
    if(!Stock&&Gun)
    {
        if(B.Sight.Mount.Pressure()<.999f||Socket(B).Equals(Before,.8))return TEXT("no shot impulse");
        ++S.Shots;
    }
    else if(B.Sight.Mount.Pressure()!=0)return TEXT("unearned kick");
    if(!Gun)++S.Melee;
    return Pose(B,S,Stock);
}
static void Prepare(AField& F,FHostile& B,const FVector& Target)
{
    B.Lock=Target;B.Turn=float((Target-B.Pos).Rotation().Yaw);
    B.WindMax=.46f;B.Wind=.012f;B.Strike=0;B.Attack=0;
    B.Pattern=1;B.Phase=1.5f;B.Stride=0;
    B.HP=B.Max=4000;B.Stun=B.Dash=B.Flash=B.Guard=0;
    B.Sight.Mount.Since=.36f;B.Sight.Mount.Fresh=false;
    F.Anim(B,0,0);
}
}

void FluxSignalWorksTrial(AField& F,float Previous)
{
    using namespace SignalCheck;
    static FProof S;
    if(Previous<=0)S={};
    const auto Args=FCommandLine::Get();
    const bool Stock=FParse::Param(Args,TEXT("ClassicSidearms"));
    const bool Shots=FParse::Param(Args,TEXT("FluxShots"));
    auto End=[&](const TCHAR* Problem,int32 Tier=-1)
    {
        if(Problem)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("SignalWorks FAIL %s scene=%d tier=%d frame=%d checks=%d gap=%.5f bolts=%d zones=%d"),
                Problem,S.Scene,Tier,S.Frame,S.Checks,S.Gap,F.Bolts.Num(),F.Zones.Num());
        }
        else UE_LOG(LogTemp,Display,TEXT("SignalWorks complete PASS roles=11 views=%d releases=%d bolts=%d blasts=%d melee=%d tiers=%d wrecks=%d checks=%d contacts=%d gap=%.5f classic=%d"),
            S.Scene,S.Shots,S.Hits,S.Zones,S.Melee,S.Rebuilt,S.Down,S.Checks,S.Contacts,S.Gap,int32(Stock));
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||!FParse::Param(Args,TEXT("RenderOffscreen"))||F.Clock>80)
    {End(TEXT("offscreen fixture"));return;}
    F.Ready=true;
    if(F.Clock<.25f)return;
    F.Wait=.35f;
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Eye){End(TEXT("camera"));return;}
    if(auto* H=PC->GetHUD())H->bShowHUD=false;
    if(Shots&&FScreenshotRequest::IsScreenshotRequested())return;
    if(S.Scene>=2*int32(UE_ARRAY_COUNT(Roles)))
    {
        if(S.Shots!=(Stock?0:36)||S.Hits!=54||S.Zones!=36||S.Melee!=30||S.Rebuilt!=66||S.Down!=22||
           (!Stock&&S.Contacts<1000)||!S.Care){End(TEXT("coverage"));return;}
        End(nullptr);return;
    }
    const int32 Type=Roles[S.Scene/2];
    const bool Live=(S.Scene&1)!=0;
    const bool Arrival=S.Frame==0;
    if(Arrival)
    {
        for(auto& Other:F.Bots)if(IsValid(Other.Actor))Other.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.ResetFX();F.Spawn=999;F.Left=60;
        F.HasBoss=F.BossPending=false;F.Anomaly=0;F.SavePending=false;
        F.Bind=F.Shield=F.ToastTime=0;F.SinceHit=4;F.HP=F.P->MaxHP();F.Evade=2;
        F.Swap=F.Reload=F.Fire=F.Kick=0;F.Tune[6]=1;
        F.SetActorHiddenInGame(true);
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        F.SetActorLocation(FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),
            false,nullptr,ETeleportType::TeleportPhysics);
        F.P->Wave=3;F.P->JourneyId=1;
        F.AddBot(Type);
    }
    if(F.Bots.Num()!=1){End(TEXT("population"));return;}
    auto& B=F.Bots[0];
    auto& Rig=B.Sight;
    if(B.Type!=Type||Rig.Tier<0||!IsValid(B.Actor)){End(TEXT("actor"));return;}
    const double Ahead=FMath::Max(245.,252.*B.Scale);
    const auto Target=F.GetActorLocation()+FVector(4,Live?205.:340.,15);
    if(Arrival)
    {
        B.Pos=B.Prev=FVector(Ahead,0,0);
        B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,180,0));
        Rig.Detail.House=Live?int8((Type+1)%4):-1;
        if(Rig.Tier==1&&!SightlineVisual::Retier(B,0)){End(TEXT("initial tier"));return;}
        for(int32 Tier:{1,2,0})
        {
            if(!SightlineVisual::Retier(B,Tier)||Rig.Tier!=Tier){End(TEXT("retier"),Tier);return;}
            ++S.Rebuilt;
            Prepare(F,B,Target);
            if(const auto* Failure=Pose(B,S,Stock)){End(Failure,Tier);return;}
            if(Tier)
            {
                if(const auto* Failure=Fire(F,B,S,Stock)){End(Failure,Tier);return;}
                F.ResetFX();
            }
        }
    }
    B.Lock=Target;
    B.Turn=float((Target-B.Pos).Rotation().Yaw);
    if(S.Frame<24)
    {
        B.Wind=.46f-.445f*(S.Frame/23.f);
        F.Anim(B,Dt,0);
        if(B.Sight.Mount.Pressure()!=0){End(TEXT("windup fired"));return;}
    }
    else if(S.Frame==24)
    {
        if(const auto* Failure=Fire(F,B,S,Stock)){End(Failure,0);return;}
    }
    else
    {
        B.Strike=FMath::Max(0.f,B.Strike-Dt);
        B.Dash=FMath::Max(0.f,B.Dash-Dt);
        F.Anim(B,Dt,0);
    }
    if(const auto* Failure=Pose(B,S,Stock)){End(Failure,0);return;}
    PC->SetControlRotation((FVector(Ahead,0,104*B.Scale)-F.Eye->GetComponentLocation()).Rotation());
    if(Shots&&S.Frame==(Live?24:13))
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("SignalWorks_%02d_%s.png"),Type,Live?TEXT("Fire"):TEXT("Charge")),false,false);
    if(++S.Frame<50)return;
    if(Rig.Mount.Pressure()!=0){End(TEXT("recoil recovery"));return;}
    FWreck W{B.Actor,B.Actor->GetActorLocation(),0,{},{},ImpactRig::Capture(F,B,true)};
    if(!W.Fall){End(TEXT("capture"));return;}
    for(int I=0;I<=20;++I)
    {
        W.Age=I*.034f;ImpactRig::Step(W);
        if(!Stock&&!Rig.Part[11]->GetComponentTransform().TransformPosition({0,0,-34}).Equals(
            Rig.Implement->GetComponentLocation(),.07)){End(TEXT("fall detached"));return;}
    }
    if(!W.Fall->Settled){End(TEXT("folding"));return;}
    ++S.Down;
    if(Type==10&&Live)
    {
        F.ResetFX();
        F.AddBot(0); // Also check a real restoration, with no hostile bolt.
        auto& Medic=F.Bots[0];
        auto& Patient=F.Bots.Last();
        Patient.Pos=FVector(33,186,0);
        Patient.Max=500;Patient.HP=80;
        Medic.Sight.NextLook=0;
        Prepare(F,Medic,F.GetActorLocation());
        Medic.Wind=0;F.EnemyAttack(Medic);
        if(Patient.HP<=80||!F.Bolts.IsEmpty()||(!Stock&&!Medic.Sight.Aiding))
        {End(TEXT("restorative cast"));return;}
        S.Care=true;
    }
    ++S.Scene;S.Frame=0;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
#include "PursuitMotion.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSignalPoseTest,"Flux.Arena.SignalWorks",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSignalPoseTest::RunTest(const FString&)
{
    using namespace RivetArms;
    int32 AtRest=0,Pairs=0;
    for(int32 Type:SignalCheck::Roles)for(int32 Tier=0;Tier<3;++Tier)
    for(int32 Tilt:{-1,0,1})for(int32 Side:{-1,1})
    {
        const SightlineMotion::FInput I={Type,Tier,.38f,.21f,.15f,4,.96f,0,0,0,Tilt*11.f,float(Side)};
        SightlineMotion::FJoint J[12]{};
        if(Type==0||Type==4)PursuitMotion::Evaluate(I,0,J,nullptr,-1);
        else if(BattalionMotion::Supports(Type))BattalionMotion::Evaluate(I,0,0,J);
        else SightlineMotion::Evaluate(I,J);
        RivetArms::FMount W;
        W.Aim={457,64.f*Side,175.f*Tilt};W.Armed=true;
        W.Pose(I,{},false,J);
        if(W.Pressure()!=0||!FMath::IsFinite(W.Port.X+W.Port.Y+W.Port.Z))
        {AddError(TEXT("invalid resting tool"));return false;}
        if(!Tier)
        {
            for(int32 K=Pair(Type)?0:1;K<2;++K)
            {
                const auto& Wrist=J[10+K];
                const auto Grip=K?W.Palm:SightlineMotion::At(W.Palm,15,-10,0);
                if(Size(Difference(SightlineMotion::At(J[2+K],0,0,-29),Wrist))>.001f||
                   Size(Difference(SightlineMotion::At(Wrist,0,0,-34*Wrist.Stretch),Grip))>.002f)
                {AddError(TEXT("elbow or grip failed to close"));return false;}
                if(!K)++Pairs;
            }
        }
        if(Shooter(Type))
        {
            if(Type!=18)
            {
                const float P=Tier?J[3].Pitch-12:W.Palm.Pitch;
                const float Y=Tier?J[3].Yaw:W.Palm.Yaw;
                const auto Forward=SightlineMotion::At({0,0,0,P,Y},1,0,0);
                if(Size(Difference(Unit(Difference(W.Aim,W.Port)),Forward))>.001f)
                {AddError(TEXT("bore missed locked point"));return false;}
            }
            W.FiringEvent();W.Travel(.033f);
            if(W.Pressure()<.999f)return false;
            W.Travel(.31f);
            if(W.Pressure()!=0)return false;
        }
        ++AtRest;
    }
    return TestEqual(TEXT("all three actor tiers"),AtRest,198)&&TestEqual(TEXT("support hands"),Pairs,18);
}
#endif
