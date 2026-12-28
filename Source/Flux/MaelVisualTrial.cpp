#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "MaelVisual.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace MaelProof
{
struct FState { int32 Stage=0,Checks=0;float Since=0;bool Spawned=false; };
static bool Inspect(const FHostile& B,bool Classic)
{
    if(!IsValid(B.Actor)||!B.Core)return false;
    for(auto* P:B.Limb)if(!IsValid(P))return false;
    if(Classic)return !B.Mael;
    if(!MaelVisual::Bound(B))return false;
    const auto& R=*B.Mael;
    const bool Kraken=B.Type==11;
    if(R.Pieces!=(Kraken?40:34)||R.Triangles<18000||R.Triangles>34000||R.Sections>300)return false;
    int Count=0;
    for(int K=0;K<R.Pieces;++K)
    {
        auto* M=R.Part[K];
        if(!IsValid(M)||!M->IsRegistered()||!M->IsVisible()||M->GetOwner()!=B.Actor||
           M->GetComponentTransform().ContainsNaN()||M->GetAttachParent()!=B.Actor->GetRootComponent()||
           M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||!M->GetNumSections())return false;
        Count+=int(R.Lamps[K].IsValid());
        for(int N=0;N<M->GetNumSections();++N)
            if(!M->GetMaterial(N)||M->GetProcMeshSection(N)->ProcIndexBuffer.IsEmpty())return false;
    }
    if(Count!=4)return false;
    for(int Slot=0;Slot<3;++Slot)
    {
        const int Id=Kraken?(Slot==2?1:21+6*Slot):(12+6*Slot);
        const FVector Aim=MaelVisual::Target(B,Slot);
        const FVector Local(Kraken?(Slot==2?21:15):22,0,0);
        const auto* Mat=R.Lamps[Id].Get();
        if(!Mat||!R.Part[Id]->GetComponentTransform().TransformPosition(Local).Equals(Aim,.025)||
           !FMath::IsFinite(FVector::Dist(Aim,MaelVisual::Muzzle(B,Slot)))||
           (Slot==(Kraken?2:1)&&FVector::Dist(B.At(164),Aim)>=28*B.Scale))return false;
        const int State=R.Code[Id]/128;
        if((B.Surge.Broken&(1<<Slot))&&B.Surge.Open<=0&&State!=1)return false;
        if((B.Surge.Lit&~B.Surge.Broken&(1<<Slot))&&B.Surge.Open<=0&&B.Surge.Raise<=0&&State!=2)return false;
        if(B.Surge.Open>0&&Slot==(Kraken?2:1)&&State!=5)return false;
    }
    return true;
}
}
void FluxMaelVisualTrial(AField& F,float Previous)
{
    using namespace MaelProof;
    static FState S;
    if(Previous<=0)S={};
    const bool Old=FParse::Param(FCommandLine::Get(),TEXT("LegacyMael"));
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto End=[&](const TCHAR* Reason)
    {
        if(Reason)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("MaelVisual FAIL %s stage %d"),Reason,S.Stage);
        }
        else UE_LOG(LogTemp,Display,TEXT("MaelVisual complete PASS legacy=%d views=%d checks=%d"),int(Old),S.Stage,S.Checks);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(TEXT("requires offscreen disposable trial"));return;}
    if(F.Clock>55){End(TEXT("timeout"));return;}
    F.Ready=true;
    if(F.Clock<.2f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(S.Stage>=18){End(nullptr);return;}
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Eye){End(TEXT("camera"));return;}
    const int V=S.Stage%9;
    const bool K=S.Stage<9;
    const FVector Center(V==8?2180:V==1?656:867,0,0);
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
        F.AddBot(K?11:21);
        S.Since=F.Clock;S.Spawned=true;
    }
    if(F.Bots.Num()!=1){End(TEXT("population"));return;}
    auto& B=F.Bots[0];
    B.Pos=B.Prev=Center;B.Scale=K?1.7f:1.86f;B.Turn=180+(V==1?27:V==3?-24:0);
    B.Wind=0;B.Attack=999;B.Stun=0;B.Strike=0;B.Max=B.HP=4000;
    B.Lock=F.GetActorLocation();B.Phase=V==1?1.14f:.15f;B.Stride=V==1?.93f:0.f;
    PC->SetControlRotation((B.At(K?119:108)-F.Eye->GetComponentLocation()).Rotation());
    using E=Maelstrom::ECast;
    auto& U=B.Surge;
    U.Pattern=K?(V==3?E::Lash:V==4?E::Ripples:E::Undertow):(V==3?E::Crossfire:V==4?E::Chorus:E::Trident);
    const int Mask=K?3:7;
    U.Want=V==3?1:Mask;U.Lit=V<2||V==5?0:U.Want;U.Broken=V==6?1:V==7?Mask:0;
    U.Open=V==7?1.f:0;U.Rage=V>=4;U.Raise=V==5?1.f:0;U.Struck=V==6?.29f:0;
    U.Charge=U.Lit?.94f:0;
    F.Anim(B,0,0);
    if(!Inspect(B,Old)){End(TEXT("binding, lamp or socket mismatch"));return;}
    ++S.Checks;
    U.Want=U.Lit=0;
    if(F.Clock-S.Since<.4f)return;
    static const TCHAR* Views[]={TEXT("Rest"),TEXT("Stride"),TEXT("Charge"),TEXT("Cross"),TEXT("Chorus"),TEXT("Fire"),TEXT("Broken"),TEXT("Open"),TEXT("Far")};
    const FString Name=FString(Old?TEXT("MaelOld"):TEXT("Mael"))+(K?TEXT("Kraken"):TEXT("Hydra"))+Views[V];
    if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("MaelVisual view %s parts=%d tris=%d sections=%d"),*Name,B.Mael?B.Mael->Pieces:0,B.Mael?B.Mael->Triangles:0,B.Mael?B.Mael->Sections:0);
    ++S.Stage;S.Spawned=false;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxMaelKinematics,"Flux.Maelstrom.Sockets",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxMaelKinematics::RunTest(const FString&)
{
    for(int C=1;C<=6;++C)
    {
        MaelKinetics::FPose P;
        MaelKinetics::FState I;
        I.Cast=C;I.Kraken=C<=3;I.Want=I.Lit=I.Kraken?3:7;
        for(int F=0;F<180;++F)
        {
            I.Time=F/60.f;I.Aim=-14;I.Step=F*.11f;I.Walk=.6f;
            I.Charge=F<100?F*.01f:0;I.Raise=F>=100?FMath::Max(0.f,1-(F-100)*.04f):0;
            I.Broken=F>=68?1:0;
            MaelKinetics::Solve(I,P,1.f/60);
            const float D=MaelKinetics::Length(P.Target[I.Kraken?2:1]-MaelKinetics::V3{0,0,164});
            if(!FMath::IsFinite(D)||D>=28){AddError(TEXT("Critical sample detached"));return false;}
        }
    }
    return true;
}
#endif
