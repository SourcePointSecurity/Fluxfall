#include "WatchWorks.h"
#include "WatchClock.h"
#include "WatchPath.h"
#include "Field.h"
#include "StormWarden.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWatchCheck,"Flux.Arena.Watch",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWatchCheck::RunTest(const FString&)
{
    for(int D=0;D<3;++D){
        WatchPlan::FSite Site;Site.Dress(D);
        TArray<FVector> Marks;
        using Clock=WatchPlan::FClock;
        if(WatchPlan::WalkCourse(Site,Marks)<3||!Marks.Last().Equals(Site.SpringAt[0]))return TestTrue(TEXT("Ramp path"),false);
        for(int J=0;J<4;++J){
            for(auto P:{Site.Spawn[2*J],Site.Spawn[2*J+1],Site.Flank[J]}){
                if(FVector::DotProduct(P,FRotator(0,J*90.,0).Vector())<4100.)return TestTrue(TEXT("Lane facing"),false);
            }
        }
        for(double Gravity:{588.,980.,1234.}){
            const double Start=Site.SpringAt[0].Size2D();
            const double Radius=Start-Clock::Planar(D,Start,Gravity)*Clock::Horizon(Gravity,Clock::LaunchZ(D));
            if(Radius<920.||Radius>1860.)return TestTrue(TEXT("Spring travel"),false);
        }
        for(int HZ:{20,30,60,120,240}){
            double Prev=0.;
            for(int I=0;I<50*HZ;++I){
                const double Z=Clock::Reach(D,double(I)/HZ);
                if(Z<0.||Z>896.||FMath::Abs(Z-Prev)*HZ>400.)return TestTrue(TEXT("Drive easing"),false);
                Prev=Z;
            }
        }
    }
    return TestTrue(TEXT("Deliberate jump"),WatchPlan::FClock::Intent(130.,513.,.91,.57)&&!WatchPlan::FClock::Intent(0.,512.,1.,0.));
}
#endif

#if !UE_BUILD_SHIPPING
namespace WatchPlan::Tour
{
struct FCamera {const TCHAR* Label;FVector Position,Target;};
static const FCamera Angles[3][6]={
    {
        {TEXT("WatchCenter"),{-1050,0,161},{6130,802,489}},
        {TEXT("WatchArch"),{2980,360,180},{8010,-270,715}},
        {TEXT("WatchStep"),{-733,3800,188},{4210,5280,655}},
        {TEXT("WatchWheel"),{4190,3200,691},{10100,3480,998}},
        {TEXT("WatchLaunch"),{3720,3800,762},{-1100,-720,174}},
        {TEXT("WatchCourt"),{6600,-4010,2220},{-2910,1200,490}}
    },{
        {TEXT("WatchCenter"),{-1050,0,161},{4910,2150,516}},
        {TEXT("WatchArch"),{-40,2000,166},{110,7400,312}},
        {TEXT("WatchStep"),{5520,830,177},{5910,5300,623}},
        {TEXT("WatchWheel"),{3040,2450,1393},{-600,10110,1730}},
        {TEXT("WatchLaunch"),{191,5460,739},{-240,-3100,329}},
        {TEXT("WatchCourt"),{4080,-5380,2530},{-1900,4210,401}}
    },{
        {TEXT("WatchCenter"),{-1050,0,161},{5340,1410,553}},
        {TEXT("WatchArch"),{-3150,500,164},{-8600,110,651}},
        {TEXT("WatchStep"),{150,-4660,158},{5460,-4710,690}},
        {TEXT("WatchWheel"),{4890,-3570,686},{10100,-4410,1430}},
        {TEXT("WatchLaunch"),{-4590,3910,731},{1320,-290,360}},
        {TEXT("WatchCourt"),{-6850,-2250,2370},{2360,1380,280}}
    }
};
struct FSurvey
{
    TWeakObjectPtr<AField> Player;
    TWeakObjectPtr<USceneComponent> Old;
    FVector Start{},Last{};
    TArray<FVector> Route;
    float Since=0,Moved=0;
    int Stage=0,View=0,Point=0,Samples=0,Variant=0,Latch=0;
    bool Second=false,Sent=false,End=false,First=false,Climbed=false,Observed=false;
};
static bool Connectivity(AField& F)
{
    const auto* Site=Read(F.GetWorld());
    if(!Site)return false;
    for(auto Target:{Site->Center,Site->Boss,Site->SpringAt[0],Site->Console}){
        F.Nav.Update(Target);
        for(auto X:Site->Spawn)if(!F.Nav.Connected(X))return false;
        for(auto X:Site->Flank)if(!F.Nav.Connected(X))return false;
        for(auto X:Site->Defense)if(!F.Nav.Connected(X))return false;
    }
    return true;
}
static bool Physical(AField& F,FSurvey& R)
{
    auto* World=F.GetWorld();
    const auto* Rig=Locate(World);
    if(!Rig||!Rig->Loaded||Rig->Count>161||Rig->Sections>1160||
       Rig->Units[Crown].Num()!=4||Rig->Units[Lever].Num()!=8||
       Rig->Units[Signal].Num()!=8||Rig->Units[Marquee].Num()!=4)return false;
    const auto& Plan=Rig->Site;
    if(!F.Nav.Layered()||Plan.Ramps.Num()!=(Plan.Id==1?2:4)||Rig->Units[Pad].Num()!=Plan.Springs||
       F.Nav.Spans.Num()!=Plan.Tiles.Num()+Plan.Ramps.Num())return false;
    const FCollisionQueryParams Ignore(NAME_None,false,&F);
    auto Sweep=[&](FVector A,FVector B,float Radius=42.f,float Half=96.f){
        const FVector Lift(0,0,Half+11.);
        ++R.Samples;
        return !World->SweepTestByChannel(A+Lift,B+Lift,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Radius,Half),Ignore);
    };
    auto Marker=[&](FVector C,int Kind=0){
        FHitResult Touch;
        ++R.Samples;
        if(!World->LineTraceSingleByChannel(Touch,C+FVector(0,0,128),C-FVector(0,0,48),ECC_Visibility,Ignore)||
            FMath::Abs(Touch.ImpactPoint.Z-C.Z)>3.)return false;
        for(int J=0;J<24;++J){
            const auto Pt=C+FRotator(0,15.*J,0).Vector()*(Kind==2?1005.:Kind==1?12.:Kind==3?190.:180.);
            if(!Sweep(C,Pt,Kind==2?395.f:Kind==1?107.f:42.f,Kind==2?397.f:Kind==1?113.f:96.f))return false;
        }
        return true;
    };

    for(auto C:{Plan.Player,Plan.Center,Plan.Console,Plan.Chest,Plan.Exit})if(!Marker(C))return false;
    for(auto C:Plan.Defense)if(!Marker(C))return false;
    for(auto C:Plan.Spawn)if(!Marker(C,1))return false;
    for(auto C:Plan.Flank)if(!Marker(C,1))return false;
    for(int I=0;I<Plan.Springs;++I)if(!Marker(Plan.SpringAt[I]))return false;
    if(!Marker(Plan.Boss,2))return false;
    for(int I=0;I<36;++I){
        const auto Dir=FRotator(0,10.*I,0).Vector();
        if(!Sweep(Plan.Center,Plan.Center+Dir*1840.)||
           World->LineTraceTestByChannel(Plan.Center+Dir*210.+FVector(0,0,160),Plan.Boss+FVector(0,0,330),ECC_Visibility,Ignore))return false;
        ++R.Samples;
    }
    for(auto Span:Plan.Ramps){
        const auto D=(Span.High-Span.Low).GetSafeNormal2D();
        for(int J=-2;J<=2;++J){
            const auto Side=FVector(-D.Y,D.X,0.)*(J*154.);
            auto A=Span.Low+Side,B=Span.High+Side;
            if(!Sweep(A-D*210.,A)||!Sweep(A,B)||!Sweep(B,B+D*210.))return false;
        }
    }

    R.Old=Rig->Units[Drop][0].Mesh;
    if(!R.Old.IsValid())return false;
    R.Start=R.Old->GetComponentLocation();R.Latch=WalkCourse(Plan,R.Route);
    UE_LOG(LogTemp,Display,TEXT("WatchViews assembly PASS cut=%d probes=%d meshes=%d sections=%d ramps=%d"),
        Plan.Id,R.Samples,Rig->Count,Rig->Sections,Plan.Ramps.Num());
    return Connectivity(F);
}
}

void FluxWatchViews(AField& F,float Previous)
{
    using namespace WatchPlan;
    using namespace WatchPlan::Tour;
    static FSurvey R;
    if(Previous<=0||R.Player.Get()!=&F){R=FSurvey{};R.Player=&F;}
    if(R.End)return;
    auto* World=F.GetWorld();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* M=F.GetCharacterMovement();
    const FVector Here=F.GetActorLocation();
    const float Dt=FMath::Clamp(F.Clock-Previous,.001f,.05f),Age=F.Clock-R.Since;
    auto Fail=[&](const TCHAR* Why){
        R.End=F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("WatchViews FAIL %s t=%.2f stage=%d point=%d views=%d probes=%d at=%s"),Why,F.Clock,R.Stage,R.Point,R.View,R.Samples,*Here.ToString());
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!M||!F.Test||!F.TrialMode||F.Dead||F.TrialFail||F.Practice||F.Proof.Active||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxWatchViews"))){
        Fail(TEXT("offscreen disposable trial required"));return;
    }
    if(F.Clock>161.f||Age>150.f){Fail(TEXT("timeout"));return;}
    if(F.Clock<.28f||FScreenshotRequest::IsScreenshotRequested())return;
    const auto Go=[&](int S){R.Stage=S;R.Since=F.Clock;};
    const auto Stick=[&](float Push){PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftY,Push,Dt,1,FPlatformTime::Cycles64()));};
    const auto Snap=[&](const TCHAR* Label){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
            const FString Stem=FString::Printf(TEXT("%s%d"),Label,R.Variant);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Stem+TEXT(".png")),false,false);
        }
        UE_LOG(LogTemp,Display,TEXT("WatchViews view %s%d"),Label,R.Variant);
    };
    const auto Assemble=[&](int Cut){
        BuildArena(World,8663,1,false,false,false,false,false,false,false,1,false,false,false,-1,-1,false,false,-1,-1,Cut);
        F.Nav.Init(World);
    };
    F.Ready=true;F.Menu=F.Chart=F.Clear=F.SavePending=false;
    F.Wait=0;F.Spawn=999;F.Left=21;F.BossPending=false;F.Evade=0;F.ToastTime=0;F.LineOps.Present=false;
    if(!R.Stage){
        FParse::Value(FCommandLine::Get(),TEXT("Watch="),R.Variant);
        if(R.Variant<0||R.Variant>2){Fail(TEXT("Watch must be 0..2"));return;}
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();
        for(auto& S:F.Supplies)if(S.Actor)S.Actor->Destroy();
        F.Supplies.Reset();
        M->DisableMovement();F.Weapon->SetHiddenInGame(true,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
        TArray<TWeakObjectPtr<AActor>> Platforms;
        for(const auto& Route:F.SkySteps.Routes)Platforms.Add(Route.Owner);
        Assemble(R.Variant);
        if(!F.SkySteps.Routes.IsEmpty()||F.SkySteps.Next!=0||F.SkySteps.Active>=0||
           F.SkySteps.Lesson||Platforms.ContainsByPredicate([](const auto& Old){return Old.IsValid();}))
        {Fail(TEXT("previous course still active"));return;}
        UE_LOG(LogTemp,Display,TEXT("WatchViews course cleanup=%d"),Platforms.Num());
        if(!Physical(F,R)){Fail(TEXT("assembly or geometry"));return;}
        WatchPlan::Set(World,5,1,true,false);Go(1);return;
    }
    const auto* Site=WatchPlan::Read(World);
    auto* Art=Locate(World);
    if(!Site||!Art){Fail(TEXT("missing venue"));return;}


    const auto Button=[&](FKey Key,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
            Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    if(R.Stage==1){
        if(R.View==6){
            if(!R.Old.IsValid()||FVector::Dist(R.Start,R.Old->GetComponentLocation())<2.||
               Art->Alarm[1]<.92||Art->Alarm[0]>.08||Art->Mask!=10){Fail(TEXT("drive or lane response"));return;}
            M->StopMovementImmediately();M->SetMovementMode(MOVE_Walking);
            F.SetActorLocation(Site->Player+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
            F.Weapon->SetHiddenInGame(false,true);PC->SetControlRotation(FRotator::ZeroRotator);
            R.Moved=F.Clock;Go(3);return;
        }
        if(R.View==2)WatchPlan::Set(World,10,2,true,false);
        const auto& Cam=Angles[Site->Id][R.View];
        F.SetActorLocation(Cam.Position-FVector(0,0,64),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Cam.Target-Cam.Position).Rotation());
        Go(2);return;
    }
    if(R.Stage==2){
        if(Age<.55f)return;
        Snap(Angles[Site->Id][R.View++].Label);Go(1);return;
    }
    if(R.Stage==3){
        if(Age<.25f){Stick(0);return;}
        const FVector Feet=Here-FVector(0,0,98),Offset=R.Route[R.Point]-Feet;
        if(Feet.Z>136.&&Feet.Z<386.)R.First=true;
        if(Offset.Size2D()<85.&&FMath::Abs(Offset.Z)<65.){
            Stick(0);R.Moved=F.Clock;
            if(++R.Point==R.Route.Num()){
                if(!R.First||!Connectivity(F)){Fail(TEXT("ramp traversal"));return;}
                UE_LOG(LogTemp,Display,TEXT("WatchViews controller PASS arena=%d floor=1 time=%.2f"),R.Variant,F.Clock);
                Go(4);
            }
            return;
        }
        if(F.Clock-R.Moved>28.f){Fail(TEXT("blocked controller"));return;}
        PC->SetControlRotation(Offset.GetSafeNormal2D().Rotation());
        Stick(float(FMath::Clamp(Offset.Size2D()/304.,.41,1.)));return;
    }
    const FKey JumpKey=R.Second?EKeys::SpaceBar:EKeys::Gamepad_FaceButton_Bottom;
    if(R.Stage==4){
        const auto Inward=(Site->Center-Here).GetSafeNormal2D();
        PC->SetControlRotation(Inward.Rotation());
        Stick(0);
        if(Age<.42f||!M->IsMovingOnGround()){
            if(Age>2.f)Fail(TEXT("settling"));
            return;
        }
        if(FVector::Dist2D(Here,Site->SpringAt[0])>190.||WatchPlan::Spring(F,-Inward)){
            Fail(TEXT("pad drift or accidental launch"));return;
        }
        WatchPlan::Set(World,0,2,false,false);
        if(WatchPlan::Spring(F,Inward)){Fail(TEXT("intermission spring"));return;}
        WatchPlan::Set(World,10,2,true,false);
        // Isolate each competing movement state for this sample only. No
        // artificial launch is carried into the following input check.
        const auto Displaces=[&](auto& State,auto Value){
            const auto SavedState=State;
            State=Value;
            const bool Started=WatchPlan::Spring(F,Inward);
            State=SavedState;
            return Started;
        };
        if(Displaces(F.Evade,.2f)||Displaces(F.Bind,.2f)||Displaces(F.Slide,.2f)||
           Displaces(F.Menu,true)||Displaces(F.Chart,true)||Displaces(F.Wait,.2f)||
           Displaces(F.Mobility.Launch,true)||
           Displaces(M->PendingLaunchVelocity,FVector(41,0,70))){
            Fail(TEXT("movement priority"));return;
        }
        // Test intentionally suppresses Held(W). Both jumps use the same
        // stick vector and the actual PC A/Space edge independently.
        Stick(1);
        Go(5);return;
    }
    if(R.Stage==5){
        Stick(1);
        if(Age<.081f)return;
        Button(JumpKey,true);Go(6);return;
    }
    if(R.Stage==6){
        const int Expected=R.Second?2:1;
        if(Age>.102f||Art->Kicks==Expected){
            if(!R.Sent){
                Button(JumpKey,false);
                R.Sent=true;
            }
            Stick(0);
        }else Stick(1);
        if(Art->Kicks>Expected||Age>4.f||(Age>.36f&&Art->Kicks!=Expected)){
            Fail(TEXT("jump edge or missing movement hook"));return;
        }
        if(M->IsFalling()&&Here.Z>677.){
            if(!R.Observed&&Age>.32f){
                R.Observed=true;
                PC->SetControlRotation((Site->Center+FVector(0,0,120)-Here).Rotation());
                Snap(R.Second?TEXT("WatchKey"):TEXT("WatchPad"));
            }
            return;
        }
        if(Age<.6f||!M->IsMovingOnGround())return;
        if(!R.Observed||Here.Z>145.||Here.Size2D()<400.||Here.Size2D()>1970.){
            Fail(TEXT("return distance"));return;
        }
        UE_LOG(LogTemp,Display,TEXT("WatchViews jump PASS pad=%d landing=%.1f time=%.2f"),int(!R.Second),Here.Size2D(),Age);
        if(!R.Second){
            R.Second=true;R.Sent=R.Observed=false;
            M->StopMovementImmediately();
            F.SetActorLocation(Site->SpringAt[0]+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
            Go(4);return;
        }
        WatchPlan::Set(World,15,2,false,true);
        if(Art->Mask!=0||Art->Live||!Art->Won){Fail(TEXT("victory"));return;}
        Go(9);return;
    }
    F.Evade=3;
    if(R.Stage==9){
        if(Age<.55f)return;
        Assemble(R.Variant);
        if(R.Old.IsValid()||!Connectivity(F)){Fail(TEXT("release"));return;}
        const auto* NewStage=Locate(World);
        if(!NewStage||NewStage->Kicks||NewStage->Won||NewStage->Live||!NewStage->Loaded){
            Fail(TEXT("reuse"));return;
        }
        R.Old=NewStage->Units[Crown][0].Mesh;
        const auto Span=NewStage->Site.Ramps[0];
        const auto Direction=(Span.High-Span.Low).GetSafeNormal2D();
        F.SetActorLocation(Span.High+Direction*342.+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-8.,Direction.Rotation().Yaw+180.,0.));
        Go(7);return;
    }
    if(R.Stage==7){
        if(Age<.5f)return;
        F.AddBot(0);
        if(F.Bots.Num()!=1||!F.Bots[0].Actor){Fail(TEXT("spawn"));return;}
        auto& B=F.Bots[0];
        const auto Span=Site->Ramps[0];
        R.Last=B.Prev=B.Pos=Span.Low-(Span.High-Span.Low).GetSafeNormal2D()*311.;
        B.Actor->SetActorLocation(B.At(85));
        F.Flow=0;Go(8);return;
    }
    if(F.Bots.Num()!=1||Age>41.f){Fail(TEXT("pursuit"));return;}
    auto& B=F.Bots[0];
    if(FVector::Dist(B.Pos,R.Last)>238.||FMath::Abs(F.Nav.OnFloor(B.Pos).Z-B.Pos.Z)>4.){Fail(TEXT("enemy relocation"));return;}
    R.Last=B.Pos;
    if(B.Pos.Z>128.&&B.Pos.Z<383.){
        if(!R.Climbed)Snap(TEXT("WatchPursuit"));
        R.Climbed=true;
    }
    if(!R.Climbed||B.Pos.Z<504.||FVector::Dist2D(Here,B.Pos)>355.)return;
    F.Sector();
    if(R.Old.IsValid()||Read(World)){Fail(TEXT("release"));return;}
    R.End=true;
    UE_LOG(LogTemp,Display,TEXT("WatchViews complete PASS cut=%d views=%d checks=%d jumps=2 floors=2 chase=1 restore=1"),
        R.Variant,R.View+3,R.Samples);
    FPlatformMisc::RequestExit(false);
}
#endif
