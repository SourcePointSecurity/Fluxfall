#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "PursuitMotion.h"
#include "Wildhunt.h"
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

namespace PursuitProof
{
struct FState
{
    int32 Stage=0,Checks=0,Retiers=0;
    float Since=0;
    bool Placed=false;
};
static bool Verify(const FHostile& B,int32 Tier,bool Classic)
{
    const auto& Rig=B.Sight;
    if(!IsValid(B.Actor)||Rig.Tier!=Tier||Rig.Pursuit==Classic||!Rig.Signal.IsValid())return false;
    int32 Groups=0,Lamps=0,Faces=0;
    for(int32 I=0;I<12;++I)
    {
        auto* Part=Rig.Part[I];
        if(I>=SightlineVisual::Count(Tier)){if(Part)return false;continue;}
        if(!IsValid(Part)||!Part->IsRegistered()||Part->GetOwner()!=B.Actor||
           Part->GetAttachParent()!=B.Actor->GetRootComponent()||!Part->IsVisible()||
           Part->GetNumSections()<1||Part->GetComponentTransform().ContainsNaN()||
           Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||(I<4&&B.Limb[I]!=Part))return false;
        for(int32 S=0;S<Part->GetNumSections();++S)
        {
            const auto* Section=Part->GetProcMeshSection(S);
            if(!Section||!Part->GetMaterial(S)||Section->ProcIndexBuffer.IsEmpty())return false;
            if(!Classic&&Section->bEnableCollision)return false;
            ++Groups;
            Lamps+=int32(Part->GetMaterial(S)==Rig.Signal.Get());
            Faces+=Section->ProcIndexBuffer.Num()/3;
        }
    }
    if(!Classic&&(Groups!=(Tier?8:15)||Lamps!=3||Faces>(Tier==2?1200:Tier?1950:13500)))return false;
    for(int32 K=0;K<4;++K)
    {
        const auto P=Wildhunt::Sample(B,K);
        if(P.Critical!=(K==3)||!P.Center.Equals(B.At(35+43*K),.005)||P.Radius!=(K==3?28.f:39.f)*B.Scale)return false;
    }
    if(!Classic)
    {
        const auto Target=Wildhunt::Sample(B,3);
        auto* Head=Rig.Part[Tier?4:5];
        const auto* Section=Head->GetProcMeshSection(1);
        if(!Section)return false;
        for(const auto& V:Section->ProcVertexBuffer)
            if(FVector::Dist(Head->GetComponentTransform().TransformPosition(V.Position),Target.Center)>=Target.Radius)return false;
    }
    return true;
}
}

void FluxPursuitTrial(AField& F,float Previous)
{
    using namespace PursuitProof;
    static FState S;
    if(Previous<=0)S={};
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicPursuit"))||
        FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"))||StudioMotion::Legacy();
    auto End=[&](const TCHAR* Problem)
    {
        if(Problem)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Pursuit FAIL %s stage=%d"),Problem,S.Stage);
        }
        else UE_LOG(LogTemp,Display,TEXT("Pursuit complete PASS classic=%d views=%d checks=%d tiers=%d"),
            int32(Classic),S.Stage,S.Checks,S.Retiers);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(TEXT("disposable offscreen trial only"));return;}
    if(F.Clock>60){End(TEXT("timeout"));return;}
    F.Ready=true;
    if(F.Clock<.2f)return;
    F.Wait=.35f;
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Eye){End(TEXT("camera"));return;}
    if(auto* H=PC->GetHUD())H->bShowHUD=false;
    if(Shots&&FScreenshotRequest::IsScreenshotRequested())return;
    if(S.Stage>=8){End(nullptr);return;}
    const int32 V=S.Stage%4,Type=S.Stage<4?0:4;
    const float Distance=V==0?204.f:V==1?332.f:V==2?257.f:361.f;
    if(!S.Placed)
    {
        for(auto& Other:F.Bots)if(IsValid(Other.Actor))Other.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Spawn=999;F.Left=60;
        F.HasBoss=F.BossPending=false;F.Anomaly=0;F.SavePending=false;
        F.Evade=F.Bind=F.Shield=F.ToastTime=0;F.SinceHit=4;F.HP=F.P->MaxHP();
        F.Swap=F.Reload=F.Fire=F.Kick=0;
        F.SetActorHiddenInGame(true);
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        F.SetActorLocation(FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),false,nullptr,ETeleportType::TeleportPhysics);
        F.P->Wave=3;F.P->JourneyId=1;
        F.AddBot(Type);
        S.Since=F.Clock;S.Placed=true;
    }
    if(F.Bots.Num()!=1){End(TEXT("population"));return;}
    auto& B=F.Bots[0];
    B.Pos=B.Prev=FVector(Distance,0,0);
    B.Turn=V==0?155.f:V==1?183.f:V==2?222.f:148.f;
    B.Attack=999;B.HP=B.Max=4000;B.Stun=0;
    B.Phase=1.27f;B.Stride=V==0?.83f:0.f;
    B.Pattern=V>=2?1:0;
    B.Lock=F.GetActorLocation();
    B.WindMax=Type?.55f:.32f;B.Wind=V==1?.386f*B.WindMax:0.f;
    B.Strike=V==2?.34f:0.f;B.Dash=Type&&V==2?.25f:0.f;
    B.Flash=V==3?.11f:0.f;
    if(B.Type!=Type||B.Sight.Tier<0){End(TEXT("host or rig missing"));return;}
    if(S.Since==F.Clock)
    {
        auto* Anchor=B.Limb[0];
        for(int32 Tier:{0,1,2,1,0})
        {
            if(!SightlineVisual::Retier(B,Tier)){End(TEXT("retier"));return;}
            F.Anim(B,0,0);
            if(B.Limb[0]!=Anchor||!Verify(B,Tier,Classic)){End(TEXT("attachment, signal, budget or body sample"));return;}
            ++S.Retiers;
        }
    }
    const auto Wind=B.Wind,Strike=B.Strike,Dash=B.Dash;
    F.Anim(B,0,0);
    if(!Verify(B,0,Classic)||B.Wind!=Wind||B.Strike!=Strike||B.Dash!=Dash)
    {End(TEXT("changed combat state or invalid close rig"));return;}
    if(!Classic&&V==1&&B.Sight.LightCode<29){End(TEXT("warning light"));return;}
    if(!Classic&&V==2)
    {
        const auto* Arm=B.Sight.Part[10];
        const auto Tip=Arm->GetRelativeTransform().TransformPosition(Type?FVector(5,0,-75):FVector(1,0,-60));
        if(Tip.X<105||FMath::Abs(Tip.Y)>25||Tip.Z<20||Tip.Z>57){End(TEXT("premature recovery"));return;}
    }
    PC->SetControlRotation((B.At(V==0?141:V==2?126:105)-F.Eye->GetComponentLocation()).Rotation());
    ++S.Checks;
    if(F.Clock-S.Since<.34f)return;
    const TCHAR* Views[]={TEXT("Advance"),TEXT("Tell"),TEXT("Contact"),TEXT("Hurt")};
    const auto Name=FString::Printf(TEXT("Pursuit%s%d%s"),Classic?TEXT("Old"):TEXT(""),Type,Views[V]);
    if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("Pursuit view %s"),*Name);
    ++S.Stage;S.Placed=false;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPursuitContact,"Flux.Pursuit.Contact",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPursuitContact::RunTest(const FString&)
{
    for(int32 Type:{0,4})for(int32 Side:{-1,1})for(int32 Tier=0;Tier<3;++Tier)
    {
        SightlineMotion::FInput I{Type,Tier,0,0,0,0,.62f,0,0,0,0,float(Side)};
        SightlineMotion::FJoint Pose[12]{};
        if(PursuitMotion::Evaluate(I,0,Pose,nullptr,-1)<6.f){AddError(TEXT("Wind"));return false;}
        I.Wind=1;
        PursuitMotion::Evaluate(I,0,Pose,nullptr,-1);
        I.Wind=0;I.Strike=.34f;
        SightlineMotion::FJoint Release[12]{};
        PursuitMotion::Evaluate(I,0,Release,nullptr,-1);
        const int32 Lead=(Tier?2:10)+(Side>0);
        if(FMath::Abs(Release[Lead].Pitch-Pose[Lead].Pitch)>.01f){AddError(TEXT("Contact timing"));return false;}
        const auto& A=Release[Lead];
        const float Z=(Type?-75.f:-60.f)*A.Stretch;
        const auto P=SightlineMotion::At(A,Type?5.f:1.f,0,Z);
        const FVector Q=FRotator(A.Pitch,A.Yaw,A.Roll).RotateVector(FVector(Type?5:1,0,Z))+FVector(A.X,A.Y,A.Z);
        if(!Q.Equals(FVector(P.X,P.Y,P.Z),.002)){AddError(TEXT("Pose parity"));return false;}
    }
    return true;
}
#endif
