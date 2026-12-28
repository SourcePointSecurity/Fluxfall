#include "Longreach.h"
#include "Fathom.h"
#include "Components/PointLightComponent.h"
#include "Field.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWindwayTest,"Flux.Arena.Windway",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWindwayTest::RunTest(const FString& Parameters)
{
    using namespace Longreach;
    using V=Slipstream::V;
    if(!FTrace::Facing({1,0,0},{1,0,0})||FTrace::Facing({1,0,0},{0,1,0})||
        FTrace::Facing({1,0,0},{.82,0,.57})||FTrace::Match(9.,.5)||
        FTrace::Match(0,.11)||!FTrace::Match(.04,.52)||FTrace::Match(0,Release))
        return TestTrue(TEXT("Facing and transfer limits"),false);
    for(const V D:{V{1,0,0},V{-1,0,0},V{0,-1,0},V{0,1,0}})
    for(int Rate:{20,30,60,144})
    for(double Shift:{-195.,0.,195.})
    for(double Input:{-1.,0.,1.})
    {
        FTrace Path;
        const V Base={7990,2270,0};
        const V Start=Base+V{-D.Y*Shift,D.X*Shift,98.};
        Path.Make(Base,D,Start);
        double Rail=0.,Last=-1.,Window=0.;
        for(int I=0;I<=Rate*Path.Duration;++I)
        {
            Rail=Path.Input(Rail,Input,1./Rate);
            const double Phase=I/(Rate*Path.Duration);
            const V At=Path.At(Phase,Rail);
            const double Side=(At-Base).Dot(Path.Across);
            if(At.Z<97.99||At.Z>318.||FMath::Abs(Side)>224.1||
               FMath::Abs(Path.Progress(At)-Phase)>.0001||Phase<=Last)
                return TestTrue(TEXT("Runway envelope"),false);
            if(FTrace::Match(0.,Phase)&&Slipstream::Range((At-Base-D*Hook).Flat()))Window+=1./Rate;
            Last=Phase;
        }
        if(Window<.45)return TestTrue(TEXT("Insufficient handoff time"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace WindwayCheck
{
enum class EPhase {Load,Walk,Pad,Air,Landing,Side,Street,Works,Exit};
struct FTour
{
    TWeakObjectPtr<AField> Pawn;
    TWeakObjectPtr<UProceduralMeshComponent> Prior;
    TWeakObjectPtr<UBoxComponent> Obstacle;
    EPhase Phase=EPhase::Load;
    int32 Id=0,Step=0,Views=0,Lane=0,Trips=0,Links=0,Brakes=0;
    float Since=0,Peak=0;
    double Spin=0,Turn=0;
    bool Done=false,Held=false;
};
static bool Audit(AField& F,Longreach::FStation& Gear,int Id)
{
    const auto& Plan=Gear.Plan;
    if(Plan.Id!=Id||Plan.Lanes.Num()!=2||Plan.Near.Num()!=1||Plan.Far.Num()!=1||
       Plan.Doors.Num()!=4||Plan.Facades.Num()!=4||Plan.Consoles.Num()!=2||Plan.Story.Num()!=1||
       !Gear.Online||!F.Slip.Wind.Present||F.Slip.Layout.Count<3||
       Gear.Shapes!=11||Gear.Triangles<21000||Gear.Triangles>35000||Gear.Sections>80||
       Gear.Signal[0]==Gear.Signal[1])return false;
    for(int I=0;I<3;++I)
        if(!Gear.Base[I].IsValid()||!Gear.Rotor[I].IsValid()||
           !Gear.Base[I]->GetNumSections()||!Gear.Rotor[I]->GetNumSections())return false;
    auto* World=F.GetWorld();
    const auto* Weather=FluxWeatherProbe(F.GetWorld());
    if(!Weather)return false;
    constexpr int32 ExpectedClimate[]={FluxAir::Downpour,FluxAir::Copper,FluxAir::Rime};
    if((Weather->Actual==1||Weather->Actual==2)&&Weather->Pattern.Climate!=ExpectedClimate[Plan.Family()])return false;
    int32 Lamps=0;
    TInlineComponentArray<UPointLightComponent*> Sources(Gear.Base[0]->GetOwner());
    for(auto* Light:Sources)if(Light->ComponentHasTag(TEXT("WorksLamp")))
    {
        if(!Light->IsRegistered()||Light->Intensity<10000||Light->CastShadows||!Light->IsVisible())return false;
        ++Lamps;
    }
    if(Lamps!=(FParse::Param(FCommandLine::Get(),TEXT("NoWorksLight"))?0:3))return false;
    auto* Cap=F.GetCapsuleComponent();
    const auto Body=FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius()+2.f,Cap->GetScaledCapsuleHalfHeight());
    const FCollisionQueryParams Q(NAME_None,false,&F);
    auto Clear=[&](FVector A,FVector B)
    {return !World->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Body,Q);};
    auto Solid=[&](FVector A,FVector B)
    {return World->LineTraceTestByChannel(A,B,ECC_Visibility,Q);};
    for(int I=0;I<2;++I)
    {
        if(!Gear.Gust[I].IsValid()||!Gear.Signal[I].IsValid()||Gear.Gust[I]->GetInstanceCount()!=48)return false;
        const auto& L=Plan.Lanes[I];
        const auto Halo=L.At(Longreach::Hook,0,Slipstream::Height);
        bool Match=false;
        for(int K=0;K<F.Slip.Layout.Count;++K)
        {
            const auto At=F.Slip.Layout.Points[K].Ring;
            if(FVector::Dist(Halo,FVector(At.X,At.Y,At.Z))<1.&&F.Slip.Beacon[K].Ring.IsValid())Match=true;
        }
        if(!Match||!Solid(L.At(-162,I?-448.:448.,85),L.At(0,I?-448.:448.,85)))return false;
        for(double Y:{-224.,0.,224.})
        {
            if(!Clear(L.At(0,Y,106),L.At(3374,Y,106))||
               !Clear(L.At(0,Y,328),L.At(3050,Y,328)))return false;
        }
    }
    const auto& Gate=Plan.Doors[0];
    const FVector Forward=-FRotator(0,Gate.Yaw,0).Vector();
    const Longreach::FLane Bay{Gate.At+Forward*2764.,Forward,0};
    for(double Offset:{-164.,0.,164.})
    {
        if(!Clear(Bay.At(-2930,Offset,105),Bay.At(2930,Offset,105)))return false;
        for(double X:{-1700.,1700.})
            if(!Clear(Bay.At(X+Offset,-1880,105),Bay.At(X+Offset,1880,105)))return false;
    }
    for(double Sign:{-1.,1.})
        if(!Solid(Bay.At(Sign*2620.,0,347),Bay.At(Sign*2850.,0,347))||
           !Solid(Bay.At(Sign*499.,1450,65),Bay.At(Sign*499.,1900,65))||
            Solid(Bay.At(Sign*499.,1450,150),Bay.At(Sign*499.,1900,150))||
           !Solid(Bay.At(Sign*499.,1450,796),Bay.At(Sign*499.,1900,796)))return false;
    return true;
}
}
#endif

void FluxWindwayTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using E=WindwayCheck::EPhase;
    static WindwayCheck::FTour R;
    if(R.Pawn.Get()!=&F||Previous<=0){R=WindwayCheck::FTour{};R.Pawn=&F;}
    if(R.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Move=F.GetCharacterMovement();
    auto* World=F.GetWorld();
    auto& W=F.Slip.Wind;
    auto Finish=[&](const TCHAR* Why)
    {
        R.Done=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("FluxWindway complete FAIL district=%d phase=%d step=%d time=%.3f pos=%s launches=%d transfers=%d cuts=%d blocked=%d target=%d reason=%s"),
                52+R.Id,int(R.Phase),R.Step,F.Clock,*F.GetActorLocation().ToString(),W.Count,W.Transfers,W.Cuts,W.Rejected,F.Slip.Target,Why?Why:TEXT("prior failure"));
        }
        else UE_LOG(LogTemp,Display,TEXT("FluxWindway complete PASS plans=12 lanes=24 trips=%d links=%d brakes=%d blocked=1 doors=72 views=%d"),R.Trips,R.Links,R.Brakes,R.Views);
        FPlatformMisc::RequestExit(false);
    };
    if(!World||!PC||!Move||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||!F.P||F.Seed!=757||F.P->CampaignSeed!=757||
        !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Finish(TEXT("requires disposable offscreen test profile"));return;}
    if(F.Clock<.14f)return;
    if(F.Clock>145||F.Clock-R.Since>10){Finish(TEXT("timeout"));return;}
    if(FScreenshotRequest::IsScreenshotRequested())return;
    F.Ready=true;F.SavePending=false;
    auto Go=[&](E To){R.Phase=To;R.Since=F.Clock;R.Step=0;};
    auto Capture=[&](const TCHAR* Suffix)
    {
        const FString Name=FString::Printf(TEXT("Reach%d%s"),R.Id+52,Suffix);
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        ++R.Views;
        UE_LOG(LogTemp,Display,TEXT("FluxWindway view %s"),*Name);
    };
    auto Visible=[&](bool Play)
    {
        F.Weapon->SetHiddenInGame(!Play,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=Play;
    };
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Button=[&](bool Press)
    {
        if(R.Held==Press)return;
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_FaceButton_Bottom,
            Press?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        R.Held=Press;
    };
    auto Axis=[&](FKey Key,float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    if(R.Phase==E::Exit)
    {
        F.P->CacheWave=0;F.P->Wave=1;F.Sector();
        if(FluxWind(World)||W.Present||F.Slip.Riding()||R.Views!=28||R.Trips!=15||R.Links!=6||R.Brakes!=3||
           (R.Prior.IsValid()&&R.Prior->IsRegistered()))
        {Finish(TEXT("cleanup or coverage"));return;}
        Finish(nullptr);return;
    }
    if(R.Phase==E::Load)
    {
        constexpr int Waves[]={64,42,88,74,170,164,208,93,119,60,54,3};
        const int N=Waves[R.Id];
        F.P->Wave=F.P->CacheWave=F.P->DistrictWave=F.P->HighlineWave=F.P->DriftWave=F.P->RelayfallWave=F.P->UndertowWave=N;
        F.P->LongreachWave=0;F.P->CacheMask=5;
        F.Sector();
        if(FluxWind(World)||F.P->CacheMask!=5||F.P->LongreachWave||
           F.District!=FluxDistrictName(F.LayoutSeed,false,false,false,false,false,true)||
           (R.Prior.IsValid()&&R.Prior->IsRegistered()))
        {Finish(TEXT("pre-Longreach cache or cleanup"));return;}
        F.P->Wave=PolarGallery::Sector(F.Seed,52+R.Id);
        F.P->CacheWave=0;F.Sector();
        const FString Name=F.District;
        if(!FluxWind(World)||F.P->CacheMask!=0||F.P->WhitecapWave!=F.P->Wave)
        {Finish(TEXT("new campaign roll"));return;}
        F.P->CacheMask=5;F.Sector();
        for(auto& Enemy:F.Bots)
        {
            StormWarden::Silence(Enemy);
            if(Enemy.Actor)Enemy.Actor->Destroy();
        }
        F.Bots.Reset();F.Spawn=999;F.Left=20;F.BossPending=false;F.Anomaly=0;F.ToastTime=0;
        auto* New=FluxWind(World);
        if(!New||F.District!=Name||F.P->CacheMask!=5||!WindwayCheck::Audit(F,*New,R.Id))
        {Finish(TEXT("redeploy, contents, corridor or halo"));return;}
        R.Prior=New->Rotor[2];R.Spin=New->Spin;R.Lane=0;
        Move->StopMovementImmediately();Move->GravityScale=1;Move->SetMovementMode(MOVE_Falling);
        Visible(true);PC->SetControlRotation(FRotator(-6,New->Plan.Lanes[0].Yaw,0));
        Go(E::Walk);return;
    }
    auto* Gear=FluxWind(World);
    if(!Gear||!R.Prior.IsValid()||Gear->Plan.Id!=R.Id){Finish(TEXT("missing arena state"));return;}
    const auto& L=Gear->Plan.Lanes[R.Lane];
    const auto Here=F.GetActorLocation();
    const auto Place=L.Local(Here);
    const auto Ring=L.At(Longreach::Hook,0,Slipstream::Height);
    const float T=F.Clock-R.Since;
    const int Kind=R.Lane?1:R.Id%4;
    if(R.Phase==E::Walk)
    {
        const bool Run=Place.X<-92.;
        Axis(EKeys::Gamepad_LeftY,Run?1.f:0.f);
        if(T<.22f||Run||!Move->IsMovingOnGround()||Move->Velocity.Size2D()>8.)return;
        if(W.Current>=0||W.Count||!W.Aligned||W.Station!=0||Gear->Spin==R.Spin)
        {Finish(TEXT("ground approach did not arm"));return;}
        Go(E::Pad);return;
    }
    if(R.Phase==E::Pad)
    {
        if(T<.18f||(R.Step!=2&&(!Move->IsMovingOnGround()||W.Station!=R.Lane||!W.Aligned)))return;
        if(!R.Step&&R.Id==3)
        {
            Capture(TEXT("Pad"));
            auto* Box=NewObject<UBoxComponent>(World->GetWorldSettings());
            Box->InitBoxExtent(FVector(92,92,205));
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetCollisionResponseToAllChannels(ECR_Ignore);
            Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
            Box->SetWorldLocation(L.At(1270.,0.,288.));
            Box->RegisterComponent();
            R.Obstacle=Box;
            R.Step=1;
            return;
        }
        if(R.Step==1){Button(true);R.Step=2;return;}
        if(R.Step==2)
        {
            Button(false);
            if(!W.Rejected&&!W.Count&&T<.76f)return;
            if(!W.Rejected||W.Count||Gear->Cool[R.Lane]>0){Finish(TEXT("blocked lane consumed launch"));return;}
            if(R.Obstacle.IsValid())R.Obstacle->DestroyComponent();
            R.Step=3;return;
        }
        if(W.Denied>0)return;
        F.Magic.Mana=10;
        Button(true);
        R.Peak=0;R.Turn=0;
        Go(E::Air);return;
    }
    if(R.Phase==E::Air)
    {
        R.Peak=FMath::Max(R.Peak,float(Here.Z));
        R.Turn=FMath::Max(R.Turn,FMath::Abs(Place.Y));
        if(W.Cuts||W.Count>1+R.Lane){Finish(TEXT("stall or repeat activation"));return;}
        if(T<.095f)return;
        if(W.Count!=1+R.Lane||!F.Slip.UsingPad){Finish(TEXT("controller launch rejected"));return;}
        if(Kind!=3&&R.Step==0){Button(false);R.Step=1;}
        if(Kind==0)
        {
            Axis(EKeys::Gamepad_LeftX,F.Slip.Riding()&&W.Phase<.67?.84f:0.f);
            if(R.Id==0&&R.Step==1&&W.Phase>.44){Capture(TEXT("Launch"));++R.Step;}
        }
        if(Kind==1)
        {
            if(R.Step==1)PC->SetControlRotation((Ring-Here-FVector(0,0,68)).Rotation());
            if(R.Step==1&&F.Slip.Available&&W.Phase>.45&&W.Phase<.71)
            {Button(true);R.Step=2;return;}
            if(R.Step==2){Button(false);R.Step=3;}
            if(R.Step==3&&W.Transfers==1&&F.Slip.Phase>.19)
            {
                if(!R.Lane&&R.Id==1)Capture(TEXT("Link"));
                ++R.Step;
            }
        }
        if(Kind==2)
        {
            if(R.Step==1&&W.Phase>.48){Button(true);++R.Step;return;}
            if(R.Step==2)
            {
                Button(false);
                if(R.Id==2)Capture(TEXT("Brake"));
                ++R.Step;
            }
        }
        if(F.Slip.Riding())return;
        Button(false);
        if(R.Peak<260.f||Gear->Cool[R.Lane]<=0||Gear->Flying>=0||
           (Kind==1&&(W.Transfers!=1||W.Gain<7.9f||F.Slip.Casts!=1))||
           (Kind==2&&W.Brakes!=1)||((Kind==0||Kind==3)&&W.Released!=1)||
           (Kind==0&&R.Turn<74.)||(Kind==3&&F.Slip.Casts))
        {Finish(TEXT("unexpected ride outcome"));return;}
        if(Kind==1&&R.Step<4)return;
        Go(E::Landing);return;
    }
    if(R.Phase==E::Landing)
    {
        if(T<.12f||!Move->IsMovingOnGround()||F.Slip.Traveling())return;
        if(W.Count!=1+R.Lane||F.Slip.Cuts||W.Cuts||!F.Nav.Walkable(Here)||Here.Z>128.||
           (Kind==2&&(Place.X<900.||Place.X>2470.))||
           (Kind==1&&Place.X<3000.)||((Kind==0||Kind==3)&&FMath::Abs(Place.X-Longreach::Run)>347.))
        {Finish(TEXT("unsafe landing or extra input"));return;}
        ++R.Trips;
        if(Kind==1)++R.Links;
        if(Kind==2)++R.Brakes;
        UE_LOG(LogTemp,Display,TEXT("FluxWindway id=%d lane=%d kind=%d peak=%.1f landing=%.1f lateral=%.1f sections=%d tris=%d"),
            52+R.Id,R.Lane,Kind,R.Peak,Place.X,R.Turn,Gear->Sections,Gear->Triangles);
        if(!R.Lane&&R.Id%4==0){Go(E::Side);return;}
        Visible(false);Go(E::Street);return;
    }
    // Only isolated fixtures and gallery views are placed directly. All
    // main approaches, launches, redirects and recoveries use player input.
    auto Set=[&](FVector At,FRotator Face)
    {
        Move->StopMovementImmediately();
        F.SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(Face);
        Move->SetMovementMode(MOVE_Falling);
    };
    if(R.Phase==E::Side)
    {
        R.Lane=1;
        const auto& Other=Gear->Plan.Lanes[1];
        Set(Other.At(0,0,104),FRotator(-6,Other.Yaw,0));
        Go(E::Pad);return;
    }
    const bool Inside=R.Phase==E::Works;
    if(!R.Step)
    {
        const auto& Gate=Gear->Plan.Doors[0];
        const FVector Forward=-FRotator(0,Gate.Yaw,0).Vector();
        const Longreach::FLane Bay{Gate.At+Forward*2764.,Forward,0};
        const FVector Center=Inside?Gear->Plan.Far[0].At:Gear->Plan.Near[0].At;
        const FVector Look=Center+FVector(0,0,379.);
        FVector Camera=Bay.At((R.Id%2==1?-1.:1.)*1374.,-105.,104.);
        if(!Inside)
        {
            const double Yaw=(-Center).Rotation().Yaw;
            bool Found=false;
            for(double Turn:{12.,-21.,37.,-49.,58.,90.,-90.,148.,180.})
            {
                const auto Origin=Center+FRotator(0,Yaw+Turn,0).Vector()*1248.;
                const FVector Point(Origin.X,Origin.Y,104.);
                const FCollisionQueryParams Query(NAME_None,false,&F);
                const auto Shell=FCollisionShape::MakeCapsule(47.f,99.f);
                if(!F.Nav.Walkable(Point)||F.Nav.OnFloor(Point).Z>1.||
                   World->OverlapBlockingTestByChannel(Point,FQuat::Identity,ECC_Pawn,Shell,Query))continue;
                if(World->LineTraceTestByChannel(Point+FVector(0,0,59),FMath::Lerp(Point,Look,.72),ECC_Visibility,Query))continue;
                Camera=Point;Found=true;break;
            }
            if(!Found){Finish(TEXT("no clear exterior viewpoint"));return;}
        }
        Set(Camera,(Look-Camera-FVector(0,0,60)).Rotation());
        ++R.Step;return;
    }
    if(T<.46f)return;
    if(!Move->IsMovingOnGround()||Gear->Focus!=int32(Inside)||!Gear->Base[2]->IsVisible()||
       Gear->Base[Gear->Focus]->IsVisible()||!Gear->Rotor[2]->IsVisible())
    {Finish(TEXT("gallery grounding or detail swap"));return;}
    Capture(Inside?TEXT("Works"):TEXT("Street"));
    if(!Inside){Go(E::Works);return;}
    Go(++R.Id<12?E::Load:E::Exit);
#endif
}

