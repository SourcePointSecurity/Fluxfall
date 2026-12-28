#include "Field.h"
#include "AetherKinetics.h"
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

namespace AetherProof
{
struct FState { int32 Stage=0,Checks=0;float Since=0;bool Spawned=false; };
static bool Inspect(const FHostile& B,int32 Kind,int32 Tier)
{
    if(!B.PatrolRig.IsValid()||!IsValid(B.Actor)||!IsValid(B.Core)||B.Patrol.Kind!=Kind)return false;
    const auto& R=*B.PatrolRig;
    if(R.Rank!=B.Patrol.Rank||R.Style!=Kind||R.Tier!=Tier||R.Sections[0]!=25||R.Sections[1]!=(R.Rank?20:16)||
       R.Triangles[0]>19000||R.Triangles[1]>2400||R.Light<0||!R.Iris.IsValid()||!R.Arms.IsValid())return false;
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
    const auto Port=B.Actor->GetActorTransform().TransformPosition(FVector(32,0,122));
    return VanguardVisual::Muzzle(B).Equals(Port,.025);
}
}
void FluxAetherGuardTrial(AField& F,float Previous)
{
    using namespace AetherProof;
    static FState S;
    if(Previous<=0)S={};

    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto End=[&](const TCHAR* Reason)
    {
        if(Reason)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("AetherGuard FAIL %s stage %d"),Reason,S.Stage);
        }
        else UE_LOG(LogTemp,Display,TEXT("AetherGuard complete PASS views=%d checks=%d"),S.Stage,S.Checks);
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
    const int32 V=S.Stage%7,Rank=1+S.Stage/7,Kind=AetherGuard::HostGuild(Rank);
    const int32 ExpectedRank=V&&!Classic?Rank:0;
    const FVector Center(V==6?3000:V==2?760:430,0,0);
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
        F.P->Wave=V?14:12;
        F.P->JourneyId=1;
        F.AddBot(100+Kind);
        S.Since=F.Clock;S.Spawned=true;
    }
    if(F.Bots.Num()!=1){End(TEXT("population"));return;}
    auto& B=F.Bots[0];
    B.Pos=B.Prev=Center;B.Turn=V==2?206.f:180.f;
    B.Attack=999;B.Strike=B.Stun=B.Flash=B.Wind=0;B.HP=B.Max=4000;
    B.Lock=F.GetActorLocation();B.Phase=.9f;
    {
        if(B.Patrol.Kind!=Kind||!B.PatrolRig.IsValid()||B.Patrol.Rank!=ExpectedRank)
            {End(TEXT("override or asset fallback"));return;}
        auto& U=B.Patrol;
        if((V==3||V==4)&&S.Since==F.Clock)
        {
            VanguardVisual::Pose(F,B,0,0);
            Vanguard::Begin(F,B);
            if(V==4)
            {
                B.Wind=.001f;
                Vanguard::Step(F,B,.01f);
                // A blocked lane must fizzle. The staged pose still displays
                // the attack keyframe regardless of occlusion at the test seed.
                if(U.Casts+U.Fizzles!=1){End(TEXT("attack resolution"));return;}
                if(U.Casts&&U.Life>0&&ExpectedRank)
                {
                    const float Life=Rank==1?AetherGuard::Fence:Rank==3?AetherGuard::Swoop:
                        float(FVector::Dist2D(U.From,U.To)/AetherGuard::Shock);
                    if(FMath::Abs(U.Life-Life)>.002f){End(TEXT("commission lifetime"));return;}
                }
            }
        }
        if(V==5&&U.Breaks==0)
        {
            Vanguard::Begin(F,B);
            const float Duration=ExpectedRank?AetherGuard::Prepare(Rank):Vanguard::Tell(Kind);
            if(!U.Telling||FMath::Abs(B.Wind-Duration)>.001f){End(TEXT("tell timer"));return;}
            Vanguard::Hurt(F,B,false);
            if(!U.Telling){End(TEXT("body hit canceled tell"));return;}
            Vanguard::Hurt(F,B,true);
            if(U.Telling||U.Breaks!=1||U.Broken<1.f||B.Stun<(ExpectedRank?1.f:.7f)||B.Wind!=0)
                {End(TEXT("critical counter"));return;}
        }
        U.Telling=V==3||V==6;
        U.Run=Kind==4&&V==4?.54f:0;
        U.Broken=V==5?1.f:0;
        B.WindMax=1;B.Wind=U.Telling?.08f:0;B.Strike=V==4?.33f:0;
        B.PatrolRig->Step=V==2?1.11f:.19f;
        if(Kind==4&&V==4)B.Lift=41.f;
        if(V==2)
        {
            int32 Expected=1;
            for(const int32 Range:{2150,1850,1560,1850})
            {
                B.Pos.X=Range;if(Range==1560)Expected=0;
                VanguardVisual::Pose(F,B,0,0);
                if(!Inspect(B,Kind,Expected)){End(TEXT("tier"));return;}
            }
            B.Pos=Center;
        }
        VanguardVisual::Pose(F,B,0,V==2?254.f:0.f);
        if(!Inspect(B,Kind,int32(V==6))){End(TEXT("parts, lights or sockets"));return;}
    }
    PC->SetControlRotation((B.At(108)-F.Eye->GetComponentLocation()).Rotation());
    ++S.Checks;
    if(F.Clock-S.Since<.24f)return;
    static const TCHAR* Views[]={TEXT("Guild"),TEXT("Watch"),TEXT("Walk"),TEXT("Tell"),TEXT("Cast"),TEXT("Broken"),TEXT("Far")};
    const FString Name=FString::Printf(TEXT("Aether%s%d%s"),Classic?TEXT("Old"):TEXT(""),Rank,Views[V]);
    if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    UE_LOG(LogTemp,Display,TEXT("AetherGuard view %s"),*Name);
    ++S.Stage;S.Spawned=false;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAetherGuardMatrices,"Flux.Aether.GuardMatrices",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAetherGuardMatrices::RunTest(const FString&)
{
    for(int32 R=1;R<=3;++R)
    {
        const int32 G=AetherGuard::HostGuild(R);
        TestEqual(TEXT("pre-elite"),AetherGuard::Rank(1,12,G,false),0);
        TestEqual(TEXT("campaign"),AetherGuard::Rank(0,18,G,false),0);
        TestEqual(TEXT("Expedition"),AetherGuard::Rank(1,13,G,false),R);
        TestEqual(TEXT("classic"),AetherGuard::Rank(1,13,G,true),0);
        TestEqual(TEXT("Haven preserved"),AetherGuard::Rank(1,37,3,false),0);
    }
    for(int32 K:{1,2,4})
    {
        VanguardKinetics::FState S;
        VanguardKinetics::FInput I;
        I.Kind=K;I.Move=.65f;I.Lift=K==4?80:0;
        for(int32 N=0;N<150;++N)
        {
            I.Age=N/60.f;I.Step=N*.12f;I.Wind=N*.01f;I.Telling=N<100;
            I.Strike=N>=100?FMath::Max(.42f-(N-100)/60.f,0.f):0;
            I.Broken=N>130?1:0;
            VanguardKinetics::FFrame O;
            VanguardKinetics::Follow(S,I,1.f/60);
            AetherGuard::Pose(O,I,S);
            for(const auto& J:O.Part)
            {
                const auto T=J.At({1,2,3});
                const FTransform M(FRotator(J.Pitch,J.Yaw,J.Roll).Quaternion(),FVector(J.P.X,J.P.Y,J.P.Z),FVector(1,1,J.SZ));
                if(!M.TransformPosition(FVector(1,2,3)).Equals(FVector(T.X,T.Y,T.Z),.0001))
                {AddError(TEXT("Joint basis mismatch"));return false;}
            }
        }
    }
    return true;
}
#endif
