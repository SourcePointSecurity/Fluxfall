#include "Field.h"
#include "PolarGallery.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "TempestRoutes.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxDriftPlateTest,"Flux.Arena.DriftPlate",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxDriftPlateTest::RunTest(const FString& Parameters)
{
    for(int Rate:{20,30,60,120})
    {
        FDriftPlate P;
        const float Dt=1.f/Rate;
        const FVector On(0,0,94),Away(220,0,94);
        if(P.Advance(Dt,{0,0,300}) || P.Advance(Dt,Away) || P.Advance(Dt,On)!=1)
            return TestTrue(TEXT("ground entry only"),false);
        int Warn=0,Active=0;
        for(int I=0;I<10*Rate;++I)
        {
            int Cue=P.Advance(Dt,On);
            if(Cue==2)++Warn;
            if(Cue==1 || P.Armed || P.Lift()<0 || P.Lift()>1)return TestTrue(TEXT("no retrigger"),false);
            Active+=int(P.Lift()>.99);
        }
        if(Warn!=1 || Active<Rate*3 || Active>Rate*4 || P.Lift()!=0 ||
            P.Advance(Dt,Away)!=3 || P.Advance(Dt,On)!=1)
            return TestTrue(TEXT("full cycle, step off and back on"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace DriftQa
{
enum class EPhase { Begin, Approach, Walk, Raised, Drop, Depart, Station, Inside, Finish };
struct FVisit
{
    TWeakObjectPtr<AField> Owner;
    EPhase Phase=EPhase::Begin;
    int Index=0, Views=0, BarMask=0;
    float Since=0;
    FVector Start{},Center{},Along{},Across{};
    bool Taken=false,Done=false;
};
bool Rail(AField& F,const FDriftPlate& P,bool Up)
{
    auto Wall=[&](double H,ECollisionChannel Channel)
    {
        FVector Test=P.Face()+FVector(0,0,H);
        return F.GetWorld()->LineTraceTestByChannel(Test-P.Normal*153.,Test+P.Normal*153.,
            Channel,FCollisionQueryParams(NAME_None,false,&F));
    };
    const int Mask=int(Wall(64.,ECC_Pawn)) | int(Wall(64.,ECC_Visibility))<<1 |
        int(Wall(164.,ECC_Pawn))<<2 | int(Wall(164.,ECC_Visibility))<<3 |
        int(Wall(311.,ECC_Visibility))<<4;
    const int Expected=Up?11:3;
    if(Mask!=Expected){UE_LOG(LogTemp,Display,TEXT("DriftWorld rail at=%s mask=%d expected=%d"),*P.Face().ToString(),Mask,Expected);}
    return Mask==Expected;
}
bool Flanks(AField& F,const FDriftPlate& P)
{
    float Radius,Half;
    F.GetCapsuleComponent()->GetScaledCapsuleSize(Radius,Half);
    if(!F.Nav.Walkable(P.Pad) || F.Nav.Walkable(P.Face())){
        UE_LOG(LogTemp,Display,TEXT("DriftWorld nav at=%s pad=%d wall=%d"),*P.Pad.ToString(),F.Nav.Walkable(P.Pad),F.Nav.Walkable(P.Face()));return false;
    }
    for(int Side:{-1,1})
    {
        FVector End=P.Face()+P.Side()*(416.*Side)+FVector(0,0,Half+5.);
        FVector Start=End-P.Normal*342.;
        FHitResult Obstacle;
        const bool Blocked=F.GetWorld()->SweepSingleByChannel(Obstacle,Start,End+P.Normal*212.,FQuat::Identity,ECC_Pawn,
           FCollisionShape::MakeCapsule(Radius,Half),FCollisionQueryParams(NAME_None,false,&F));
        if(!F.Nav.Walkable(End)||!F.Nav.Walkable(Start)||Blocked){
            UE_LOG(LogTemp,Display,TEXT("DriftWorld flank at=%s dir=%s side=%d start=%d end=%d block=%d by=%s contact=%s"),*P.Pad.ToString(),*P.Normal.ToString(),Side,
                F.Nav.Walkable(Start),F.Nav.Walkable(End),Blocked,*GetNameSafe(Obstacle.GetActor()),*Obstacle.ImpactPoint.ToString());
            return false;
        }
    }
    return true;
}
}
#endif

// Dispatch only from the isolated -FluxTrial -FluxDriftWorld developer path.
void FluxDriftTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using EPhase=DriftQa::EPhase;
    static DriftQa::FVisit Visit;
    if(Visit.Owner.Get()!=&F || Previous<=0){Visit=DriftQa::FVisit{};Visit.Owner=&F;}
    if(Visit.Done)return;
    auto Stop=[&](const TCHAR* Reason)
    {
        Visit.Done=true;
        if(Reason || F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("DriftWorld complete FAIL plan=%d phase=%d reason=%s at=%s"),
                36+Visit.Index,int(Visit.Phase),Reason?Reason:TEXT("prior failure"),*F.GetActorLocation().ToString());
        }
        else UE_LOG(LogTemp,Display,TEXT("DriftWorld complete PASS views=%d plates=20"),Visit.Views);
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC || !F.P || !F.TrialMode || !F.Test || F.Practice || F.Seed!=757 ||
       !FParse::Param(FCommandLine::Get(),TEXT("FluxDriftWorld")) ||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Stop(TEXT("disposable offscreen trial required"));return;
    }
    if(F.Clock<.12f)return;
    if(F.Clock>65 || F.Clock-Visit.Since>11.f){Stop(TEXT("timeout"));return;}
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Go=[&](EPhase Phase){Visit.Phase=Phase;Visit.Since=F.Clock;Visit.Taken=false;};
    auto Capture=[&](const TCHAR* Tag)
    {
        if(Shots && FScreenshotRequest::IsScreenshotRequested())return false;
        if(Visit.Taken)return true;
        FString Id=FString::Printf(TEXT("Drift%d%s"),36+Visit.Index,Tag);
        if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Id+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("DriftWorld shot %s"),*Id);
        ++Visit.Views; Visit.Taken=true;
        return false;
    };
    auto* World=F.GetWorld();
    auto* Movement=F.GetCharacterMovement();
    auto Place=[&](FVector Position,FVector AimAt)
    {
        F.SetActorLocation(Position,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((AimAt-F.Eye->GetComponentLocation()).Rotation());
    };
    F.Ready=true;
    const float Elapsed=F.Clock-Visit.Since;
    if(Visit.Phase==EPhase::Begin)
    {
        static const TCHAR* Names[]={TEXT("Tideglass Terminal"),TEXT("Meridian Forge"),TEXT("Choir Vault"),TEXT("Parallax Exchange")};
        F.P->CacheWave=0;F.P->Wave=PolarGallery::Sector(F.Seed,36+Visit.Index);
        F.Sector(); F.Anomaly=0;F.Spawn=999;F.Left=1;F.BossPending=false;
        for(auto& B:F.Bots)if(B.Actor)B.Actor->Destroy();
        F.Bots.Reset();
        F.Weapon->SetHiddenInGame(true,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
        if(F.District!=Names[Visit.Index] || FluxPlates(World).Num()!=5 || F.P->DriftWave!=F.P->Wave)
        {Stop(TEXT("district or pad count"));return;}
        const auto Sites=FluxObjectiveSites(World);
        if(Sites.Num()!=5){Stop(TEXT("missing objective site"));return;}
        for(int J=0;J<5;++J)
        {
            const auto Fork=TempestRoutes::Pick(Sites,F.LayoutSeed,J);
            if(!Fork.Valid() || Fork.Alternate<0){Stop(TEXT("no second courier route"));return;}
        }
        bool AllReady=true;
        for(const auto& Plate:FluxPlates(World)){
            const bool Rail=DriftQa::Rail(F,Plate,false),SideClear=DriftQa::Flanks(F,Plate);
            if(!Plate.Armed)UE_LOG(LogTemp,Display,TEXT("DriftWorld disarmed at=%s"),*Plate.Pad.ToString());
            AllReady&=Rail&&SideClear&&Plate.Armed;
        }
        if(!AllReady){Stop(TEXT("initial collision, flank or state"));return;}
        const auto* Room=FluxMap(World).FindByPredicate([](const FFluxMapRect& R)
        {return R.Kind==2 && R.Half.X>1730 && R.Half.Y>1730;});
        if(!Room){Stop(TEXT("missing terminal"));return;}
        Visit.Center=Room->Center;
        const FVector A=Visit.Center+FVector(0,0,74);
        bool Side=World->LineTraceTestByChannel(A+FVector(1450,0,0),A+FVector(1870,0,0),ECC_Pawn,
            FCollisionQueryParams(NAME_None,false,&F));
        Visit.Along=Side?FVector::RightVector:FVector::ForwardVector;
        Visit.Across=FVector::CrossProduct(FVector::UpVector,Visit.Along);
        if((Visit.Along|Visit.Center)>0) Visit.Along=-Visit.Along;
        if((Visit.Across|Visit.Center)>0) Visit.Across=-Visit.Across;
        const auto* Intro=FluxPlates(World).FindByPredicate([](const FDriftPlate& P){return P.Pad.Size2D()<2500.;});
        if(!Intro){Stop(TEXT("missing first approach"));return;}
        Visit.Start=Intro->Pad-Intro->Normal*721.+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3.);
        Movement->StopMovementImmediately();Movement->GravityScale=1;
        Place(Visit.Start,Intro->Face()+FVector(0,0,78));
        Movement->SetMovementMode(MOVE_Falling);
        Visit.BarMask=0;
        Go(EPhase::Approach);return;
    }
    const auto* Pad=FluxPlates(World).FindByPredicate([](const FDriftPlate& P){return P.Pad.Size2D()<2500.;});
    if(!Pad){Stop(TEXT("lost plate state"));return;}
    switch(Visit.Phase)
    {
    case EPhase::Approach:
        if(Elapsed>.62f && Capture(TEXT("Approach")))Go(EPhase::Walk);
        break;
    case EPhase::Walk:
        if(Pad->Armed)
        {
            if(Elapsed>2.f){Stop(TEXT("missed trigger"));return;}
            F.AddMovementInput(Pad->Normal,1.f);return;
        }
        if(!Movement->IsMovingOnGround() || FVector::Dist2D(Visit.Start,F.GetActorLocation())<560.)
        {Stop(TEXT("did not walk onto pad"));return;}
        Movement->StopMovementImmediately();
        PC->SetControlRotation((Pad->Face()+FVector(0,0,144)-F.Eye->GetComponentLocation()).Rotation());
        Go(EPhase::Raised);break;
    case EPhase::Raised:
        if(Pad->Lift()<.999 || Elapsed<.54f)return;
        if(!DriftQa::Rail(F,*Pad,true) || !DriftQa::Flanks(F,*Pad))
        {Stop(TEXT("deployed cover failed LOS or blocked movement"));return;}
        if(Capture(TEXT("Raised")))Go(EPhase::Drop);
        break;
    case EPhase::Drop:
        Visit.BarMask|=1<<Pad->Bars();
        if(Pad->Age<FDriftPlate::Down)return;
        if(Visit.BarMask!=31 || !DriftQa::Rail(F,*Pad,false) || Pad->Armed)
        {Stop(TEXT("meter, sight or premature retrigger"));return;}
        if(!Visit.Index && Pad->Age<FDriftPlate::Recharge)return;
        Go(EPhase::Depart);break;
    case EPhase::Depart:
        if(FVector::Dist2D(F.GetActorLocation(),Pad->Pad)<267.)
        {
            F.AddMovementInput(-Pad->Normal,1.f);return;
        }
        if(!Visit.Index && !Pad->Armed){Stop(TEXT("step off failed to rearm"));return;}
        Movement->StopMovementImmediately(); Movement->DisableMovement();
        Place(Visit.Center-Visit.Along*3190.-Visit.Across*2230.+FVector(0,0,2470),Visit.Center+FVector(0,0,1070));
        Go(EPhase::Station);break;
    case EPhase::Station:
        if(Elapsed>.72f && Capture(TEXT("Station")))
        {
            Place(Visit.Center-Visit.Along*1334.+Visit.Across*129.+FVector(0,0,103),
                Visit.Center-Visit.Across*193.+FVector(0,0,347));
            Go(EPhase::Inside);
        }
        break;
    case EPhase::Inside:
        if(Elapsed>.72f && Capture(TEXT("Inside")))
        {
            UE_LOG(LogTemp,Display,TEXT("DriftWorld OK district=%d wave=%d"),36+Visit.Index,F.P->Wave);
            if(++Visit.Index==4)Go(EPhase::Finish);else Go(EPhase::Begin);
        }
        break;
    case EPhase::Finish:Stop(Visit.Views==16?nullptr:TEXT("missing views"));break;
    default:Stop(TEXT("unexpected phase"));break;
    }
#endif
}
