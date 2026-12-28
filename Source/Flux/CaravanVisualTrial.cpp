#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "CaravanVisual.h"
#include "CaravanDrive.h"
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

namespace CaravanArtProof
{
struct FState { int32 Stage=0,Checks=0;float Since=0,CoolUntil=0;bool Spawned=false; };
static bool Inspect(const FHostile& B,int32 Kind,int32 Tier)
{
    if(!B.CaravanRig.IsValid()||!IsValid(B.Actor)||!IsValid(B.Core)||B.Caravan.Kind!=Kind)return false;
    const auto& R=*B.CaravanRig;
    if(R.Kind!=Kind||R.Count!=CaravanDrive::Parts(Kind)||R.Tier!=Tier||
       R.Sections[Tier]!=R.Count+3||R.LastFace<0||R.LastTool<0||
       R.Triangles[0]>16000||R.Triangles[1]>2600||!R.Iris.IsValid()||!R.Tools.IsValid())return false;
    const auto Center=B.Actor->GetActorTransform().TransformPosition(FVector(20,0,164));
    if(B.Core!=R.Part[2]||FVector::Dist(Center,B.Core->GetComponentLocation())>7.0*B.Scale)return false;
    int32 Count=0,Eye=0,Lamps=0;
    for(int32 J=0;J<R.Count;++J)
    {
        auto* M=R.Part[J];
        if(!IsValid(M)||!M->IsRegistered()||M->GetAttachParent()!=B.Actor->GetRootComponent()||
           M->GetOwner()!=B.Actor||M->GetComponentTransform().ContainsNaN()||
           M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
        for(int32 S=0;S<M->GetNumSections();++S)
        {
            auto* Section=M->GetProcMeshSection(S);
            if(!Section||Section->ProcIndexBuffer.IsEmpty()||!M->GetMaterial(S))return false;
            if(!M->IsVisible()||!Section->bSectionVisible)continue;
            ++Count;
            Eye+=int32(M->GetMaterial(S)==R.Iris.Get());
            Lamps+=int32(M->GetMaterial(S)==R.Tools.Get());
        }
    }
    if(Count!=R.Sections[Tier]||Eye!=1||Lamps!=2)return false;
    for(int32 J=0;J<2;++J)
    {
        const auto At=CaravanVisual::Tip(B,J);
        if(At.ContainsNaN()||!At.Equals(B.Actor->GetActorTransform().TransformPosition(R.Ports[J]),.025)||
           (B.Caravan.Tell>.87f&&At.Z<B.At(Kind==1?20:Kind==2?42:70).Z))return false;
    }
    return true;
}
}
void FluxCaravanArtTrial(AField& F,float Previous)
{
    using namespace CaravanArtProof;
    static FState S;
    if(Previous<=0)S={};

    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto End=[&](const TCHAR* Reason)
    {
        if(Reason)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("CaravanVisual FAIL %s stage %d"),Reason,S.Stage);
        }
        else UE_LOG(LogTemp,Display,TEXT("CaravanVisual complete PASS views=%d checks=%d"),S.Stage,S.Checks);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(TEXT("requires offscreen disposable trial"));return;}
    if(F.Clock>100){End(TEXT("timeout"));return;}
    F.Ready=true;
    // Tick would call Simulate after staging the pose and overwrite it.
    // Hold the level transition branch on this disposable, offscreen run only.
    if(F.Clock>=.2f)
    {
        F.Wait=.35f;
        if(auto* Owner=Cast<APlayerController>(F.GetController()))
            if(auto* H=Owner->GetHUD())H->bShowHUD=false;
    }
    if(F.Clock<.2f||F.Clock<S.CoolUntil||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(S.Stage>=18){End(nullptr);return;}
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Eye){End(TEXT("camera"));return;}
    const int32 V=S.Stage%6,Kind=1+S.Stage/6;
    const FVector Center(V==5?3000:V==1?630:V==3?550:460,0,0);
    if(!S.Spawned)
    {
        for(auto& Other:F.Bots)if(IsValid(Other.Actor))Other.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Spawn=999;F.Left=60;
        F.HasBoss=F.BossPending=false;F.Anomaly=0;F.SavePending=false;
        F.Evade=F.Bind=F.Shield=F.ToastTime=0;F.SinceHit=4;F.HP=F.P->MaxHP();
        F.Swap=F.Reload=F.Fire=F.Kick=0;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator::ZeroRotator);
        F.AddBot(110+Kind);
        S.Since=F.Clock;S.Spawned=true;
    }
    if(F.Bots.Num()!=1){End(TEXT("population"));return;}
    auto& B=F.Bots[0];
    B.Pos=B.Prev=Center;B.Turn=V==1?213.f:180.f;
    B.Attack=999;B.Strike=B.Stun=B.Flash=B.Wind=0;B.HP=B.Max=4000;
    B.Lock=F.GetActorLocation();B.Phase=.9f-F.Clock;
    if(B.Caravan.Kind!=Kind||!B.CaravanRig.IsValid()){End(TEXT("override bind"));return;}
    auto& U=B.Caravan;
    U.Tell=V==2||V==5?.97f:0;
    U.Broken=V==4?.77f:0;
    U.Strike=V==3?.78f:0;
    B.WindMax=1;B.Wind=U.Tell>0?.03f:0;
    auto& Rig=*B.CaravanRig;
    Rig.Step=1.20f;Rig.Heading=0;Rig.Walk=V==1?1.f:0;
    if(V==1)
    {
        int32 Expected=1;
        for(const int32 Range:{2400,1950,1710,1950})
        {
            B.Pos.X=Range;if(Range==1710)Expected=0;
            CaravanVisual::Pose(F,B,0,0);
            if(!Inspect(B,Kind,Expected)){End(TEXT("tier"));return;}
        }
        B.Pos=Center;
    }
    CaravanVisual::Pose(F,B,1.f/60.f,V==1?240.f:0.f);
    if(!Inspect(B,Kind,int32(V==5))){End(TEXT("parts, lights or sockets"));return;}
    PC->SetControlRotation((B.At(108)-F.Eye->GetComponentLocation()).Rotation());
    ++S.Checks;
    const float Hold=V==2||V==3||V==4?.056f:.25f;
    if(F.Clock-S.Since<Hold)return;
    static const TCHAR* Views[]={TEXT("Watch"),TEXT("Walk"),TEXT("Tell"),TEXT("Cast"),TEXT("Broken"),TEXT("Far")};
    const FString Name=FString::Printf(TEXT("CaravanArt%d%s"),Kind,Views[V]);
    if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("CaravanVisual view %s"),*Name);
    // Leave time for the previous frame's pooled sparks to expire.
    S.CoolUntil=F.Clock+.21f;
    ++S.Stage;S.Spawned=false;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCaravanArtMatrices,"Flux.CaravanArt.Matrices",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxCaravanArtMatrices::RunTest(const FString&)
{
    for(int32 K=1;K<=3;++K)
    {
        CaravanDrive::Input I;
        I.Kind=K;I.Walk=.65f;
        for(int32 N=0;N<150;++N)
        {
            I.Age=N/60.f;I.Step=N*.12f;I.Tell=N<100?N*.01f:0;
            I.Strike=N>=100?FMath::Max(1-(N-100)/20.f,0.f):0;
            I.Broken=N>130?1:0;
            CaravanDrive::Frame O;
            CaravanDrive::Solve(O,I);
            for(const auto& J:O.Part)
            {
                const auto T=J.Reach(17);
                const FTransform M(FRotator(J.Pitch,J.Yaw,J.Roll).Quaternion(),FVector(J.At.X,J.At.Y,J.At.Z),FVector(J.SX,1,1));
                if(!M.TransformPosition(FVector(17,0,0)).Equals(FVector(T.X,T.Y,T.Z),.0001))
                {AddError(TEXT("Joint basis mismatch"));return false;}
            }
        }
    }
    return true;
}
#endif
