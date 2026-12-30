#include "Breeze.h"
#include "Fathom.h"
#include "FrameSamples.h"
#include "Field.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRooftopTest,"Flux.Arena.Breeze",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRooftopTest::RunTest(const FString&)
{
    FluxAir::FPattern P;
    P.Sky.Clear();
    FluxDriftAir::FChoice Seats;
    P.Sky.Stamp(FVector(1900,2590,815),FVector(890,490,50),false);
    const auto Check=[](FVector){return false;};
    Seats.Inspect(P.Sky,{1900,2590,540},{290,340,24},Check);
    if(Seats.Right.Present())return TestTrue(TEXT("No build through overhead structure"),false);
    Seats.Inspect(P.Sky,{1850,-2450,540},{290,340,24},Check);
    if(!Seats.Left.Present())return TestTrue(TEXT("Exposed mounting plate"),false);
    for(int Zone=0;Zone<4;++Zone)
    {
        P.Climate=Zone;
        FluxDriftAir::FWake Marks;
        int Sent=0;
        for(int K=0;K<144;++K)
        {
            const double T=K/60.;
            FVector At(10.*K,0,0);
            Marks.Update(P,T,At,true);
            FluxAir::FView View{At+FVector(0,0,164),FVector(.8,0,-.6)};
            auto Sink=[&](const FluxAir::FCard&){++Sent;};
            if(Marks.Emit(P,T,View,2,1.,Sink)>2||Marks.Emit(P,T,View,0,1.,Sink)>0)
                return TestTrue(TEXT("Only unused slots"),false);
            View.Zoom=1;
            if(Marks.Emit(P,T,View,24,1.,Sink)>0)return TestTrue(TEXT("Aim stop"),false);
        }
        if(!Sent)return TestTrue(TEXT("Walking reaction"),false);
        Marks.Clear();
        FluxAir::FView View{FVector(1400,0,164),FVector(.8,0,-.6)};
        if(Marks.Emit(P,2.4,View,24,1.,[](const FluxAir::FCard&){}))
            return TestTrue(TEXT("No carryover"),false);
    }
    return true;
}
#endif

void FluxBreezeTrial(AField& F,float Prev)
{
#if !UE_BUILD_SHIPPING
    struct FVisit
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UProceduralMeshComponent> Prior;
        FFluxFrameSamples Times;
        FVector Station=FVector::ZeroVector;
        FRotator Start=FRotator::ZeroRotator;
        int Scene=0,Frame=0,Views=0,Emits=0;
        double Work=0.,Stop=0.;
        bool End=false;
    };
    static FVisit Tour;
    if(Prev<=0.f||Tour.Owner.Get()!=&F){Tour=FVisit{};Tour.Owner=&F;}
    if(Tour.End)return;
    auto* World=F.GetWorld();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Move=F.GetCharacterMovement();
    const auto Fail=[&](const TCHAR* Text)
    {
        Tour.End=true;F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("BreezeTrial FAIL %s scene=%d frame=%d"),Text,Tour.Scene,Tour.Frame);
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!Move||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||
        !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||F.Clock>145.f||F.Dead)
        {Fail(TEXT("disposable RenderOffscreen only or timeout"));return;}
    if(F.Clock<.35f||FScreenshotRequest::IsScreenshotRequested())return;
    const int Tier=FluxAir::Mode();
    if(Tier<1||Tier>2){Fail(TEXT("choose FluxWeather 1 or 2"));return;}
    const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicBreeze"));
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const int Id=Tour.Scene;
    // Seed 757 on the 192-district deck. Retain the clear, kiln,
    // glacier and quay climates even when regional weather is applied.
    static const int Wave[]={18,5,4,9};
    static const TCHAR* const Label[]={TEXT("Optic"),TEXT("Kiln"),TEXT("Frost"),TEXT("Quay")};
    const int Key=Classic?0:Tier;
    const auto Snap=[&](const TCHAR* Kind)
    {
        if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Breeze%d%s%s.png"),Key,Label[Id],Kind),false,false);
        ++Tour.Views;
    };
    const auto Drive=[&](float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::Gamepad_LeftY,Value,FMath::Clamp(F.Clock-Prev,.001f,.05f),1,FPlatformTime::Cycles64()));
    };
    F.Ready=true;F.Menu=F.Chart=F.SavePending=F.Clear=false;
    F.Wait=0;F.Spawn=555;F.Evade=2.f;F.Left=15;F.Anomaly=0;F.BossPending=false;
    F.LineOps.Present=false;
    if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
    if(!Tour.Frame)
    {
        if(!Id)
        {
            for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
            F.Bots.Reset();
        }
        if(Id==4)
        {
            F.Sector();
            if(Tour.Prior.IsValid()||Tour.Views!=8||((Key==2)!=(Tour.Emits>0))){Fail(TEXT("final summary"));return;}
            UE_LOG(LogTemp,Display,TEXT("BreezeTrial complete PASS mode=%d views=%d wakeCards=%d"),Key,Tour.Views,Tour.Emits);
            Tour.End=true;FPlatformMisc::RequestExit(false);return;
        }
        F.Tune[6]=1.f;
        F.OutputCab.Applied.Flash=100;
        Move->StopMovementImmediately();
        Move->DisableMovement();
        BuildArena(World,757+7919*Wave[Id],Id+1,false,false,false,false,false,false,false,Wave[Id]);
        F.Nav.Init(World);
        if(Tour.Prior.IsValid()){Fail(TEXT("stale component"));return;}
        const auto* Air=FluxWeatherProbe(World);
        if(!Air||Air->Actual!=Tier||Air->Pattern.Climate!=Id||!Air->FixedStep)
            {Fail(TEXT("weather climate or fallback"));return;}
        const auto& B=Air->Breeze;
        const auto& Pick=B.Choice.Left.Merit<B.Choice.Right.Merit?B.Choice.Left:B.Choice.Right;
        if(!Pick.Present()||B.Enabled==Classic||(Classic?B.Sites!=0:(B.Sites<1||B.Sites>Tier)))
            {Fail(TEXT("supported mounting surfaces"));return;}
        if(!Classic)
        {
            Tour.Prior=B.Rigs[0].Vanes[0];
            if(!Tour.Prior.IsValid()||!Tour.Prior->IsRegistered()||!Tour.Prior->GetNumSections()||
                Tour.Prior->IsCollisionEnabled()||Tour.Prior->CastShadow){Fail(TEXT("art or physics"));return;}
            Tour.Start=Tour.Prior->GetRelativeRotation();
        }
        Tour.Station=Pick.Base+FVector(0,0,240);
        const auto Eye=Tour.Station-Pick.Base.GetSafeNormal2D()*925.+FVector(0,0,39);
        F.SetActorLocation(Eye-FVector(0,0,68),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Tour.Station-Eye).Rotation());
        Tour.Times.Reset();
        ++Tour.Frame;return;
    }
    const auto* Air=FluxWeatherProbe(World);
    if(!Air||Air->Actual!=Tier){Fail(TEXT("scene reset"));return;}
    const auto& B=Air->Breeze;
    if(B.Live>24||Air->Parts[FluxAir::Surface].Live>Air->Pattern.Budget(FluxAir::Surface)||
        (Key<2&&B.Live)){Fail(TEXT("surface slot overflow"));return;}
    const int Capture=Shots?59:224;
    const int N=Tour.Frame++;
    if(N==49)
    {
        if(!Classic&&(!Tour.Prior.IsValid()||Tour.Prior->GetRelativeRotation().Equals(Tour.Start,.06))){Fail(TEXT("station swing"));return;}
        Snap(TEXT("Vane"));
    }
    if(N==64)Tour.Work=B.Work;
    if(!Shots&&N>64&&N<=Capture)Tour.Times.Add();
    if(N==Capture)
    {
        if(!Shots)Tour.Times.Report(TEXT("Breeze"),Key,Label[Id]);
        UE_LOG(LogTemp,Display,TEXT("BreezeTrial timing mode=%d scene=%s stations=%d meanCpuMs=%.5f"),
            Key,Label[Id],B.Sites,Shots?0.:(B.Work-Tour.Work)/160.);
        F.SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-43,0,0));
        Move->SetMovementMode(MOVE_Walking);
        Tour.Stop=F.Clock;return;
    }
    if(N<=Capture)return;
    const auto At=F.GetActorLocation();
    if(Tour.Stop>=0.)
    {
        if(At.X<1420.)
        {
            if(F.Clock-Tour.Stop>8.){Fail(TEXT("approach obstructed"));return;}
            Drive(1.f);
            if(At.X>602.&&Tour.Views==Id*2+1&&(B.Live>0||At.X>1148.))Snap(TEXT("Step"));
            return;
        }
        if(Tour.Views==Id*2+1)Snap(TEXT("Step"));
        Drive(0.f);
        Move->StopMovementImmediately();
        Tour.Emits+=B.Accepted;
        UE_LOG(LogTemp,Display,TEXT("BreezeTrial walk scene=%s steps=%d cards=%d peak=%d"),Label[Id],B.Steps,B.Accepted,B.Peak);
        F.Tune[6]=0.f;Tour.Stop=-double(N);return;
    }
    if(N+Tour.Stop<9)return;
    if(B.Live!=0){Fail(TEXT("motion off"));return;}
    ++Tour.Scene;
    Tour.Frame=0;
#endif
}
