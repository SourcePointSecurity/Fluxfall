#include "Cistern.h"
#include "Field.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Components/BoxComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTerraceDeck,"Flux.Arena.Zephyr",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxTerraceDeck::RunTest(const FString&)
{
    using namespace Zephyr;
    for(uint32 Seed=0;Seed<256;++Seed)
    {
        const uint32 Base=Seed*2654435761u;
        int Last=-1,Old=0;
        for(int Deck=0;Deck<8;++Deck)
        {
            bool Seen[Count]={};
            int Previous=-1;
            for(int Slot=1;Slot<=Count;++Slot)
            {
                const int Wave=Deck*Count+Slot;
                const int Id=Card(Base+uint32(Wave)*7919u,Wave);
                if(Id<0||Id>=Count||Id==Last||Seen[Id])
                    return TestTrue(TEXT("Each plan once per draw"),false);
                if(Id<First)
                {
                    ++Old;
                    if(Id!=Glasshouse::Card(Base+uint32(Old)*7919u,Old))
                        return TestTrue(TEXT("Canopy subsequence"),false);
                }
                else
                {
                    const int Theme=(Id-First)/4;
                    if(Theme==Previous||Last>=First||Slot<4)
                        return TestTrue(TEXT("Rotate regions and leave arrival space"),false);
                    Previous=Theme;
                }
                Last=Id;
                Seen[Id]=true;
            }
        }
    }
    return !HasAnyErrors();
}
#endif

#if !UE_BUILD_SHIPPING
extern bool FluxVerifyGallery(AField& F,const FCistern& C,int& Pads,int& Ramps);
namespace Zephyr
{
struct FGallery
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<AActor> PreviousScene;
    TWeakObjectPtr<UProceduralMeshComponent> PreviousRing;
    int Phase=0,Index=0,Views=0,Pads=0,Ramps=0,Landed=0,HighWater=0;
    bool Done=false,Sprint=false,Press=false,Held=false,Second=false,Flew=false,Shot=false;
    float Start=0.f,Takeoff=0.f;
    double Peak=0.;
};
}

// Movement tests start on the actual gallery and use unmodified input edges.
// Only the scene setup, reusable test loadout and photo angles are scripted.
void FluxZephyrTrial(AField& F,float Previous)
{
    static Zephyr::FGallery R;
    if(Previous<=0||R.Owner.Get()!=&F){R=Zephyr::FGallery{};R.Owner=&F;}
    if(R.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* World=F.GetWorld();
    auto* P=F.P.Get();
    auto* Move=F.GetCharacterMovement();
    auto* Plant=FluxWaterway(World);
    const auto Here=F.GetActorLocation();
    auto Go=[&](int Step){R.Start=F.Clock;R.Phase=Step;R.Shot=false;};
    auto Finish=[&](const TCHAR* Why)
    {
        R.Done=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Zephyr complete FAIL %s id=%d phase=%d time=%.2f position=%s peak=%.1f jumps=%d"),
                Why?Why:TEXT("prior failure"),150+R.Index,R.Phase,F.Clock,*Here.ToString(),R.Peak,F.AirStep.Launches);
        }
        else UE_LOG(LogTemp,Display,TEXT("Zephyr complete PASS maps=12 ramps=%d pads=%d flights=%d second=1 sections=%d views=%d"),
            R.Ramps,R.Pads,R.Landed,R.HighWater,R.Views);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Automation||F.Story||!PC||!P||!Move||
       !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Finish(TEXT("requires isolated offscreen trial"));return;}
    if(F.Clock<.26f||FScreenshotRequest::IsScreenshotRequested())return;
    const float Age=F.Clock-R.Start;
    if(F.Clock>146.f||Age>17.f||F.Dead){Finish(TEXT("timeout"));return;}
    F.Ready=true;F.SavePending=false;
    auto View=[&](const FString& Name,bool UI=false)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),UI,false);
        UE_LOG(LogTemp,Display,TEXT("Zephyr view %s"),*Name);
        ++R.Views;R.Shot=true;
    };
    auto Stage=[&](bool Play)
    {
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();F.Left=20;F.Spawn=999;F.BossPending=false;F.Anomaly=0;
        F.ToastTime=0;F.LineOps.Present=false;F.Menu=F.Chart=false;
        F.Weapon->SetHiddenInGame(!Play,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=Play;
    };
    const bool Extra=R.Index==12;
    if(R.Phase==0)
    {
        P->CampaignSeed=F.Seed=757;
        P->JourneyId=Extra?1:0;
        P->Spec=Extra?2:0;
        const int Id=Extra?0:R.Index;
        P->Wave=PolarGallery::Sector(F.Seed,150+Id);
        if(P->Wave<1){Finish(TEXT("missing district"));return;}
        if(Extra)
        {
            P->TrekHall=Driftbound::Hall(P->Wave);
            P->TrekSeals=0;P->TrekLane=Driftbound::Collection;P->TrekGun=P->Equipped;
        }
        if(Id%4==0&&!Extra)
        {
            // Force a partially looted sector from the previous 150-plan release.
            PolarGallery::Restore44(*P);
            P->LongreachWave=P->UndertowWave=P->WhitecapWave=P->RailheadWave=P->SkyvaultWave=P->CisternWave=P->CanopyWave=P->Wave;
            P->CacheMask=5;F.Sector();
            const auto Old=FluxDistrictName(F.LayoutSeed,false,false,false,false,false,false,false,P->Wave,false,false,false,true);
            if(P->ZephyrWave||P->CacheMask!=5||F.District!=Old||FluxZephyr(World))
            {Finish(TEXT("legacy cache migration"));return;}
        }
        P->CacheWave=0;F.Sector();
        Plant=FluxWaterway(World);
        if(!Plant||!Plant->Plan.Aerie()||Plant->Plan.Air.Id!=Id||P->ZephyrWave!=P->Wave||P->CacheMask||
           !FluxZephyr(World)||R.PreviousRing.IsValid()||R.PreviousScene.IsValid())
        {Finish(TEXT("selector or scene release"));return;}
        if(Id%4==0&&!Extra)
        {
            const FString District=F.District;
            P->CacheMask=5;F.Sector();Plant=FluxWaterway(World);
            if(!Plant||!Plant->Plan.Aerie()||P->CacheMask!=5||F.District!=District||F.Sluice.District>=0)
            {Finish(TEXT("new cache"));return;}
        }
        const auto& C=Plant->Plan;
        const auto& Site=C.Air;
        R.PreviousScene=Site.SoundAnchor;R.PreviousRing=Plant->Wind.Ring[0];
        R.HighWater=FMath::Max(R.HighWater,Plant->Sections);
        if(!R.PreviousScene.IsValid()||!Plant->Wind.Valid||!R.PreviousRing.IsValid()||Plant->Sections<20||Plant->Sections>600)
        {Finish(TEXT("scene assembly"));return;}
        for(auto& T:Plant->Tower)if(!T.IsValid()||!T->IsRegistered()||!T->GetNumSections()||T->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)
        {Finish(TEXT("tower assembly"));return;}
        if(Extra&&(F.Trek.Pending||!F.Trek.Mode(F))){Finish(TEXT("missing signed chapter"));return;}
        Stage(false);Move->DisableMovement();
        const auto& Ramp=C.Ramps[0];
        auto Ahead=(Ramp.High-Ramp.Low).GetSafeNormal2D();
        FVector Side(-Ahead.Y,Ahead.X,0);
        auto Camera=Ramp.Low-Ahead*991.+Side*867.+FVector(0,0,1727);
        auto Focus=Ramp.High+Ahead*919.;
        if(Id%4==0)
        {
            Ahead=(-C.Hero).GetSafeNormal2D();
            Side=FVector(-Ahead.Y,Ahead.X,0);
            Camera=C.Hero+Ahead*(Site.Region()==2?1490.:1250.)+Side*357.+FVector(0,0,221);
            Focus=C.Hero+FVector(0,0,Site.Region()==2?545.:479.);
        }
        if(Id%4==2)
        {
            const auto Door=C.Doors[0];
            Ahead=Door.GetRotation().RotateVector(FVector(1,0,0));
            Camera=Door.GetLocation()-Ahead*452.+FVector(0,0,96.);
            Focus=Camera-Ahead*1190.+FVector(0,0,147);
        }
        if(Id%4==3)
        {
            Ahead=(Site.Land-Site.Launch).GetSafeNormal2D();
            Camera=Site.Launch-Ahead*657.+FVector(0,0,98);
            Focus=Site.Land+Ahead*382.+FVector(0,0,55);
        }
        F.SetActorLocation(Camera,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Focus-Camera-FVector(0,0,68)).Rotation());
        Go(1);return;
    }
    if(!Plant||!Plant->Plan.Aerie()){Finish(TEXT("lost terrace"));return;}
    const auto& Plan=Plant->Plan;
    const auto& Site=Plan.Air;
    const auto Heading=(Site.Land-Site.Launch).GetSafeNormal2D();
    if(R.Phase==1)
    {
        if(Age<.43f)return;
        if(!Extra)
        {
            if(!FluxVerifyGallery(F,Plan,R.Pads,R.Ramps)){Finish(TEXT("gallery collision"));return;}
            if(Plant->Wind.Spin<=0.){Finish(TEXT("stationary rotor"));return;}
            View(FString::Printf(TEXT("Zephyr%d"),150+R.Index));
        }
        Go(2);return;
    }
    if(R.Phase==2)
    {
        const int PreviousMask=Site.CollectedMask;
        Zephyr::Mark(World,13);
        if(Site.CollectedMask!=5||Plant->Wind.Ring[0]->IsVisible()||!Plant->Wind.Ring[1]->IsVisible()||Plant->Wind.Ring[2]->IsVisible())
        {Finish(TEXT("seal mask"));return;}
        Zephyr::Mark(World,PreviousMask);
        R.Press=R.Held=R.Sprint=R.Flew=R.Second=false;R.Peak=0;
        F.SetActorLocation(Site.Launch-Heading*637.+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-9.,Heading.Rotation().Yaw,0.));
        Stage(true);
        Move->GravityScale=1;Move->JumpZVelocity=480;Move->SetMovementMode(MOVE_Walking);
        Move->StopMovementImmediately();
        Go(3);return;
    }
    auto Key=[&](FKey Button,bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Button,
            Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Stick=[&](float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftY,
            Value,FMath::Clamp(F.Clock-Previous,.001f,.05f),1,FPlatformTime::Cycles64()));
    };
    if(R.Phase==3)
    {
        if(Age<.34f)return;
        if(!R.Sprint){Key(EKeys::Gamepad_LeftThumbstick,true);R.Sprint=true;}
        const double X=FVector::DotProduct(Here-Site.Launch,Heading);
        if(!R.Press&&X>=-28.)
        {
            if(!Move->IsMovingOnGround()||X>132.){Finish(TEXT("runway"));return;}
            R.Takeoff=F.Clock;R.Press=R.Held=true;
            Key(EKeys::Gamepad_FaceButton_Bottom,true);
        }
        const float T=F.Clock-R.Takeoff;
        if(R.Held&&T>.09f&&!R.Second){R.Held=false;Key(EKeys::Gamepad_FaceButton_Bottom,false);}
        if(Extra&&R.Press&&T>.402f&&!R.Second){R.Second=R.Held=true;Key(EKeys::Gamepad_FaceButton_Bottom,true);}
        if(R.Held&&R.Second&&T>.50f){R.Held=false;Key(EKeys::Gamepad_FaceButton_Bottom,false);}
        if(Move->IsFalling()&&R.Press)
        {
            R.Flew=true;R.Peak=FMath::Max(R.Peak,Here.Z-610.);
            if(Extra&&T>.60f&&!R.Shot)View(TEXT("ZephyrLift"),true);
        }
        Stick(X<915.?1.f:0.f);
        if(Here.Z<554||F.Slip.IsTethered()){Finish(TEXT("missed lip"));return;}
        if(!R.Flew||!Move->IsMovingOnGround())return;
        Stick(0.f);Key(EKeys::Gamepad_LeftThumbstick,false);
        if(Here.Z<597||X<726.||R.Peak<90.||(Extra&&(F.AirStep.Launches!=1||R.Peak<163.)))
        {Finish(TEXT("controlled landing"));return;}
        UE_LOG(LogTemp,Display,TEXT("Zephyr landing id=%d extra=%d peak=%.1f progress=%.1f"),Site.Id,int(Extra),R.Peak,X);
        ++R.Landed;
        Go(4);return;
    }
    if(Age<.31f)return;
    if(!Extra){++R.Index;Go(0);return;}
    P->JourneyId=0;P->Wave=PolarGallery::Sector(F.Seed,138);P->CacheWave=0;
    F.Sector();
    Finish(FluxZephyr(World)||R.PreviousScene.IsValid()||R.PreviousRing.IsValid()||R.Landed!=13||R.Views!=13?
        TEXT("teardown or flight count"):nullptr);
}
#endif
