#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "ImpactRig.h"
#include "FieldMotion.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace RivetGround
{
constexpr int32 Roles[]={0,1,2,4,7,9,10,15,16,18,19};
struct FScene
{
    int32 Stage=0,Frame=0,Checks=0,Launch=0,High=0,Land=0,Down=0,Slide=0;
    float Peak=0;
};
static bool Check(const FHostile& B)
{
    if(!IsValid(B.Actor)||B.Sight.Tier!=0||!B.Actor->GetActorLocation().Equals(B.At(85),.12))return false;
    const auto& Rig=B.Sight;
    for(int32 K=0;K<2;++K)
    {
        auto* Hip=Rig.Part[K];
        auto* Leg=Rig.Part[6+K];
        auto* Foot=Rig.Part[8+K];
        const auto* Arm=Rig.Part[2+K];
        const auto* Hand=Rig.Part[10+K];
        if(!IsValid(Hip)||!IsValid(Leg)||!IsValid(Foot)||!IsValid(Arm)||!IsValid(Hand))return false;
        if(!Hip->GetComponentTransform().TransformPosition({0,0,-40}).Equals(Leg->GetComponentLocation(),.055)||
           !Leg->GetComponentTransform().TransformPosition({0,0,-42}).Equals(Foot->GetComponentLocation(),.055)||
           !Arm->GetComponentTransform().TransformPosition({0,0,-29}).Equals(Hand->GetComponentLocation(),.055))return false;
    }
    const auto Eye=Rig.Part[5]->GetComponentTransform().TransformPosition({18,0,12});
    const auto Target=Wildhunt::Sample(B,3);
    return FVector::Dist(Eye,Target.Center)<Target.Radius&&Target.Critical;
}
}

void FluxRivetMotionTrial(AField& F,float Previous)
{
    using namespace RivetGround;
    static RivetGround::FScene S;
    if(Previous<=0)S={};
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto End=[&](const TCHAR* Problem,int32 Lane=-1)
    {
        if(Problem)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("RivetMotion FAIL %s view=%d lane=%d frame=%d checks=%d"),
                Problem,S.Stage,Lane,S.Frame,S.Checks);
        }
        else UE_LOG(LogTemp,Display,TEXT("RivetMotion complete PASS roles=%d frames=%d launches=%d airborne=%d land=%d dodge=%d wrecks=%d peak=%.1f"),
            S.Stage,S.Checks,S.Launch,S.High,S.Land,S.Slide,S.Down,S.Peak);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(TEXT("disposable offscreen trial required"));return;}
    if(F.Clock>80){End(TEXT("timeout"));return;}
    F.Ready=true;
    if(F.Clock<.25f)return;
    F.Wait=.35f;
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Eye){End(TEXT("camera"));return;}
    if(auto* H=PC->GetHUD())H->bShowHUD=false;
    if(Shots&&FScreenshotRequest::IsScreenshotRequested())return;
    if(S.Stage>=int32(UE_ARRAY_COUNT(Roles)))
    {
        if(S.Launch!=8||S.High!=8||S.Land!=8||S.Down!=8||S.Slide!=14)
        {End(TEXT("coverage"));return;}
        End(nullptr);return;
    }
    const int32 Type=Roles[S.Stage];
    const bool Light=!ImpactMotion::Heavy(Type);
    if(S.Frame==0)
    {
        for(auto& Other:F.Bots)if(IsValid(Other.Actor))Other.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Spawn=999;F.Left=60;
        F.HasBoss=F.BossPending=false;F.Anomaly=0;F.SavePending=false;
        F.Evade=F.Bind=F.Shield=F.ToastTime=0;F.SinceHit=4;F.HP=F.P->MaxHP();
        F.Swap=F.Reload=F.Fire=F.Kick=0;F.Tune[6]=1;
        F.SetActorHiddenInGame(true);
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        F.SetActorLocation(FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),
            false,nullptr,ETeleportType::TeleportPhysics);
        F.P->Wave=3;F.P->JourneyId=1;
        F.AddBot(Type);F.AddBot(Type);
    }
    if(F.Bots.Num()!=2){End(TEXT("population"));return;}
    constexpr float Dt=.02f;
    const float Run=FMath::Clamp((S.Frame-7)/33.f,0.f,1.f);
    const float T=LineMotion::Height(Run,1.f);
    const float Progress=FMath::SmoothStep(0.f,1.f,Run);
    const float Scale=F.Bots[0].Scale;
    const float Ahead=(363.f-75.f*Progress)*Scale;
    for(int32 K=0;K<2;++K)
    {
        auto& B=F.Bots[K];
        if(B.Type!=Type||B.Sight.Tier<0){End(TEXT("role"),K);return;}
        const bool Jump=Light&&K==0;
        const float Side=K?1.f:-1.f;
        const FVector New(Ahead,Side*Scale*(77+66*Progress),0);
        const float Speed=S.Frame>0?float(FVector::Dist2D(B.Pos,New))/Dt:0;
        B.Pos=B.Prev=New;
        B.Turn=float((F.GetActorLocation()-B.Pos).Rotation().Yaw);
        B.Attack=999;B.HP=B.Max=4000;
        B.Stun=B.Dash=B.Strike=B.Flash=B.Guard=B.Wind=0;
        B.Strafe=-Side;
        if(S.Frame==0)
        {
            B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
            B.Phase=1.27f;B.Stride=0;
            B.Sight.Detail.House=K?int8(S.Stage%4):-1;
            if(!SightlineVisual::Retier(B,1)||!SightlineVisual::Retier(B,0)){End(TEXT("attachment"),K);return;}
        }
        auto& Pose=B.Sight.Body;
        Pose.Air=Jump?98.f*T:0;
        Pose.Climb=Jump&&S.Frame<40?LineMotion::Vertical(Run,98.f,33*Dt):0;
        Pose.Land=Jump?FMath::Clamp((51-S.Frame)/11.f,0.f,S.Frame<40?0.f:1.f):0;
        Pose.Dodge=Jump?0.f:-Side*T;
        F.Anim(B,Dt,Speed);
        if(B.Lift!=Pose.Air||!Check(B)){End(TEXT("elevation, critical zone or detached joint"),K);return;}
        const auto& J=B.Sight.Last;
        if(Jump)
        {
            if(S.Frame==6)
            {
                if(Pose.Brace<.89f||J[4].Z>-3.5f){End(TEXT("compression"),K);return;}
                ++S.Launch;
            }
            if(S.Frame==24)
            {
                if(J[8].Z<-72||J[9].Z<-72||B.Lift<95){End(TEXT("in flight"),K);return;}
                S.Peak=FMath::Max(S.Peak,B.Lift);++S.High;
            }
            if(S.Frame==40)
            {
                if(J[4].Z>-3.5f||B.Lift>.01f){End(TEXT("touchdown"),K);return;}
                ++S.Land;
            }
        }
        else if(S.Frame==24)
        {
            if(B.Lift!=0||J[4].Y*-Side<2.f){End(TEXT("lateral weight"),K);return;}
            ++S.Slide;
        }
        ++S.Checks;
    }
    PC->SetControlRotation((FVector(Ahead,0,Scale*115+T*(Light?47.f:0.f))-F.Eye->GetComponentLocation()).Rotation());
    if(Shots&&S.Frame==24)
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("RivetMotion_%02d.png"),Type),false,false);
    if(++S.Frame!=58)return;
    if(Light)
    {
        auto& B=F.Bots[0];
        B.Sight.Body.Air=109;B.Sight.Body.Climb=334;
        F.Anim(B,Dt,0);
        FWreck W{B.Actor,B.Actor->GetActorLocation(),0,{},{},ImpactRig::Capture(F,B,true)};
        if(!W.Fall||W.Fall->Air<108){End(TEXT("interrupted leap"));return;}
        for(int I=0;I<=45;++I){W.Age=I*Dt;ImpactRig::Step(W);}
        if(!W.Fall->Settled||FMath::Abs(W.Body->GetActorLocation().Z-B.Pos.Z-85*B.Scale)>1.1)
        {End(TEXT("falling wreck"));return;}
        ++S.Down;
    }
    ++S.Stage;S.Frame=0;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRivetMotionTest,"Flux.Arena.RivetMotion",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRivetMotionTest::RunTest(const FString&)
{
    using namespace RivetArms;
    for(int32 Rate:{30,60,144})for(int32 Dir:{-1,1})
    {
        StudioMotion::FStride Feet;
        RivetArms::FBody Body;
        const float Step=1.f/Rate;
        int32 Checked=0;
        for(int32 Frame=0;Frame<Rate*2;++Frame)
        {
            const auto Was=Body;
            Feet.Step(213*Step,Dir*42*Step,Step,true);
            Body.Observe(Feet,213*Step,Dir*42*Step,0,Step,true,false,true,false,0);
            for(int32 K=0;K<2;++K)
            {
                const auto& Old=Was.Foot[K];
                const auto& Now=Body.Foot[K];
                if(!Now.Held||!Old.Held||Now.Phase>=Feet.Stance||Old.Phase>Now.Phase)continue;
                if(FMath::Abs(Now.X-Old.X+213*Step)>.001f||FMath::Abs(Now.Y-Old.Y+Dir*42*Step)>.001f)
                {AddError(TEXT("moving foot plant"));return false;}
                ++Checked;
            }
        }
        if(!TestTrue(TEXT("planted frames"),Checked>Rate/2))return false;
        Body.Climb=510;
        for(int32 Frame=0;Frame<Rate*.14f;++Frame)Body.Observe(Feet,0,0,0,Step,true,false,true,false,0);
        if(Body.Brace<.97f)return false;
        Body.Air=100;
        Body.Observe(Feet,0,0,0,Step,true,false,true,false,0);
        if(Body.Foot[0].Held||Body.Foot[1].Held)return false;
        if(Descent(100,510,0)!=100||Descent(100,510,.29f)!=0)return false;
    }
    return true;
}
#endif
