#include "VaultWorks.h"
#include "Sanctum.h"
#include "SanctumMotion.h"
#include "VaultRecall.h"
#include "Field.h"
#include "StormWarden.h"
#include "Components/CapsuleComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxVaultFloor,"Flux.Arena.Vaults",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxVaultFloor::RunTest(const FString&)
{
    for(int D=-1;D<=3;++D)for(int J=-1;J<=3;++J)
    {
        const int Id=D<0||J<0||D>2||J>2?-1:D*3+J;
        if(VaultPlan::Resolve(D,J)!=Id||VaultPlan::Valid(Id)!=(Id>=0))return TestTrue(TEXT("Room range"),false);
        if(Id>=0&&VaultPlan::Name(D,J).IsEmpty())return TestTrue(TEXT("Room title"),false);
    }
    for(int Hz:{20,30,60,120,144,240})
    {
        VaultPlan::FMotion Mark;
        int Starts=0,Stops=0;
        for(int J=0;J<Hz*8;++J)
        {
            const int N=FMath::Clamp((J/Hz+1)/2,0,3);
            Starts+=int(Mark.Set(N,N>1,N==3));
            Stops+=int(Mark.Step(1./Hz));
        }
        if(Starts!=3||Stops!=3||Mark.Set(0,false,false)||Mark.Gate()!=1.||Mark.Lid()!=1.)
            return TestTrue(TEXT("One actuation per interaction"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace VaultPlan
{
namespace Tour
{
struct FTrip
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Last;
    int Id=0,Step=0,Views=0,Checks=0;
    float Since=0;
    double Heading=0;
    bool End=false;
};
static bool Probe(AField& F,FTrip& R)
{
    UWorld* World=F.GetWorld();
    auto* Stage=Locate(World);
    const auto* Plan=Get(World);
    if(!Stage||!Plan||Resolve(Plan->Dungeon,Plan->Room)!=R.Id||!Stage->Loaded||Stage->Parts<18||
        Stage->Parts>40||Stage->Sections>398||!Stage->Lid.IsValid()||!Stage->DoorLamp.IsValid()||
        F.Nav.Spans.IsEmpty()||Stage->Motion.Done||Stage->Motion.Exit||Stage->Motion.Chest)return false;
    const FCollisionQueryParams Ignore(NAME_None,false,&F);
    const auto ClearBox=[&](FVector A,FVector B,float Radius,float Half)
    {
        const auto Up=FVector(0,0,Half+5.);
        ++R.Checks;
        return !World->SweepTestByChannel(A+Up,B+Up,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Radius,Half),Ignore);
    };
    if(Plan->Room==2)
    {
        const auto Plaza=FVector(3200,0,0);
        for(int I=0;I<36;++I)
        {
            const auto Edge=FRotator(0,I*10.,0).Vector()*2090.;
            if(!ClearBox(Plaza,Plaza+Edge,249.f,253.f))return false;
        }
    }
    F.Nav.Update(FVector::ZeroVector);
    for(int K=0;K<24;++K)if(!F.Nav.Connected(FluxSpawn(World,K)))return false;
    for(int K=0;K<3;++K)
    {
        const auto At=Plan->Goal[K];
        if(!Stage->Keys[K].IsValid()||!Stage->Mechanism[K].IsValid()||!Stage->Creases[K].IsValid()||
            !F.Nav.Connected(At)||!ClearBox(At,At+FVector(1,0,0),48.f,98.f))return false;
    }
    for(auto G:Plan->Guard)
        if(!F.Nav.Connected(G)||!ClearBox(G,G+FVector(1,0,0),250.f,254.f))return false;
    if(Plan->Room!=2)
    {
        // Leave a choice of separate refuges in the room.
        // Verify the actual collision shapes, grid connections and heights.
        TArray<FVector> Safe;
        for(int K=0;K<FRecall::Count;++K)
        {
            const FVector G=FRecall::At(*Plan,0,K);
            if(!FRecall::Member(*Plan,1,G)||FRecall::Member(*Plan,0,FluxSpawn(World,K)))return false;
            if(F.Nav.Connected(G)&&!Highline::Reserved(F.Nav.Spans,G)&&F.Nav.OnFloor(G).Equals(G,2.)&&
               ClearBox(G,G+FVector(1,0,0),91.f,135.f))Safe.Add(G);
        }
        double Span=0;
        for(const FVector& A:Safe)for(const FVector& B:Safe)Span=FMath::Max(Span,FVector::DistSquared2D(A,B));
        if(Safe.Num()<4||Span<5200.*5200.)return false;
        ++R.Checks;
    }
    if(!F.Nav.Connected(Plan->Chest)||!F.Nav.Connected(Plan->Exit))return false;
    for(int K=0;K<24;++K)
    {
        ++R.Checks;
        const FVector At=Plan->Chest+FRotator(0,K*15.,0).Vector()*176.;
        if(!ClearBox(At,At+FVector(1,0,0),43.f,98.f)||World->LineTraceTestByChannel(
            At+FVector(0,0,162),Plan->Chest+FVector(0,0,65),ECC_Visibility,Ignore))return false;
    }
    for(auto& Span:F.Nav.Spans)
    {
        if(!F.Nav.Connected(Span.At(0,0,Highline::Rise)))return false;
        FHitResult Floor;
        if(!World->LineTraceSingleByChannel(Floor,Span.At(0,0,474),Span.At(0,0,170),ECC_Visibility,Ignore)||
           FMath::Abs(Floor.ImpactPoint.Z-Highline::Rise)>3.)return false;
    }
    UE_LOG(LogTemp,Display,TEXT("VaultWorld map=%d parts=%d sections=%d checks=%d"),R.Id,Stage->Parts,Stage->Sections,R.Checks);
    R.Last=Stage->Mechanism[0];
    R.Heading=Stage->Mechanism[0]->GetRelativeRotation().Yaw;
    return true;
}
}
}
#endif

void FluxVaultWorldTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    static VaultPlan::Tour::FTrip R;
    if(Previous<=0||R.Owner.Get()!=&F){R=VaultPlan::Tour::FTrip{};R.Owner=&F;}
    if(R.End)return;
    auto* World=F.GetWorld();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Move=F.GetCharacterMovement();
    const FVector Here=F.GetActorLocation();
    const auto Fail=[&](const TCHAR* Event)
    {
        R.End=true;F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("VaultWorld FAIL %s scene=%d step=%d views=%d loc=%s clock=%.2f"),
            Event,R.Id,R.Step,R.Views,*Here.ToString(),F.Clock);
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!Move||!F.Test||F.Practice||F.Proof.Active||!F.TrialMode||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Fail(TEXT("requires disposable offscreen trial"));return;}
    const float Age=F.Clock-R.Since;
    if(F.Clock>100.f||Age>22.f||F.Dead||F.TrialFail){Fail(TEXT("timeout or earlier failure"));return;}
    if(F.Clock<.35f||FScreenshotRequest::IsScreenshotRequested())return;
    const auto Step=[&](int S){R.Step=S;R.Since=F.Clock;};
    const bool Study=FParse::Param(FCommandLine::Get(),TEXT("FluxSanctumViews"));
    const auto Snap=[&](const TCHAR* Stem)
    {
        const TCHAR* Prefix=FParse::Param(FCommandLine::Get(),TEXT("ClassicSanctums"))?TEXT("SanctumRef"):TEXT("Sanctum");
        const FString Name=Study?FString::Printf(TEXT("%s%s%d"),Prefix,Stem+5,R.Id):FString::Printf(TEXT("%s%d"),Stem,R.Id);
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("VaultWorld view %s"),*Name);
        ++R.Views;
    };
    const auto Axis=[&](float V)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::Gamepad_LeftY,V,FMath::Clamp(F.Clock-Previous,.001f,.05f),1,FPlatformTime::Cycles64()));
    };
    const auto Go=[&](FVector Foot,FVector Look)
    {
        Move->StopMovementImmediately();
        F.SetActorLocation(Foot+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Look-Foot-FVector(0,0,162)).Rotation());
    };
    F.Ready=true;F.Menu=F.Chart=F.Clear=F.SavePending=false;
    F.Wait=0.f;F.Spawn=600.f;F.Left=12;F.BossPending=false;F.Evade=2.f;
    F.LineOps.Present=false;F.Anomaly=0;F.ToastTime=0;
    F.Weapon->SetHiddenInGame(true,true);
    if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
    if(R.Step==0)
    {
        if(!R.Id)
        {
            for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
            F.Bots.Reset();
        }
        if(R.Id==9)
        {
            F.Sector();
            if(R.Last.IsValid()||VaultPlan::Get(World)||R.Views!=21){Fail(TEXT("scene cleanup"));return;}
            R.End=true;
            UE_LOG(LogTemp,Display,TEXT("VaultWorld complete PASS maps=9 views=%d checks=%d controller=3"),R.Views,R.Checks);
            FPlatformMisc::RequestExit(false);
            return;
        }
        BuildArena(World,757+7919*(R.Id+1),1,false,false,false,false,false,false,false,1,false,false,false,3+R.Id/3,R.Id);
        F.Nav.Init(World);
        if(R.Last.IsValid()||!VaultPlan::Tour::Probe(F,R)){Fail(TEXT("geometry, assembly or restart"));return;}
        if(Study)
        {
            const auto& P=VaultPlan::Skywork::Gallery[R.Id];
            const FVector CameraPoint(P.X,P.Y,0);
            if(!F.Nav.Walkable(CameraPoint)){Fail(TEXT("sanctum gallery"));return;}
            Go(CameraPoint,FVector(P.AimX,P.AimY,P.AimZ));
        }
        else Go(FVector::ZeroVector,VaultPlan::Locate(World)->Machine+FVector(0,0,415));
        Step(1);return;
    }
    auto* Scene=VaultPlan::Locate(World);
    if(!Scene||!R.Last.IsValid()){Fail(TEXT("scene lost"));return;}
    const auto& Room=Scene->Plan;
    const auto& Span=F.Nav.Spans[0];
    const auto Foot=Here-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    if(R.Step==1)
    {
        if(Age<.62f)return;
        if(FMath::Abs(R.Last->GetRelativeRotation().Yaw-R.Heading)<.2f){Fail(TEXT("machine idle"));return;}
        if(Study&&!VaultPlan::ArtReady(Scene->Scenery.Get(),R.Id)){Fail(TEXT("sanctum scene"));return;}
        Snap(TEXT("VaultThreshold"));
        Step(2);return;
    }
    if(R.Step==2)
    {
        VaultPlan::Set(World,1,false,false);
        if(Room.Room==0)
        {
            const FVector Base=Span.At(-Span.Outer()-192.,0,0);
            Go(Base,Span.Center+FVector(0,0,162));Step(3);return;
        }
        Go(Room.Goal[1],Scene->Machine+FVector(0,0,387));
        Step(4);return;
    }
    if(R.Step==3)
    {
        const auto Way=Span.Local(Foot);
        if(Way.X< -82.)
        {
            PC->SetControlRotation(FRotator(0,Span.Vertical?90.:0.,0));
            Axis(1.f);return;
        }
        Axis(0.f);Move->StopMovementImmediately();
        PC->SetControlRotation((Scene->Machine+FVector(0,0,318)-Here).Rotation());
        Step(4);return;
    }
    if(R.Step==4)
    {
        if(Age<.79f)return;
        if(FVector::Dist2D(Foot,Room.Goal[1])>209.||FMath::Abs(Foot.Z-360.)>8.){Fail(TEXT("gallery walk"));return;}
        Snap(TEXT("VaultOverlook"));
        VaultPlan::Set(World,2,false,false);
        Step(5);return;
    }
    if(R.Step==5)
    {
        const auto C=Room.Chest;
        if(Age<.245f)Go(C+FRotator(0.,Scene->ChestYaw,0.).Vector()*223.,C+FVector(0,0,55));
        if(Age<.88f)return;
        VaultPlan::Set(World,3,true,true);
        Step(6);return;
    }
    VaultPlan::Set(World,1,false,false);
    if(Age<1.41f)return;
    if(Scene->Motion.Done!=3||Scene->Motion.Phase[2]!=1.||Scene->Motion.Lid()!=1.||Scene->Motion.Gate()!=1.||
       !Scene->Doors[1].IsValid()||Scene->Doors[1]->GetRelativeLocation().Y<556.){Fail(TEXT("mechanism latch"));return;}
    if(Room.Room==1)Snap(TEXT("VaultCoffer"));
    ++R.Id;Step(0);
#endif
}
