#include "Field.h"
#include "AetherKinetics.h"
#include "Wildhunt.h"
#include "WitnessOptic.h"
#if !UE_BUILD_SHIPPING
#include "VanguardVisual.h"
#include "VanguardKinetics.h"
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

namespace WitnessProof
{
struct FState { int32 Stage=0,Checks=0;float Since=0;bool Spawned=false; };
static bool Inspect(const FHostile& B,int32 Kind,int32 Tier)
{
    if(!B.PatrolRig.IsValid()||!IsValid(B.Actor)||!IsValid(B.Core)||B.Patrol.Kind!=Kind)return false;
    const auto& R=*B.PatrolRig;
    if(R.Rank!=B.Patrol.Rank||R.Style!=Kind||R.Tier!=Tier||R.Sections[0]!=25||R.Sections[1]!=(R.Rank?20:16)||
       R.Triangles[0]>(R.Rank?19000:12000)||R.Triangles[1]>(R.Rank?2400:1600)||R.Light<0||!R.Iris.IsValid()||!R.Arms.IsValid())return false;
    if(B.Core!=R.Part[3]||FVector::Dist(B.At(164),B.Core->GetComponentLocation())>24.1)return false;
    int32 Count=0,Eye=0,Lamps=0;
    for(auto* M:R.Part)
    {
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
            Lamps+=int32(M->GetMaterial(S)==R.Arms.Get());
        }
    }
    if(Count!=R.Sections[Tier]||Eye!=1||Lamps!=3)return false;
    const auto A=VanguardVisual::Tip(B,0),C=VanguardVisual::Tip(B,1);
    if(!FMath::IsFinite(FVector::Dist(A,C))||FVector::Dist(A,C)<40)return false;
    if(R.Witness==VanguardVisual::ClassicWitness())return false;
    for(auto* Leaf:R.Leaf)
    {
        if(!R.Witness){if(Leaf)return false;continue;}
        if(!IsValid(Leaf)||!Leaf->IsRegistered()||Leaf->GetAttachParent()!=R.Part[3]||
           Leaf->IsVisible()!=(Tier==0)||Leaf->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
           Leaf->GetComponentTransform().ContainsNaN()||Leaf->GetNumSections()!=1)return false;
        const auto* Data=Leaf->GetProcMeshSection(0);
        if(!Data||Data->bEnableCollision||Data->ProcIndexBuffer.IsEmpty())return false;
    }
    const auto Critical=Wildhunt::Sample(B,3);
    if(!Critical.Critical||Critical.Radius!=28.f||Wildhunt::Sample(B,2).Critical)return false;
    const auto Target=B.Actor->GetActorTransform().TransformPosition(FVector(20,0,164));
    if(!Critical.Center.Equals(Target,.02))return false;
    if(!Tier&&R.Witness&&FVector::Dist(Critical.Center,R.Part[3]->GetComponentLocation())>5.)return false;
    const auto Port=B.Actor->GetActorTransform().TransformPosition(FVector(32,0,122));
    return VanguardVisual::Muzzle(B).Equals(Port,.025);
}
}
void FluxWitnessTrial(AField& F,float Previous)
{
    using namespace WitnessProof;
    static FState S;
    if(Previous<=0)S={};

    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto End=[&](const TCHAR* Reason)
    {
        if(Reason)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Witness FAIL %s stage %d"),Reason,S.Stage);
        }
        else UE_LOG(LogTemp,Display,TEXT("Witness complete PASS views=%d checks=%d"),S.Stage,S.Checks);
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
    if(F.Clock<.2f||(Shots&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(S.Stage>=21){End(nullptr);return;}
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Eye){End(TEXT("camera"));return;}
    const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicLieutenants"));
    const int32 V=S.Stage%3,Style=S.Stage/3,Rank=Style<4?0:Style-3;
    const int32 Kind=Rank?AetherGuard::HostGuild(Rank):Style+1;
    const int32 ExpectedRank=Classic?0:Rank;
    const FVector Center(V==0?216:V==1?445:237,0,0);
    if(!S.Spawned)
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
        PC->SetControlRotation(FRotator::ZeroRotator);
        F.P->Wave=Rank?14:12;
        F.P->JourneyId=1;
        F.AddBot(100+Kind);
        S.Since=F.Clock;S.Spawned=true;
    }
    if(F.Bots.Num()!=1){End(TEXT("population"));return;}
    auto& B=F.Bots[0];
    B.Pos=B.Prev=Center;B.Turn=V==0?205.f:180.f;
    B.Attack=999;B.Strike=B.Stun=B.Flash=B.Wind=0;B.HP=B.Max=4000;
    B.Lock=F.GetActorLocation();B.Phase=.9f;
    {
        if(B.Patrol.Kind!=Kind||!B.PatrolRig.IsValid()||B.Patrol.Rank!=ExpectedRank)
            {End(TEXT("override or asset fallback"));return;}
        auto& U=B.Patrol;
        if(S.Since==F.Clock)
        {
            auto* Original=B.Core;
            for(const int32 Range:{2200,1850,1580,1820})
            {
                B.Pos.X=Range;
                VanguardVisual::Pose(F,B,0,0);
                if(!Inspect(B,Kind,Range==2200||Range==1850?1:0)||B.Core!=Original)
                {End(TEXT("tier or stable attachment"));return;}
            }
            B.Pos=Center;
            VanguardVisual::Pose(F,B,0,0);
            if(V==2)
            {
                Vanguard::Begin(F,B);
                Vanguard::Hurt(F,B,false);
                if(!U.Telling||B.PatrolRig->Precision.Time>=0){End(TEXT("noncritical"));return;}
                Vanguard::Hurt(F,B,true);
                if(U.Telling||U.Breaks!=1||U.Broken<1.f||B.Wind!=0||
                   (B.PatrolRig->Witness&&B.PatrolRig->Precision.Time!=F.Clock))
                {End(TEXT("critical response"));return;}
            }
        }
        U.Telling=V==1;U.Broken=V==2?1.15f:0;
        B.WindMax=1;B.Wind=U.Telling?.08f:0;B.Flash=V==2?.075f:0;
        B.PatrolRig->Step=.19f;
        if(V==2&&B.PatrolRig->Witness)B.PatrolRig->Precision.Time=F.Clock-.059f;
        VanguardVisual::Pose(F,B,0,0);
        if(!Inspect(B,Kind,0)){End(TEXT("near attachments"));return;}
    }
    PC->SetControlRotation((B.At(V==1?106:157)-F.Eye->GetComponentLocation()).Rotation());
    ++S.Checks;
    if(F.Clock-S.Since<.38f)return;
    static const TCHAR* Views[]={TEXT("Face"),TEXT("Tell"),TEXT("Cut")};
    const FString Name=FString::Printf(TEXT("Witness%s%d%s"),VanguardVisual::ClassicWitness()?TEXT("Old"):TEXT(""),Style,Views[V]);
    if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("Witness view %s"),*Name);
    ++S.Stage;S.Spawned=false;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWitnessMatrices,"Flux.Witness.Optics",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWitnessMatrices::RunTest(const FString&)
{
    for(int32 Style=0;Style<7;++Style)
    {
        VanguardKinetics::FInput I;
        const int32 Rank=Style<4?0:Style-3;
        I.Kind=Rank?AetherGuard::HostGuild(Rank):Style+1;
        WitnessOptic::FHit Crit;
        if(!Crit.Touch(0)||Crit.Touch(.03f)){AddError(TEXT("Debounce"));return false;}
        for(int32 K=0;K<100;++K)
        {
            I.Age=K/60.f;
            I.Telling=K>30;I.Wind=K/100.f;
            I.Broken=K<30?.9f:0.f;
            I.Move=K%2?1.f:0.f;I.Step=K*.05f;
            VanguardKinetics::FFrame P;
            VanguardKinetics::FState Drive;
            VanguardKinetics::Follow(Drive,I,0);
            if(Rank)AetherGuard::Pose(P,I,Drive);else VanguardKinetics::Solve(P,I,Drive);
            auto Stock=P;
            auto Extra=WitnessOptic::Detail(P,I,Rank,Crit,false);
            const auto Gentle=WitnessOptic::Detail(Stock,I,Rank,Crit,true);
            for(int32 J=0;J<2;++J)
            {
                const auto& D=Extra.Leaf[J];
                const auto Q=D.At({9,0,14});
                const auto Loc=FRotator(D.Pitch,D.Yaw,D.Roll).RotateVector(FVector(9,0,14))+FVector(D.P.X,D.P.Y,D.P.Z);
                if(Gentle.Blink!=0||!Loc.Equals(FVector(Q.X,Q.Y,Q.Z),.001)||
                   MoonStride::Length(P.Tip[J]-Stock.Tip[J])>.0001f||
                   MoonStride::Length(P.Part[3].P-MoonStride::V{20,0,164})>5.f)
                {AddError(TEXT("Witness pose or socket"));return false;}
            }
        }
    }
    return true;
}
#endif
