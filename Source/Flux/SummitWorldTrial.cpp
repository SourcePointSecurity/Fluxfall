#include "SummitSite.h"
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSummitFloor,"Flux.Arena.Summit",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSummitFloor::RunTest(const FString&)
{
    for(int I=-1;I<3;++I)for(int Enemy=-1;Enemy<40;++Enemy)
    {
        const int Expected=I>=0?I:Enemy>=33&&Enemy<=35?Enemy-30:-1;
        if(SummitPlan::Resolve(I,Enemy)!=Expected)return TestTrue(TEXT("Summit mapping"),false);
    }
    for(int Hz:{20,30,60,120,144,240})
    {
        SummitPlan::FIndex Mark;
        int Starts=0,Stops=0;
        for(int J=0;J<Hz*6;++J)
        {
            const float T=float(J)/Hz;
            Starts+=int(Mark.Set(T>=2.f?2:1,FMath::Clamp(T-.1f,0.f,1.f),T));
            Stops+=int(Mark.Advance(T,1.f/Hz));
        }
        if(Starts!=1||Stops!=1||Mark.State!=2||Mark.Fraction!=1.f||Mark.Angle(6.f)!=360.f)
            return TestTrue(TEXT("Physical seal locks exactly once"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace SummitPlan
{
namespace Tour
{
struct FTrip
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Last;
    int Id=0,Step=0,Views=0,Checks=0;
    float Since=0;
    double Roll=0;
    bool End=false;
};
static bool Probe(AField& F,FTrip& R)
{
    UWorld* World=F.GetWorld();
    auto* Stage=Find(World);
    const int Zone=R.Id%3;
    if(!Stage||Stage->Zone!=R.Id||!Stage->Complete||Stage->Parts<21||Stage->Parts>52||
       !Stage->Rotor.IsValid()||Stage->Sections>520||F.Nav.Spans.Num()<2)return false;
    const FCollisionQueryParams Ignore(NAME_None,false,&F);
    const auto ClearBox=[&](FVector A,FVector B,float Radius,float Half)
    {
        const auto Up=FVector(0,0,Half+5.);
        ++R.Checks;
        return !World->SweepTestByChannel(A+Up,B+Up,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Radius,Half),Ignore);
    };
    const FVector Plaza=Center(Zone);
    for(int I=0;I<36;++I)
    {
        const auto Edge=FRotator(0,I*10.,0).Vector()*2090.;
        if(!ClearBox(Plaza,Plaza+Edge,249.f,253.f))return false;
    }
    F.Nav.Update(FVector::ZeroVector);
    for(int K=0;K<24;++K)if(!F.Nav.Connected(FluxSpawn(World,K)))return false;
    for(int K=0;K<3;++K)
    {
        if(!Stage->Seals[K].Face.IsValid()||!F.Nav.Connected(Seal(Zone,K)))return false;
        if(!ClearBox(Plaza,Veil(Zone,K),240.f,250.f)||!ClearBox(Plaza,Seal(Zone,K),52.f,98.f))return false;
        if(Stage->Seals[K].Needle.IsValid()!=Live(R.Id)||Read(World,K)!=0)return false;
        Signal(World,K,1);
        if(Read(World,K)!=int(Live(R.Id)))return false;
    }
    for(auto& Span:F.Nav.Spans)
    {
        if(!F.Nav.Connected(Span.At(0,0,Highline::Rise)))return false;
        FHitResult Floor;
        if(!World->LineTraceSingleByChannel(Floor,Span.At(0,0,474),Span.At(0,0,170),ECC_Visibility,Ignore)||
           FMath::Abs(Floor.ImpactPoint.Z-Highline::Rise)>3.)return false;
    }
    if(FluxObjectiveSites(World).Num()!=5||FluxSurveySites(World).Num()!=3)return false;
    UE_LOG(LogTemp,Display,TEXT("SummitWorld map=%d parts=%d sections=%d checks=%d"),R.Id,Stage->Parts,Stage->Sections,R.Checks);
    R.Last=Stage->Rotor;
    R.Roll=Stage->Rotor->GetRelativeRotation().Roll;
    return true;
}
}
}
#endif

void FluxSummitWorldTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    static SummitPlan::Tour::FTrip R;
    if(Previous<=0||R.Owner.Get()!=&F){R=SummitPlan::Tour::FTrip{};R.Owner=&F;}
    if(R.End)return;
    auto* World=F.GetWorld();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Move=F.GetCharacterMovement();
    const FVector Here=F.GetActorLocation();
    const auto Fail=[&](const TCHAR* Event)
    {
        R.End=true;F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("SummitWorld FAIL %s scene=%d step=%d views=%d loc=%s clock=%.2f"),
            Event,R.Id,R.Step,R.Views,*Here.ToString(),F.Clock);
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!Move||!F.Test||F.Practice||F.Proof.Active||!F.TrialMode||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Fail(TEXT("requires disposable offscreen trial"));return;}
    const float Age=F.Clock-R.Since;
    if(F.Clock>100.f||Age>22.f||F.Dead||F.TrialFail){Fail(TEXT("timeout or earlier failure"));return;}
    if(F.Clock<.35f||FScreenshotRequest::IsScreenshotRequested())return;
    const auto Step=[&](int S){R.Step=S;R.Since=F.Clock;};
    const auto Snap=[&](const TCHAR* Stem)
    {
        const FString Name=FString::Printf(TEXT("%s%d"),Stem,R.Id);
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("SummitWorld view %s"),*Name);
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
    const int Zone=R.Id%3;
    const auto Gate=SummitPlan::Seal(Zone,0);
    if(R.Step==0)
    {
        if(!R.Id)
        {
            for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
            F.Bots.Reset();
        }
        if(R.Id==6)
        {
            F.Sector();
            if(R.Last.IsValid()||SummitPlan::Venue(World)!=-1||R.Views!=12){Fail(TEXT("scene cleanup"));return;}
            R.End=true;
            UE_LOG(LogTemp,Display,TEXT("SummitWorld complete PASS maps=6 views=%d checks=%d controller=3"),R.Views,R.Checks);
            FPlatformMisc::RequestExit(false);
            return;
        }
        BuildArena(World,757+7919*(R.Id+1),1,false,false,false,false,false,false,false,1,false,false,false,R.Id);
        F.Nav.Init(World);
        if(R.Last.IsValid()||!SummitPlan::Tour::Probe(F,R)){Fail(TEXT("geometry, assembly or restart"));return;}
        Go(FVector::ZeroVector,FVector(6550,0,990));
        Step(1);return;
    }
    auto* Scene=SummitPlan::Find(World);
    if(!Scene||!Scene->Rotor.IsValid()){Fail(TEXT("scene lost"));return;}
    if(R.Step==1)
    {
        if(Age<.57f)return;
        if(FMath::Abs(Scene->Rotor->GetRelativeRotation().Roll-R.Roll)<.2f){Fail(TEXT("rotor motion"));return;}
        Snap(TEXT("SummitWorld"));
        Step(2);return;
    }
    if(R.Step==2)
    {
        if(R.Id>=3)
        {
            const auto Seat=F.Nav.Spans[0].At(0,0,Highline::Rise);
            Go(Seat,SummitPlan::Center(Zone)+FVector(0,0,337.));Step(4);return;
        }
        const auto Delta=Gate-Here;
        PC->SetControlRotation(Delta.GetSafeNormal2D().Rotation());
        if(Delta.SizeSquared2D()>86.*86.){Axis(1.f);return;}
        Axis(0.f);
        Step(3);return;
    }
    const auto Foot=Here-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    if(R.Step==3)
    {
        if(FVector::Dist2D(Foot,Gate)>SummitPlan::TriggerRadius||FMath::Abs(Foot.Z)>12.){Fail(TEXT("seal approach"));return;}
        PC->SetControlRotation(FRotator(-67.,-39.,0));
        SummitPlan::Signal(World,0,Age>=1.4f?2:1,Age/1.4f);
        if(Age<1.42f)return;
        SummitPlan::Signal(World,0,1);
        if(SummitPlan::Read(World,0)!=2||SummitPlan::Read(World,1)!=1){Fail(TEXT("secure latch"));return;}
        Step(4);return;
    }
    if(Age<.75f)return;
    if(R.Id>=3)
    {
        if(Foot.Z<326.){Fail(TEXT("gallery height"));return;}
        SummitPlan::Signal(World,0,2,1.f);
        if(SummitPlan::Read(World,0)!=0){Fail(TEXT("active campaign seal"));return;}
    }
    Snap(R.Id>=3?TEXT("SummitPass"):TEXT("SummitSeal"));
    ++R.Id;Step(0);
#endif
}
