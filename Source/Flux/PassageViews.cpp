#include "PassageWorks.h"
#include "PassageClock.h"
#include "PassagePath.h"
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPassageCheck,"Flux.Arena.Passage",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPassageCheck::RunTest(const FString&)
{
    using namespace PassagePlan;
    for(int Cut=0;Cut<=8;++Cut){
        FSite Site;Site.Dress(Cut);
        if(Site.Id!=Cut||Site.Destination()!=Cut/3||Site.Variant()!=Cut%3||
           Site.Switch[0].Z!=Site.Arrive.Z||Site.Secret.Z!=0.||
           FVector::Dist2D(Site.Boss,Site.Landing)<3300.||Site.Boss.Z!=Site.Landing.Z)
            return TestTrue(TEXT("Arrival and arena"),false);
        TArray<FVector> Path;
        const int Latch=Course(Site,Path);
        if(Path.IsEmpty()||Path[0]!=Site.Switch[0]||Latch!=Path.Num()-4||Path.Last()!=Site.Exit)
            return TestTrue(TEXT("Controller route"),false);
        for(auto At:Site.FinalSpawn)if(At.Z!=Site.Boss.Z)return TestTrue(TEXT("Final spawn deck"),false);
        for(int Hz:{20,30,60,120,240}){
            double Last=0.;int First=-1;
            for(int J=0;J<=2*Hz;++J){
                const double T=double(J)/Hz;
                const double Gap=FClock::Gap(T);
                const double A=FClock::Trip(Cut/3,T,0),B=FClock::Trip(Cut/3,T,1);
                if(Gap<Last||Gap>1.||Gap-Last>1.5/Hz/FClock::Shutter+.00001||
                   std::abs(A+B-1.)>.0001||A<.055||B<.055)
                    return TestTrue(TEXT("Door travel and tram pairing"),false);
                Last=Gap;if(First<0&&Gap==1.)First=J;
            }
            if(Last!=1.||First<FClock::Shutter*Hz||First>FClock::Shutter*Hz+1.001)
                return TestTrue(TEXT("Door frame"),false);
        }
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace PassagePlan::Walk
{
struct FFrame {const TCHAR* Label;FVector Eye,Focus;};
static constexpr int Angles=6;
static const FFrame Frames[3][Angles]={
    {
        {TEXT("PassageStart"),{-8390,-4608,166},{-2860,-4608,475}},
        {TEXT("PassageTransit"),{-4600,-3610,1960},{-7350,-7120,2450}},
        {TEXT("PassageStreet"),{-2490,-2550,804},{1400,-3020,905}},
        {TEXT("PassageSecret"),{-7550,-1410,165},{-8160,-1420,137}},
        {TEXT("PassageGate"),{2050,-2800,701},{2560,0,1270}},
        {TEXT("PassageIcon"),{2400,3410,780},{4970,7450,1730}}
    },{
        {TEXT("PassageStart"),{-7440,-4608,169},{-2440,-4608,376}},
        {TEXT("PassageTransit"),{-7300,-3900,1880},{-4070,-6520,2530}},
        {TEXT("PassageStreet"),{-6820,3100,759},{-3950,6290,1210}},
        {TEXT("PassageSecret"),{-1940,-7170,174},{-1220,-7340,119}},
        {TEXT("PassageGate"),{-3150,3610,701},{0,3584,1250}},
        {TEXT("PassageIcon"),{4020,6870,1097},{8140,7870,1820}}
    },{
        {TEXT("PassageStart"),{-8510,-3584,678},{-3410,-3590,964}},
        {TEXT("PassageTransit"),{-7810,-3580,1580},{-4550,-3610,2510}},
        {TEXT("PassageStreet"),{-436,-4080,193},{-490,-310,873}},
        {TEXT("PassageSecret"),{-7370,-1360,168},{-7350,340,147}},
        {TEXT("PassageGate"),{-1210,-512,168},{1024,-512,746}},
        {TEXT("PassageIcon"),{4310,-4290,287},{8070,-4900,1270}}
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
    bool End=false,First=false,Climbed=false,Observed=false;
};
static bool Connectivity(AField& F,bool Opened)
{
    const auto* Site=Read(F.GetWorld());
    if(!Site||Open(F.GetWorld())!=Opened)return false;
    F.Nav.Update(Site->Arrive);
    if(!F.Nav.Connected(Site->Secret)||!F.Nav.Connected(Site->Center))return false;
    for(auto Mark:Site->Switch)if(!F.Nav.Connected(Mark))return false;
    for(auto Mark:Site->Spawn)if(!F.Nav.Connected(Mark))return false;
    for(auto Mark:Site->FinalSpawn)if(F.Nav.Connected(Mark)!=Opened)return false;
    for(auto Mark:{Site->Landing,Site->Boss,Site->Chest,Site->Exit})if(F.Nav.Connected(Mark)!=Opened)return false;
    return true;
}
static bool Physical(AField& F,FSurvey& R)
{
    auto* World=F.GetWorld();
    const auto* Rig=Locate(World);
    if(!Rig||!Rig->Loaded||Rig->Count>210||Rig->Sections>1400||
       Rig->Units[Vehicle].Num()!=2||Rig->Units[Rotor].Num()!=1||
       Rig->Units[Clue].Num()!=3||Rig->Units[Door].Num()!=2)return false;
    const auto& Plan=Rig->Site;
    if(!F.Nav.Layered()||Plan.Ramps.Num()!=(Plan.Destination()==2?3:2)||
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

    for(auto C:{Plan.Arrive,Plan.Center,Plan.Landing,Plan.Secret,Plan.Chest,Plan.Exit})if(!Marker(C))return false;
    for(auto C:Plan.Switch)if(!Marker(C))return false;
    for(auto C:Plan.Spawn)if(!Marker(C,1))return false;
    for(auto C:Plan.FinalSpawn)if(!Marker(C,1))return false;
    if(!Marker(Plan.Boss,2)||!Marker(Plan.Secret,3))return false;
    for(int I=0;I<24;++I){
        const auto Eye=Plan.Secret+FRotator(0,15.*I,0).Vector()*190.+FVector(0,0,160);
        if(World->LineTraceTestByChannel(Eye,Plan.Secret+FVector(0,0,92),ECC_Visibility,Ignore))return false;
        ++R.Samples;
    }
    for(int K=-1;K<=1;++K){
        const auto Side=FRotator(0,Plan.Yaw[1],0).Quaternion().GetAxisY()*(K*155.);
        if(World->LineTraceTestByChannel(Plan.Arrive+FVector(0,K*135,160),Plan.Switch[0]+FVector(0,0,150),ECC_Visibility,Ignore)||
           World->LineTraceTestByChannel(Plan.Landing+Side+FVector(0,0,160),Plan.Boss+FVector(0,0,330),ECC_Visibility,Ignore))return false;
        R.Samples+=2;
    }
    for(auto Span:Plan.Ramps){
        const auto D=(Span.High-Span.Low).GetSafeNormal2D();
        for(int J=-2;J<=2;++J){
            const auto Side=FVector(-D.Y,D.X,0.)*(J*154.);
            auto A=Span.Low+Side,B=Span.High+Side;
            if(!Sweep(A-D*210.,A)||!Sweep(A,B)||!Sweep(B,B+D*210.))return false;
        }
    }

    R.Old=Rig->Units[Vehicle][0].Mesh;
    if(!R.Old.IsValid())return false;
    R.Start=R.Old->GetComponentLocation();R.Latch=Course(Plan,R.Route);
    UE_LOG(LogTemp,Display,TEXT("PassageViews assembly PASS cut=%d probes=%d meshes=%d sections=%d ramps=%d"),
        Plan.Id,R.Samples,Rig->Count,Rig->Sections,Plan.Ramps.Num());
    return Connectivity(F,false);
}
}

void FluxPassageViews(AField& F,float Previous)
{
    using namespace PassagePlan;
    using namespace PassagePlan::Walk;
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
        UE_LOG(LogTemp,Error,TEXT("PassageViews FAIL %s t=%.2f stage=%d point=%d views=%d probes=%d at=%s"),Why,F.Clock,R.Stage,R.Point,R.View,R.Samples,*Here.ToString());
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!M||!F.Test||!F.TrialMode||F.Dead||F.TrialFail||F.Practice||F.Proof.Active||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxPassageViews"))){
        Fail(TEXT("offscreen disposable trial required"));return;
    }
    if(F.Clock>205.f||Age>150.f){Fail(TEXT("timeout"));return;}
    if(F.Clock<.28f||FScreenshotRequest::IsScreenshotRequested())return;
    const auto Go=[&](int S){R.Stage=S;R.Since=F.Clock;};
    const auto Stick=[&](float Push){PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftY,Push,Dt,1,FPlatformTime::Cycles64()));};
    const auto Snap=[&](const TCHAR* Label){
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
            const FString Stem=FString::Printf(TEXT("%s%d"),Label,R.Variant);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Stem+TEXT(".png")),false,false);
        }
        UE_LOG(LogTemp,Display,TEXT("PassageViews view %s%d"),Label,R.Variant);
    };
    const auto Assemble=[&](int Cut){
        BuildArena(World,8663,1,false,false,false,false,false,false,false,1,false,false,false,-1,-1,false,false,-1,Cut);
        F.Nav.Init(World);
    };
    F.Ready=true;F.Menu=F.Chart=F.Clear=F.SavePending=false;
    F.Wait=0;F.Spawn=999;F.Left=21;F.BossPending=false;F.Evade=3;F.ToastTime=0;F.LineOps.Present=false;
    if(!R.Stage){
        FParse::Value(FCommandLine::Get(),TEXT("Passage="),R.Variant);
        if(R.Variant<0||R.Variant>8){Fail(TEXT("Passage must be 0..8"));return;}
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();
        for(auto& S:F.Supplies)if(S.Actor)S.Actor->Destroy();
        F.Supplies.Reset();
        M->DisableMovement();F.Weapon->SetHiddenInGame(true,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
        Assemble(R.Variant);
        if(!Physical(F,R)){Fail(TEXT("assembly or geometry"));return;}
        Go(1);return;
    }
    const auto* Site=Read(World);
    auto* Art=Locate(World);
    if(!Site||!Art){Fail(TEXT("missing venue"));return;}

    if(R.Stage==1){
        if(R.View==Angles){
            if(!R.Old.IsValid()||FVector::Dist(R.Start,R.Old->GetComponentLocation())<45.||Art->Unlocked){Fail(TEXT("tram or latch"));return;}
            M->StopMovementImmediately();M->SetMovementMode(MOVE_Walking);
            F.SetActorLocation(Site->Arrive+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
            F.Weapon->SetHiddenInGame(false,true);PC->SetControlRotation(FRotator::ZeroRotator);
            R.Moved=F.Clock;Go(3);return;
        }
        const auto& View=Frames[Site->Destination()][R.View];
        F.SetActorLocation(View.Eye-FVector(0,0,64),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((View.Focus-View.Eye).Rotation());
        Go(2);return;
    }
    if(R.Stage==2){
        if(R.View==1&&R.Old.IsValid()){
            const auto Target=R.Old->GetComponentLocation()-FVector(0,0,338.);
            PC->SetControlRotation((Target-F.GetPawnViewLocation()).Rotation());
        }
        if(Age<.52f)return;
        Snap(Frames[Site->Destination()][R.View++].Label);Go(1);return;
    }
    if(R.Stage==3){
        if(Age<.25f){Stick(0);return;}
        const FVector Feet=Here-FVector(0,0,98),Offset=R.Route[R.Point]-Feet;
        if(Feet.Z>136.&&Feet.Z<386.)R.First=true;
        if(Offset.Size2D()<85.&&FMath::Abs(Offset.Z)<65.){
            Stick(0);R.Moved=F.Clock;
            const int Reached=R.Point++;
            if(Reached==0){
                Set(World,1,false,false,false);
                if(Art->Mask!=1||Art->Units[Clue][0].Mesh->IsVisible()){Fail(TEXT("badge"));return;}
            }
            if(Reached==R.Latch){
                if(!R.First||!Connectivity(F,false)){Fail(TEXT("closed route"));return;}
                Set(World,7,true,true,false);
                if(Open(World)||!Art->Charged||Art->Mask!=7){Fail(TEXT("early latch"));return;}
                PC->SetControlRotation((Site->Gate+FVector(0,0,252)-Here).Rotation());
                Go(4);return;
            }
            if(R.Point==R.Route.Num()){
                if(!Art->Unlocked||FVector::Dist(Feet,Site->Exit)>137.){Fail(TEXT("controller crossings"));return;}
                Set(World,7,true,true,true);
                PC->SetControlRotation((Site->Chest+FVector(0,0,83)-F.GetPawnViewLocation()).Rotation());
                UE_LOG(LogTemp,Display,TEXT("PassageViews controller PASS tier=1 gate=1 time=%.2f"),F.Clock);
                Go(5);return;
            }
            return;
        }
        if(F.Clock-R.Moved>28.f){Fail(TEXT("blocked controller"));return;}
        PC->SetControlRotation(Offset.GetSafeNormal2D().Rotation());
        Stick(float(FMath::Clamp(Offset.Size2D()/304.,.41,1.)));return;
    }
    Stick(0);
    if(R.Stage==4){
        for(int Side=0;Side<2;++Side){
            const auto* Panel=Art->Units[Door][Side].Mesh.Get();
            auto* Blocker=Art->Block[Side].Get();
            FTransform Box;
            if(!Panel||!Blocker||!Blocker->GetInstanceTransform(0,Box,true)||
               FVector::Dist(Panel->GetComponentLocation()+FVector(0,0,340),Box.GetLocation())>.25||
               Blocker->IsCollisionEnabled()==Open(World)){
                Fail(TEXT("panel collision synchrony"));return;
            }
        }
        if(!R.Observed&&Art->Slide>.35&&Art->Slide<.86){
            R.Observed=true;
            Snap(TEXT("PassageShutter"));
        }
        if(Age>4.f){Fail(TEXT("door open timeout"));return;}
        if(!Open(World))return;
        if(!R.Observed||!Connectivity(F,true)){Fail(TEXT("route refresh"));return;}
        Set(World,7,true,false,false);
        if(!Open(World)){Fail(TEXT("relatch during run"));return;}
        R.Moved=F.Clock;Go(3);return;
    }
    if(R.Stage==5){
        if(Age<1.9f)return;
        if(!Art->Prize||!Art->Units[Lid][0].Mesh.IsValid()){Fail(TEXT("reveal"));return;}
        Snap(TEXT("PassagePrize"));Go(6);return;
    }
    if(R.Stage==6){
        if(Age<.42f)return;
        Assemble(3*(R.Variant/3)+(R.Variant+1)%3);
        Set(World,7,false,true,false);
        if(R.Old.IsValid()||!Connectivity(F,true)){Fail(TEXT("checkpoint restore"));return;}
        const auto* NewStage=Locate(World);
        R.Old=NewStage->Units[Vehicle][0].Mesh;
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
        if(!R.Climbed)Snap(TEXT("PassagePursuit"));
        R.Climbed=true;
    }
    if(!R.Climbed||B.Pos.Z<504.||FVector::Dist2D(Here,B.Pos)>355.)return;
    F.Sector();
    if(R.Old.IsValid()||Read(World)){Fail(TEXT("release"));return;}
    R.End=true;
    UE_LOG(LogTemp,Display,TEXT("PassageViews complete PASS cut=%d views=%d checks=%d gate=1 floors=2 chase=1 restore=1"),
        R.Variant,R.View+3,R.Samples);
    FPlatformMisc::RequestExit(false);
}
#endif
