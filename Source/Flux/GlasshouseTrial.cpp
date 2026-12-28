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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxGardens,"Flux.Arena.Glasshouse",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxGardens::RunTest(const FString&)
{
    using namespace Glasshouse;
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
                    if(Id!=Waterway::Card(Base+uint32(Old)*7919u,Old))
                        return TestTrue(TEXT("Cistern subsequence"),false);
                }
                else
                {
                    const int Theme=(Id-First)/3;
                    if(Theme==Previous||Last>=First||Slot<4)
                        return TestTrue(TEXT("Rotate cultures and leave arrival space"),false);
                    Previous=Theme;
                }
                Last=Id;
                Seen[Id]=true;
            }
        }
    }
    for(int Hz:{20,30,60,120,144,240})
    {
        FClock Bed;
        int Shoots=0,Alarms=0,Costs=0,Ready=0;
        if(!Bed.Try(2)||Bed.Try(1)||Bed.Try(2))return false;
        for(int Frame=0;Frame<16*Hz;++Frame)
        {
            const int Flags=Bed.Advance(1./Hz);
            Shoots+=int((Flags&FClock::Launch)!=0);
            Alarms+=int((Flags&FClock::Hiss)!=0);
            Costs+=int((Flags&FClock::Drain)!=0);
            Ready+=int((Flags&(FClock::Return<<2))!=0);
            if(Flags&FClock::Finish)Bed.Current=-1;
        }
        if(!Bed.Ready(2)||Shoots!=1||Alarms!=1||Costs!=1||Ready!=1)
            return TestTrue(TEXT("No repeat or skipped actions"),false);
    }
    return TestTrue(TEXT("Opposite gallery exempt"),!FClock::Above(0.,512.,BackwashRadius));
}
#endif

#if !UE_BUILD_SHIPPING
extern bool FluxVerifyGallery(AField& F,const FCistern& C,int& Pads,int& Ramps);
namespace Conservatory
{
struct FTour
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Opening;
    int Step=0,Plan=0,Views=0,Pads=0,Ramps=0;
    bool Done=false,Mid=false,Pressed=false,Shot=false;
    float Start=0,Initial=0;
};
}
#endif

void FluxGlasshouseTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    static Conservatory::FTour R;
    if(Previous<=0||R.Owner.Get()!=&F){R=Conservatory::FTour{};R.Owner=&F;}
    if(R.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* World=F.GetWorld();
    auto* P=F.P.Get();
    auto* Move=F.GetCharacterMovement();
    auto* Plant=FluxWaterway(World);
    const auto Here=F.GetActorLocation();
    auto Go=[&](int Step){R.Start=F.Clock;R.Step=Step;R.Shot=R.Pressed=false;};
    auto Finish=[&](const TCHAR* Why)
    {
        R.Done=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Glasshouse complete FAIL %s map=%d step=%d time=%.2f position=%s"),
                Why?Why:TEXT("prior failure"),R.Plan,R.Step,F.Clock,*Here.ToString());
        }
        else UE_LOG(LogTemp,Display,TEXT("Glasshouse complete PASS maps=12 ramps=%d pads=%d shots=%d tax=1 escape=1"),
            R.Ramps,R.Pads,R.Views);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Automation||!PC||!P||!Move||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Finish(TEXT("requires isolated offscreen trial"));return;}
    if(F.Clock<.25f||FScreenshotRequest::IsScreenshotRequested())return;
    const float Age=F.Clock-R.Start;
    if(F.Clock>120.f||Age>24.f||F.Dead){Finish(TEXT("timeout"));return;}
    F.Ready=true;F.SavePending=false;F.Evade=1.5f;
    auto View=[&](const FString& Name)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("Glasshouse view %s"),*Name);
        ++R.Views;R.Shot=true;
    };
    auto Clear=[&](bool Play)
    {
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();F.Left=20;F.Spawn=999;F.BossPending=false;F.Anomaly=0;
        F.ToastTime=0;F.LineOps.Present=false;F.Menu=F.Chart=false;
        F.Weapon->SetHiddenInGame(!Play,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=Play;
    };
    if(!R.Step)
    {
        if(R.Plan==12)
        {
            P->Wave=PolarGallery::Sector(F.Seed,138);
            P->CacheWave=0;Move->SetMovementMode(MOVE_Walking);
            F.Sector();Clear(true);Go(3);return;
        }
        P->Wave=PolarGallery::Sector(F.Seed,138+R.Plan);
        // Replay this same wave as a player with an open 138-plan cache.
        PolarGallery::Restore44(*P);
        P->LongreachWave=P->UndertowWave=P->WhitecapWave=P->RailheadWave=P->SkyvaultWave=P->CisternWave=P->Wave;
        P->CacheMask=5;F.Sector();
        const FString Old=FluxDistrictName(F.LayoutSeed,false,false,false,false,false,false,false,P->Wave,false,false,true);
        if(P->CanopyWave||P->CacheMask!=5||F.District!=Old||R.Opening.IsValid())
        {Finish(TEXT("legacy cache migration"));return;}
        P->CacheWave=0;F.Sector();
        Plant=FluxWaterway(World);
        if(!Plant||!Plant->Plan.Garden()||Plant->Plan.Id!=10+R.Plan||P->CanopyWave!=P->Wave||P->CacheMask)
        {Finish(TEXT("new selector"));return;}
        const FString Current=F.District;
        P->CacheMask=5;F.Sector();Plant=FluxWaterway(World);
        if(!Plant||Plant->Plan.Id!=10+R.Plan||P->CacheMask!=5||F.District!=Current||F.Sluice.District>=0)
        {Finish(TEXT("new cache"));return;}
        if(Plant->Sections<20||Plant->Sections>240){Finish(TEXT("draw sections"));return;}
        for(auto& T:Plant->Tower)if(!T.IsValid()||!T->IsRegistered()||!T->GetNumSections())
        {Finish(TEXT("tower assembly"));return;}
        for(auto& Part:Plant->Bed.Wheel)if(!Part.IsValid()){Finish(TEXT("bed assembly"));return;}
        for(auto& Lamp:Plant->Bed.Lamps)if(!Lamp.IsValid()){Finish(TEXT("pressure lamps"));return;}
        for(auto& Seed:Plant->Bed.Seedling)if(!Seed.IsValid()){Finish(TEXT("seeds"));return;}
        R.Opening=Plant->Bed.Halo;
        if(!R.Opening.IsValid()||R.Opening->IsVisible()){Finish(TEXT("initial halo"));return;}
        Move->DisableMovement();Clear(false);
        const auto& C=Plant->Plan;
        const auto& Ramp=C.Ramps[0];
        FVector Ahead=(Ramp.High-Ramp.Low).GetSafeNormal2D(),Side(-Ahead.Y,Ahead.X,0);
        auto ViewFrom=Ramp.Low-Ahead*826.+Side*810.+FVector(0,0,1630);
        auto Focus=Ramp.High+Ahead*770.;
        if(R.Plan%3==1)
        {
            Ahead=(-C.Hero).GetSafeNormal2D();
            Side=FVector(-Ahead.Y,Ahead.X,0);
            ViewFrom=C.Hero+Ahead*1082.+Side*239.+FVector(0,0,225);
            Focus=C.Hero+FVector(0,0,454);
        }
        if(R.Plan%3==2)
        {
            const auto Port=C.Doors[0];
            Ahead=Port.GetRotation().RotateVector(FVector(1,0,0));
            ViewFrom=Port.GetLocation()-Ahead*427.+FVector(0,0,96.);
            Focus=ViewFrom-Ahead*1270.+FVector(0,0,154);
        }
        F.SetActorLocation(ViewFrom,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Focus-ViewFrom-FVector(0,0,68)).Rotation());
        Go(1);return;
    }
    if(!Plant){Finish(TEXT("missing garden"));return;}
    const auto& Plan=Plant->Plan;
    if(R.Step==1)
    {
        if(Age<.4f)return;
        if(!FluxVerifyGallery(F,Plan,R.Pads,R.Ramps)){Finish(TEXT("gallery sweep"));return;}
        View(FString::Printf(TEXT("Glasshouse%d"),138+R.Plan));Go(2);return;
    }
    if(R.Step==2){++R.Plan;Go(0);return;}
    auto& Bed=Plant->Bed;
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey Key,float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,FMath::Clamp(F.Clock-Previous,.001f,.05f),1,FPlatformTime::Cycles64()));
    };
    auto Leap=[&](bool Down)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_FaceButton_Bottom,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Toward=[&](FVector Target)
    {
        const FVector Delta=(Target-F.GetActorLocation()).GetSafeNormal2D();
        PC->SetControlRotation(Delta.Rotation());
        Axis(EKeys::Gamepad_LeftY,1.f);
    };
    const FVector Landing=Plan.Sites[1]+FVector(0,0,512);
    if(R.Step==3||R.Step==6||R.Step==7)
    {
        if(Age<.33f)return;
        const auto Target=R.Step==3?Plan.Sites[0]:R.Step==6?Landing:Plan.Sites[2];
        if(R.Step==6&&Here.Z>274&&Here.Z<441)R.Mid=true;
        if(FVector::Dist2D(Here,Target)>68.)
        {
            if(R.Step==3)
            {
                F.Nav.Update(Target);
                Toward(Here+F.Nav.Direction(F.Nav.OnFloor(Here))*200.);
            }
            else Toward(Target);
            return;
        }
        Axis(EKeys::Gamepad_LeftY,0);
        if(R.Step==6)
        {
            if(Here.Z<570||!R.Mid){Finish(TEXT("missed ramp"));return;}
            Go(7);return;
        }
        Go(R.Step==3?4:8);return;
    }
    if(R.Step==4||R.Step==8)
    {
        const bool Up=R.Step==8;
        if(Age<.36f)return;
        const FVector Start=Plan.Sites[Up?2:0];
        const FVector Dir=Up?(Landing-Start).GetSafeNormal2D():FVector(1,0,0);
        PC->SetControlRotation(Dir.Rotation());
        if(Age>.5f&&!R.Pressed)
        {
            if(Bed.Nearby(F,Plan)!=(Up?2:0)||!Move->IsMovingOnGround()){Finish(TEXT("bed positioning"));return;}
            if(Up)
            {
                // Same XY, separated by a 64 cm thick deck. Probe both
                // physical enemies with the same controller-triggered cast.
                for(int Layer:{0,1})
                {
                    F.AddBot(0);
                    if(F.Bots.Num()!=Layer+1){Finish(TEXT("layer spawn"));return;}
                    auto& B=F.Bots.Last();
                    B.Pos=B.Prev=Plan.Sites[1]+FVector(0,0,512.*Layer);
                    B.Actor->SetActorLocation(B.At(85));B.Stun=12;B.HP=B.Max=10000;
                }
            }
            F.Shield=51;F.Magic.Mana=94;
            R.Pressed=true;
        }
        if(R.Pressed)
        {
            if(!R.Shot&&Age>.78f)View(Up?TEXT("GlasshouseHigh"):TEXT("GlasshouseReady"));
            Axis(EKeys::Gamepad_LeftTriggerAxis,.98f);
            if(Age>1.11f){Leap(true);Go(Up?9:5);return;}
        }
        return;
    }
    if(R.Step==5||R.Step==9)
    {
        const bool Up=R.Step==9;
        if(!R.Pressed)
        {
            Leap(false);Axis(EKeys::Gamepad_LeftTriggerAxis,0);R.Pressed=true;
        }
        if(Age>.28f&&Bed.Fired!=1){Finish(TEXT("controller cast"));return;}
        if(!R.Shot&&Age>(Up?.46f:1.35f))View(Up?TEXT("GlasshouseVolley"):TEXT("GlasshouseVent"));
        if(Up&&Age>.65f)
        {
            if(FVector::Dist2D(Here,Landing)>210.)Toward(Landing);
            else Axis(EKeys::Gamepad_LeftY,0);
        }
        if(Age<3.8f)return;
        if(Bed.Timer.Current!=-1||Bed.Hisses!=1||Bed.Taxes!=(Up?0:1)||!Bed.Halo.IsValid()||Bed.Halo->IsVisible())
        {Finish(TEXT("vent or cleanup"));return;}
        if(!Up)
        {
            if(Bed.Timer.Ready(0)){Finish(TEXT("early rearm"));return;}
            F.Sector();Clear(true);Go(6);return;
        }
        if(F.Bots.Num()!=2||F.Bots[0].HP!=10000.f||F.Bots[1].HP>=10000.f||Bed.Hits!=1)
        {Finish(TEXT("floor isolation or duplicate hit"));return;}
        for(auto& Mesh:Bed.Seedling)if(!Mesh.IsValid()||Mesh->IsVisible()){Finish(TEXT("plume release"));return;}
        R.Opening=Bed.Halo;
        P->Wave=PolarGallery::Sector(F.Seed,0);P->CacheWave=0;F.Sector();
        if(FluxWaterway(World)||R.Opening.IsValid()||F.Nav.Layered()){Finish(TEXT("leaked canopy"));return;}
        Finish(nullptr);
    }
#endif
}
