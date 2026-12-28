#include "Breadcrumbs.h"
#include "Field.h"
#include "Campaign.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreadcrumbTest,"Flux.Navigation.Breadcrumbs",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FBreadcrumbPath::CheckGrid()
{
    FFluxNav N;
    N.Blocked.Init(1,FFluxNav::W*FFluxNav::W);
    for(int X=-10;X<=10;++X)for(int Y=-10;Y<=10;++Y)
        if(X||Y>5)N.Blocked[N.Cell(FVector(64.*X,64.*Y,0))]=0;
    const FVector From(-256,0,0),End(256,0,0);
    N.Update(From);
    const auto Saved=N.Next;
    FBreadcrumbPath Route;
    if(!Route.Build(N,From,End,false)||Route.Legs.Num()<3||Route.Length<850.||Straight(N,From,End))return false;
    const auto Turn=Route.Legs[1];
    for(int J=1;J<Route.Legs.Num();++J)
        if(!Straight(N,Route.Legs[J-1],Route.Legs[J]))return false;
    if(!Route.Build(N,From+FVector(0,14,0),End,true)||!Route.Retained||!Route.Legs[1].Equals(Turn))return false;
    if(Route.Build(N,From,FVector::ZeroVector,false)||!Route.Legs.IsEmpty()||N.Next!=Saved)return false;
    // A diagonal whose end cells just touch at an obstacle corner cannot be routed.
    if(PreferB(5000,4900,1)||!PreferB(5000,5100,2)||!PreferB(5000,4400,1))return false;
    return !Straight(N,FVector(-64,320,0),FVector(0,384,0));
}
bool FFluxBreadcrumbTest::RunTest(const FString&)
{
    return TestTrue(TEXT("detour, supercover, hysteresis, immutable flow and stale-route rejection"),FBreadcrumbPath::CheckGrid());
}
#endif

void FluxBreadcrumbTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using G=FBreadcrumbs::EGoal;
    using M=FBreadcrumbs::EFocus;
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        int Stage=0,Checks=0,Views=0,Gate=0;
        bool Done=false,Shot=false;
        FKey Held;
        float At=0,Up=0;
        FVector PreviousLocation=FVector::ZeroVector,Room=FVector::ZeroVector;
        double Walk=0,Planned=0;
    };
    static FRun S;
    if(S.Owner.Get()!=&F||Previous<=0){S=FRun{};S.Owner=&F;}
    if(S.Done||F.Clock<.22f)return;
    if(!F.Test||!F.TrialMode||!F.P||F.Practice||!F.GetController()||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        UE_LOG(LogTemp,Error,TEXT("Breadcrumbs refused outside disposable offscreen trial"));
        S.Done=true;FPlatformMisc::RequestExit(false);return;
    }
    auto& Guide=F.Guideway;
    auto* PC=CastChecked<APlayerController>(F.GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Key=[&](FKey K,EInputEvent Event){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Event,FPlatformTime::Cycles64()));};
    if(S.Held.IsValid()&&F.Clock>=S.Up){Key(S.Held,IE_Released);S.Held=FKey();}
    auto Go=[&](int Next){S.Stage=Next;S.At=F.Clock;S.Shot=false;};
    auto Tap=[&](FKey K,int Next){Key(K,IE_Pressed);S.Held=K;S.Up=F.Clock+.07f;Go(Next);};
    auto Check=[&](bool OK,const TCHAR* What)
    {
        ++S.Checks;
        if(OK)return;
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Breadcrumbs FAILED %s stage=%d wave=%d at %.3f"),What,S.Stage,F.P->Wave,F.Clock);
    };
    auto Finish=[&]()
    {
        if(S.Held.IsValid())Key(S.Held,IE_Released);
        UE_LOG(LogTemp,Display,TEXT("Breadcrumbs complete %s mode=%s checks=%d shots=%d walked=%.0f planned=%.0f"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Guide.Classic?TEXT("classic"):TEXT("guided"),S.Checks,S.Views,S.Walk,S.Planned);
        S.Done=true;FPlatformMisc::RequestExit(false);
    };
    auto Shot=[&](const TCHAR* Name)
    {
        if(S.Shot)return;
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        S.Shot=true;++S.Views;
    };
    if(F.Clock>82||F.Dead||F.Clear){Check(false,TEXT("timeout, unexpected death or completion"));Finish();return;}
    if(S.Stage==0)
    {
        F.Ready=true;F.P->Wave=1;F.P->CampaignSeed=F.Seed=757;
        F.P->CacheWave=F.P->BeaconWave=F.P->RouteRewardWave=0;F.Sector();
        F.Nav.Update(F.GetActorLocation());F.Spawn=999;
        Go(20);return;
    }
    if(S.Stage==20){if((F.Clock-S.At)>.28f)Tap(EKeys::Gamepad_DPad_Right,21);return;}
    if(S.Stage==21)
    {
        if((F.Clock-S.At)>.26f)
        {
            Check(F.Chart&&F.LineOps.Present,TEXT("intro relay chart"));
            if(!Guide.Classic)Check(Guide.Path.Legs.Num()==2&&Guide.Path.Length<2400,TEXT("direct short route"));
            Shot(Guide.Classic?TEXT("RouteOldShort"):TEXT("RouteShort"));
            if((F.Clock-S.At)>.56f)Tap(EKeys::Gamepad_DPad_Right,22);
        }
        return;
    }
    if(S.Stage==22&&(F.Clock-S.At)<.26f)return;
    if(S.Stage==22)
    {
        Check(!F.Chart,TEXT("close intro map"));
        F.Ready=true;F.P->Wave=7;F.P->CampaignSeed=F.Seed=757;F.P->CacheWave=0;
        F.P->BeaconWave=F.P->RouteRewardWave=0;F.Sector();
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.Spawn=999;F.Left=1;F.BossPending=false;
        Check(!F.HasBoss&&F.LineOps.Present,TEXT("ordinary relay"));
        S.Gate=F.P->BeaconCount;
        double Best=-1;
        FBreadcrumbPath Route;
        const FVector End=F.LineOps.Site;
        for(const auto& R:FluxMap(F.GetWorld()))if(R.Kind==2)
        {
            const FVector P=F.Nav.OnFloor(R.Center);
            if(!F.Nav.Walkable(P)||FMath::Abs(P.Z)>5)continue;
            F.Nav.Update(P);
            if(!Route.Build(F.Nav,P,End,false)||Route.Legs.Num()<3||Route.Length>16800.)continue;
            const auto Delta=Route.Legs[1]-P;
            const auto Angle=FMath::Abs(FRotator::NormalizeAxis(Delta.Rotation().Yaw-(End-P).Rotation().Yaw));
            if(Delta.Size2D()>260.&&Angle>Best){Best=Angle;S.Room=P;S.Planned=Route.Length;}
        }
        Check(Best>=0,TEXT("obstructed room to real relay"));
        if(F.TrialFail){Finish();return;}
        F.GetCharacterMovement()->StopMovementImmediately();
        F.SetActorLocation(S.Room+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        F.Nav.Update(S.Room);S.PreviousLocation=F.GetActorLocation();
        PC->SetControlRotation(FRotator(0,(End-S.Room).Rotation().Yaw,0));
        UE_LOG(LogTemp,Display,TEXT("Breadcrumbs district=%s first turn=%.1f"),*F.District,Best);
        Go(1);
    }
    const float T=F.Clock-S.At;
    F.ToastTime=F.BossReportTime=0;F.SavePending=false;
    const auto Here=F.GetActorLocation();
    S.Walk+=FVector::Dist2D(Here,S.PreviousLocation);S.PreviousLocation=Here;
    FVector Motion=FVector::ZeroVector;
    if(S.Stage==1)
    {
        if(T>1.15f)Shot(Guide.Classic?TEXT("RouteOldDoor"):TEXT("RouteDoor"));
        if(T>1.46f)
        {
            if(Guide.Classic)Check(Guide.Path.Legs.IsEmpty(),TEXT("no path in legacy"));
            else
            {
                Check(Guide.Goal==G::Relay&&Guide.Visible(F),TEXT("obstructed guide"));
                const float SavedAim=F.Aim;F.Aim=1;
                Check(!Guide.Visible(F),TEXT("no badge over sights"));F.Aim=SavedAim;
            }
            Tap(EKeys::Gamepad_DPad_Right,2);
        }
    }
    else if(S.Stage==2&&T>.24f)
    {
        Check(F.Chart,TEXT("controller opens chart"));
        Shot(Guide.Classic?TEXT("RouteOldMap"):TEXT("RouteMap"));
        if(T>.51f)Tap(EKeys::Gamepad_LeftThumbstick,3);
    }
    else if(S.Stage==3&&T>.23f)
    {
        if(Guide.Classic){Check(Guide.Path.Legs.IsEmpty(),TEXT("legacy toggle isolated"));Finish();return;}
        if(Guide.Mode==M::Strongbox)
        {
            Check(Guide.Goal==G::Chest,TEXT("chest focus"));Shot(TEXT("RouteStrongbox"));
            if(T>.52f)Tap(EKeys::T,4);
        }
        else Go(4);
    }
    else if(S.Stage==4&&T>.23f)
    {
        Check(Guide.Mode==M::Off&&Guide.Path.Legs.IsEmpty(),TEXT("routes disabled"));
        Tap(EKeys::Gamepad_LeftThumbstick,5);
    }
    else if(S.Stage==5&&T>.24f)
    {
        Check(Guide.Mode==M::Auto&&Guide.Goal==G::Relay,TEXT("auto restored"));
        Tap(EKeys::M,6);
    }
    else if(S.Stage==6&&T>.21f)
    {
        Check(!F.Chart&&!F.Menu,TEXT("close with keyboard"));
        Go(7);
    }
    else if(S.Stage==7)
    {
        // The only traversal input is the controller's left stick. The path
        // under test supplies every corner. No synthetic location corrections.
        if(F.P->BeaconWave==F.P->Wave)
        {
            Check(S.Walk>S.Planned*.69&&F.P->BeaconCount==S.Gate+1&&F.Courier.Visible(),TEXT("real arrival and one reward"));
            Go(8);
        }
        else if(FVector::Dist2D(Here,F.LineOps.Site)>115.)
        {
            if(Guide.Path.Legs.Num()>=2)
            {
                const auto Corner=Guide.Path.Legs[1];
                if(FBreadcrumbPath::Straight(F.Nav,Here,Corner))
                {
                    const auto V=Corner-Here;
                    Motion=V.GetSafeNormal2D()*FMath::Clamp(V.Size2D()/380.,.32,.83);
                    PC->SetControlRotation(FRotator(-4,V.Rotation().Yaw,0));
                }
            }
            if(S.Walk>S.Planned*.47)Shot(TEXT("RouteApproach"));
        }
    }
    else if(S.Stage==8&&T>.48f)
    {
        Check(Guide.Goal==G::Start&&!F.LineOps.Present,TEXT("relay to offer"));
        Tap(EKeys::Gamepad_DPad_Right,9);
    }
    else if(S.Stage==9&&T>.25f)
    {
        Check(F.Chart,TEXT("map after reward"));Shot(TEXT("RouteOffer"));
        if(T>.6f)
        {
            if(!F.Courier.Inside(F,F.Courier.Path.Start)){Tap(EKeys::M,15);}
            else Tap(EKeys::Gamepad_FaceButton_Bottom,10);
        }
    }
    else if(S.Stage==10&&T>.36f)
    {
        Check(F.Courier.Running()&&(Guide.Goal==G::GateA||Guide.Goal==G::GateB),TEXT("active fork"));
        Tap(EKeys::Gamepad_DPad_Right,11);
    }
    else if(S.Stage==11&&T>.26f)
    {
        Check(F.Chart&&Guide.Path.Legs.Num()>1,TEXT("timed map"));Shot(TEXT("RouteFork"));
        if(T>.56f)
        {
            if(F.Courier.Path.Alternate>=0)Tap(EKeys::Gamepad_LeftThumbstick,13);
            else Go(12);
        }
    }
    else if(S.Stage==13&&T>.22f)
    {
        Check(Guide.Other.Legs.Num()>=2&&Guide.Mode==M::First&&Guide.Goal==G::GateA,TEXT("controller fixes gate A"));
        Shot(TEXT("RouteGateA"));
        if(T>.53f)Tap(EKeys::T,14);
    }
    else if(S.Stage==14&&T>.22f)
    {
        Check(Guide.Other.Legs.Num()>=2&&Guide.Mode==M::Second&&Guide.Goal==G::GateB,TEXT("keyboard fixes gate B"));
        Shot(TEXT("RouteGateB"));
        if(T>.53f)Go(12);
    }
    else if(S.Stage==15&&T>.24f)
    {
        const auto End=F.Courier.Stops[F.Courier.Path.Start];
        if(FVector::Dist2D(Here,End)<120.)Tap(EKeys::Gamepad_DPad_Right,9);
        else if(Guide.Path.Legs.Num()>=2)
        {
            const auto V=Guide.Path.Legs[1]-Here;
            Motion=V.GetSafeNormal2D()*FMath::Clamp(V.Size2D()/380.,.32,.83);
            PC->SetControlRotation(FRotator(-4,V.Rotation().Yaw,0));
        }
    }
    else if(S.Stage==12&&T>.31f)
    {
        Check(S.Views>=4,TEXT("minimum gallery"));
        Tap(EKeys::Gamepad_FaceButton_Left,16);
    }
    else if(S.Stage==16&&T>.47f)
    {
        Check(!F.Chart&&!F.Courier.Running(),TEXT("abort from chart restores normal goals"));
        F.Left=1;F.AddBot(2);F.BossPending=false;F.Left=0;
        if(F.Bots.Num()!=1){Check(false,TEXT("last contact"));Finish();return;}
        auto& B=F.Bots[0];
        B.Attack=B.Stun=8;B.Cloaked=false;
        const auto Eye=F.Eye->GetComponentLocation();
        const FCollisionQueryParams Q(NAME_None,false,&F);
        double Best=0;
        FBreadcrumbPath Test;
        F.Nav.Update(Here);
        for(auto& R:FluxMap(F.GetWorld()))if(R.Kind==2)
        {
            const FVector P=F.Nav.OnFloor(R.Center);
            if(!Test.Build(F.Nav,Here,P,false)||Test.Legs.Num()<3||Test.Length<=Best||
               !F.GetWorld()->LineTraceTestByChannel(Eye,P+FVector(0,0,108*B.Scale),ECC_Visibility,Q)||
               !F.GetWorld()->LineTraceTestByChannel(Eye,P+FVector(0,0,164*B.Scale),ECC_Visibility,Q))continue;
            B.Pos=B.Prev=P;Best=Test.Length;
        }
        Check(Best>0,TEXT("hidden chamber"));
        F.Anim(B,1.f/60,0);Go(17);
    }
    else if(S.Stage==17)
    {
        if(T<1.3f)Check(Guide.Goal!=G::Enemy,TEXT("last contact delay"));
        if(T>2.2f)
        {
            Check(Guide.Goal==G::Enemy&&Guide.Path.Legs.Num()>2,TEXT("last contact guidance"));
            Shot(TEXT("RouteLast"));
            if(T>2.64f)
            {
                F.Bots[0].Cloaked=true;Guide.Tick(F,.01f,true);
                Check(Guide.Goal!=G::Enemy,TEXT("cloaked contact suppressed"));
                Finish();return;
            }
        }
    }
    auto Local=FRotator(0,PC->GetControlRotation().Yaw,0).UnrotateVector(Motion);
    auto Raw=[&](double V){return FMath::Abs(V)<.002?0.f:FMath::Sign(float(V))*(F.Tune[3]+float(FMath::Abs(V))*(1.f-F.Tune[3]));};
    auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,F.Clock-Previous,1,FPlatformTime::Cycles64()));};
    Axis(EKeys::Gamepad_LeftY,Raw(Local.X));Axis(EKeys::Gamepad_LeftX,Raw(Local.Y));
    if(F.TrialFail)Finish();
#endif
}
