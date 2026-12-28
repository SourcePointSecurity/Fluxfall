#include "FurnacebackBody.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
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

namespace KilnGallery
{
struct FProof
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<AActor> Figure;
    FHostile Stand;
    int32 Cut=0,Checked=0;
    float Start=0,Cool=0;
    bool Fresh=true,Finish=false;
};
struct FView
{
    const TCHAR* Name;
    float Distance,Yaw,Height,Time;
    int32 Pattern=0,Side=0;
    float Tell=0,Strike=0,Broken=0,Rush=0,Speed=0;
    bool Quiet=false;
};
static constexpr FView Views[]={
    {TEXT("Portrait"),505,24,131,1.39f},
    {TEXT("Step"),582,-71,132,1.88f,0,0,0,0,0,0,174},
    {TEXT("Lift"),532,0,148,3.38f,1,1,.79f},
    {TEXT("Impact"),532,0,126,3.82f,1,1,0,.74f},
    {TEXT("Battery"),480,17,148,5.83f,2,2,.94f},
    {TEXT("Flash"),531,4,140,6.12f,2,2,0,.7f},
    {TEXT("Enrage"),528,-16,130,7.96f,3,1,.89f},
    {TEXT("Runner"),625,54,118,8.54f,3,1,0,.39f, .41f,1760},
    {TEXT("Cut"),474,-11,131,10.6f,2,1,0,0,.8f},
    {TEXT("Assembly"),612,148,131,11.9f},
    {TEXT("Comfort"),500,-8,145,5.83f,2,2,.94f,0,0,0,0,true},
    {TEXT("Range"),2650,0,142,5.81f,2,1,.93f}
};
static bool Check(const FHostile& B,bool Low)
{
    using namespace FurnacebackVisual;
    if(!IsBound(B)||!IsValid(B.Actor))return false;
    const FRig& R=*B.ForgeRig;
    if(B.Core!=R.Piece[3].Get()||R.Low!=Low||B.Actor->GetActorEnableCollision())return false;
    int32 Shown=0,Faces=0,Channel[6]{};
    for(const auto& Ref:R.Piece)
    {
        auto* P=Ref.Get();
        if(!P||!P->IsRegistered()||!P->IsVisible()||P->GetOwner()!=B.Actor||
           P->GetAttachParent()!=B.Actor->GetRootComponent()||P->GetComponentTransform().ContainsNaN()||
           P->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||P->GetGenerateOverlapEvents())return false;
        const int32 Count=P->GetNumSections();
        if(Count!=2&&Count!=4&&Count!=6)return false;
        for(int32 I=0;I<Count;++I)
        {
            const auto* Sec=P->GetProcMeshSection(I);
            if(!Sec||Sec->ProcIndexBuffer.IsEmpty()||!P->GetMaterial(I)||
               Sec->bEnableCollision||Sec->bSectionVisible!=(Low==(I>=Count/2)))return false;
            if(!Sec->bSectionVisible)continue;
            for(int32 K=0;K<6;++K)if(P->GetMaterial(I)==R.Signal[K].Get())++Channel[K];
            Faces+=Sec->ProcIndexBuffer.Num()/3;
            ++Shown;
        }
    }
    if(Shown>47||Shown<39||Faces>(Low?8200:41100)||Faces<(Low?4000:22000))return false;
    for(int32 I=0;I<4;++I)if(B.Limb[I]!=R.Piece[19+3*I].Get())return false;
    for(int32 I=0;I<6;++I)
    {
        FVector At;
        float Size=0;
        if(!Channel[I]||R.Stamp[I]<0||!R.Signal[I].IsValid()||
           !Body(B,I,At,Size)||At.ContainsNaN()||!FMath::IsNearlyEqual(Size,B.Scale*FurnacebackDrive::Radius(I)))return false;
        if(I<3)
        {
            const auto Pivot=R.Piece[I==0?3:9+I]->GetComponentTransform();
            const auto Port=R.Piece[I==0?16:15+3*I]->GetComponentTransform();
            if(!At.Equals(Pivot.TransformPosition(FVector(I==0?8:15,0,0)),.03)||
                !Tip(B,I).Equals(Port.TransformPosition(I==0?FVector(18,0,0):FVector(6,0,24)),.03))return false;
        }
    }
    FVector P;float Radius;
    return !Body(B,-1,P,Radius)&&!Body(B,6,P,Radius);
}
}

void FluxFurnacebackTrial(AField& F,float Previous)
{
    using namespace KilnGallery;
    using namespace FurnacebackVisual;
    static FProof S;
    if(S.Owner.Get()!=&F){S=FProof{};S.Owner=&F;}
    if(S.Finish)return;
    auto& B=S.Stand;
    auto End=[&](const TCHAR* Reason)
    {
        Release(B);
        if(S.Figure.IsValid())S.Figure->Destroy();
        S.Finish=true;
        if(Reason)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Furnaceback FAIL %s cut=%d"),Reason,S.Cut);
        }
        else UE_LOG(LogTemp,Display,TEXT("Furnaceback PASS views=%d checks=%d"),S.Cut,S.Checked);
        FPlatformMisc::RequestExit(false);
    };
    const TCHAR* Args=FCommandLine::Get();
    const bool Shots=FParse::Param(Args,TEXT("FluxShots"));
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!F.Test||!F.TrialMode||F.Practice||F.Automation||!F.P||!PC||!F.Eye||
       !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("NoGamepad"))||
       !FParse::Param(Args,TEXT("FluxTrial"))){End(TEXT("isolated trial required"));return;}
    if(F.Clock>100||F.TrialFail||F.Dead||F.Clear){End(TEXT("timeout or interrupted"));return;}
    F.Ready=true;
    if(F.Clock<.2f)return;
    // Suppress simulation while leaving transient FX and the rendering path live.
    F.Wait=.35f;
    if(auto* H=PC->GetHUD())H->bShowHUD=false;
    if(F.Clock<S.Cool||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(S.Cut>=int32(UE_ARRAY_COUNT(Views)))
    {
        Release(B);Release(B);
        if(B.Core||B.ForgeRig||IsBound(B)||!Bind(F,B)||!Check(B,true))
            {End(TEXT("release/rebind"));return;}
        End(nullptr);return;
    }
    if(!B.Actor)
    {
        for(auto& Mob:F.Bots)if(IsValid(Mob.Actor))Mob.Actor->SetActorHiddenInGame(true);
        F.Aim=F.Reload=F.Fire=F.Kick=F.Swap=0;
        F.SavePending=false;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),
            false,nullptr,ETeleportType::TeleportPhysics);
        B.Type=13;B.Pursuit.Kind=1;B.Max=B.HP=8000;B.Scale=1;B.Turn=180;
        B.Pos=B.Prev=FVector(510,0,0);
        B.Actor=F.GetWorld()->SpawnActor<AActor>();
        S.Figure=B.Actor;
        if(!S.Figure.IsValid()){End(TEXT("actor"));return;}
        auto* Root=NewObject<USceneComponent>(B.Actor);
        Root->SetCanEverAffectNavigation(false);
        B.Actor->SetRootComponent(Root);Root->RegisterComponent();
        B.Actor->SetActorEnableCollision(false);
        if(!Bind(F,B)||Bind(F,B)||!Check(B,false)){End(TEXT("bind"));return;}
        for(int32 D:{2840,2310,1830,2260})
        {
            B.Pos.X=D;
            Pose(F,B,0,0);
            if(!Check(B,D==2840||D==2310)){End(TEXT("detail hysteresis"));return;}
            ++S.Checked;
        }
    }
    if(!S.Figure.IsValid()||!IsBound(B)){End(TEXT("missing owner"));return;}
    const auto& V=Views[S.Cut];
    auto& R=*B.ForgeRig;
    B.Turn=180+V.Yaw;
    B.Pos=FVector(V.Distance,0,0);
    B.Prev=B.Pos-FRotator(0,B.Turn,0).Vector()*V.Speed*.02;
    auto& A=B.Pursuit;
    A.Pattern=V.Pattern;A.Side=V.Side;A.Tell=V.Tell;A.Strike=V.Strike;
    A.Broken=V.Broken;A.Rush=V.Rush;A.Enraged=V.Time>=6.5f;
    const float Step=S.Fresh?FMath::Clamp(F.Clock-Previous,.001f,.025f):0.f;
    R.Clock=V.Time-Step;R.Course=FurnacebackDrive::Loop(2.37f*V.Time-Step*FMath::Min(V.Speed/97.f,2.6f));
    R.LastYaw=B.Turn;R.Recover=.53f;
    const auto Flash=F.OutputCab.Applied.Flash;
    const float Motion=F.Tune[6];
    if(V.Quiet){F.Tune[6]=0;F.OutputCab.Applied.Flash=0;}
    const int32 Before=F.Sparks.Num();
    Pose(F,B,Step,V.Speed);
    F.Tune[6]=Motion;F.OutputCab.Applied.Flash=Flash;
    if((V.Quiet&&Before!=F.Sparks.Num())||!Check(B,V.Distance>2500))
        {End(TEXT("parts, markers or FX"));return;}
    PC->SetControlRotation((B.At(V.Height)-F.Eye->GetComponentLocation()).Rotation());
    ++S.Checked;
    if(S.Fresh){S.Start=F.Clock;S.Fresh=false;return;}
    if(F.Clock-S.Start<(V.Strike>0||V.Broken>0?.064f:.23f))return;
    const auto Label=FString(TEXT("Furnaceback"))+V.Name;
    if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Label+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("Furnaceback view %s"),*Label);
    ++S.Cut;S.Fresh=true;S.Cool=F.Clock+.31f;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKilnMatrixTest,"Flux.Thunder.Furnaceback",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FKilnMatrixTest::RunTest(const FString&)
{
    using namespace FurnacebackDrive;
    for(int32 N=0;N<1440;++N)
    {
        Motion Pose;
        Pose.Time=N*.015f;Pose.Cycle=Loop(N*.057f);Pose.Forward=114.f*Sin(.13f*N);
        auto& S=Pose.State;S.Kind=1;S.Pattern=1+N/480;S.Side=1+(N/120)%2;
        const int32 Q=N%120;
        if(Q<90)S.Tell=Q/90.f;
        else S.Strike=(120-Q)/30.f;
        Frame Out;Solve(Out,Pose);
        for(const auto& J:Out.J)
        {
            const auto Expected=J.Place(13,9,7);
            const auto Local=FTransform(FRotator(J.Pitch,J.Yaw,J.Roll),FVector(J.At.X,J.At.Y,J.At.Z),FVector(J.SX,J.SY,J.SZ));
            if(Local.ContainsNaN()||!Local.TransformPosition(FVector(13,9,7)).Equals(FVector(Expected.X,Expected.Y,Expected.Z),.001))
                {AddError(TEXT("Furnaceback joint axes"));return false;}
        }
        for(int32 I=0;I<4;++I)if(Out.J[19+3*I].At.Z<FootHeight-.001f)
            {AddError(TEXT("Furnaceback below floor"));return false;}
    }
    return true;
}
#endif
