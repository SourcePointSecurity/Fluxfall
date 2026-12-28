#include "TheatreWorks.h"
#include "TheatreClock.h"
#include "TheatrePath.h"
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOperaCheck,"Flux.Arena.Theatre",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOperaCheck::RunTest(const FString&)
{
    using namespace TheatreClock;
    for(int Cut=0;Cut<3;++Cut){
        TheatrePlan::FSite P;P.Dress(Cut);
        if(P.Variant!=Cut||FVector::Dist2D(P.Boss,P.Landing[3])<3300.||P.Secret[2].Z!=0.)
            return TestTrue(TEXT("Opera site"),false);
        for(int I=0;I<4;++I){
            for(auto S:P.Spawn[I])if(S.Z!=P.Landing[I].Z)return TestTrue(TEXT("Actor deck"),false);
            if(P.Goal[I].Z!=P.Landing[I].Z)return TestTrue(TEXT("Receiver deck"),false);
        }
    }
    for(int Hz:{20,30,60,120,240}){
        double Last=0.;int First=-1;
        for(int J=0;J<=3*Hz;++J){
            const double T=double(J)/Hz;
            const double Lift=Slide(T);
            if(Lift<Last||Lift>696.||(Pass(T)&&Lift<275.)||
                std::abs(Cloth(T,J%8))>6.0001||std::abs(Tide(T))>19.0001)
                return TestTrue(TEXT("Monotone door, clearance, cloth and tide"),false);
            Last=Lift;if(First<0&&Pass(T))First=J;
        }
        if(Last!=696.||First<.79*Hz||First>.79*Hz+1.01)return TestTrue(TEXT("Door timing"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace TheatrePlan::Tour
{
struct FFrame {const TCHAR* Name;FVector Eye,Focus;};
static const FFrame Frames[]={
    {TEXT("TheatreQuay"),{-9410,-5120,167},{-6900,-5120,642}},
    {TEXT("TheatreReef"),{-9300,-7680,196},{-11780,-9150,560}},
    {TEXT("TheatreTickets"),{-7100,-5310,198},{-2700,-4830,717}},
    {TEXT("TheatreLock"),{-3940,-5450,178},{-2560,-5120,412}},
    {TEXT("TheatreDressing"),{4230,-4350,717},{4340,-8090,870}},
    {TEXT("TheatreMasks"),{1070,-4430,690},{2500,-3900,790}},
    {TEXT("TheatreWires"),{5490,615,1208},{4830,5160,1551}},
    {TEXT("TheatreGrid"),{7150,8300,1270},{4100,4560,1790}},
    {TEXT("TheatreTrap"),{3700,6690,180},{2130,7110,192}},
    {TEXT("TheatreStage"),{-958,5120,1192},{-5650,5120,2090}},
    {TEXT("TheatreBoxes"),{-2850,3760,1200},{-7500,5510,2180}},
    {TEXT("TheatreOverture"),{-7520,4810,1280},{-3700,5520,2550}}
};
struct FSurvey
{
    TWeakObjectPtr<AField> Player;
    TWeakObjectPtr<USceneComponent> Old;
    TArray<FVector> Route;
    FVector Start{},Last{};
    float Since=0,Moved=0;
    int Stage=0,View=0,Point=0,Samples=0,Variant=0,Gates=0,Clicked=0;
    bool End=false,First=false,Top=false,Climbed=false;
};
static bool Connectivity(AField& F,FSurvey& R,int Count)
{
    const auto* Site=Read(F.GetWorld());
    if(!Site)return false;
    F.Nav.Update(Site->Arrival);
    for(int I=0;I<4;++I){
        const bool Reach=I<=Count;
        if(F.Nav.Connected(Site->Landing[I])!=Reach||F.Nav.Connected(Site->Goal[I])!=Reach||
            F.Nav.Connected(Site->Secret[I])!=Reach)return false;
        for(auto Mark:Site->Spawn[I])if(F.Nav.Connected(Mark)!=Reach)return false;
    }
    for(int I=0;I<3;++I){
        const auto C=Site->Gate[I]+FVector(0,0,142);
        const FVector Dir=I==1?FVector(0,180,0):FVector(180,0,0);
        ++R.Samples;
        if(Open(F.GetWorld(),I)!=(I<Count)||F.GetWorld()->LineTraceTestByChannel(
             C-Dir,C+Dir,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F))!=(I>=Count))return false;
    }
    F.Nav.Update(F.GetActorLocation());
    return true;
}
static bool Physical(AField& F,FSurvey& R)
{
    auto* World=F.GetWorld();
    const auto* Stage=Locate(World);
    if(!Stage||!Stage->Loaded||Stage->Count>240||Stage->Sections>1550||
        !Stage->Basket.IsValid()||!Stage->Aperture.IsValid()||!Stage->Hub.IsValid())return false;
    const auto& Plan=Stage->Site;
    if(Plan.Tiles.Num()!=209||Plan.Ramps.Num()!=4||!F.Nav.Layered()||F.Nav.Spans.Num()!=213)return false;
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
            const auto Pt=C+FRotator(0,15.*J,0).Vector()*(Kind==2?1400.:Kind==1?12.:180.);
            if(!Sweep(C,Pt,Kind==2?334.f:Kind==1?107.f:42.f,Kind==2?339.f:Kind==1?113.f:96.f))return false;
        }
        return true;
    };
    for(int I=0;I<4;++I){
        if(!Marker(Plan.Landing[I])||!Marker(Plan.Goal[I])||!Marker(Plan.Secret[I]))return false;
        for(auto P:Plan.Spawn[I])if(!Marker(P,1))return false;
        if((I==0||I==3)&&World->LineTraceTestByChannel(Plan.Landing[I]+FVector(0,0,160),
            Plan.Goal[I]+FVector(0,0,150),ECC_Visibility,Ignore))return false;
    }
    for(auto P:Plan.Prelude)if(!Marker(P))return false;
    if(World->LineTraceTestByChannel(Plan.Landing[2]+FVector(0,0,160),Plan.Prelude[2]+FVector(0,0,150),ECC_Visibility,Ignore))return false;
    if(!Marker(Plan.Boss,2)||!Marker(Plan.Chest)||!Marker(Plan.Exit))return false;
    for(auto Span:Plan.Ramps){
        const auto D=(Span.High-Span.Low).GetSafeNormal2D();
        for(int J=-2;J<=2;++J){
            const auto Side=FVector(-D.Y,D.X,0.)*(J*154.);
            auto A=Span.Low+Side,B=Span.High+Side;
            if(!Sweep(A-D*210.,A)||!Sweep(A,B)||!Sweep(B,B+D*210.))return false;
        }
    }
    R.Old=Stage->Basket;R.Start=Stage->Basket->GetComponentLocation();Course(R.Route);
    UE_LOG(LogTemp,Display,TEXT("TheatreViews assembly PASS variant=%d checks=%d meshes=%d sections=%d"),
        Plan.Variant,R.Samples,Stage->Count,Stage->Sections);
    return Connectivity(F,R,0);
}
}


void FluxTheatreViews(AField& F,float Previous)
{
    using namespace TheatrePlan;
    using namespace TheatrePlan::Tour;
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
        UE_LOG(LogTemp,Error,TEXT("TheatreViews FAIL %s t=%.2f stage=%d point=%d views=%d probes=%d at=%s"),Why,F.Clock,R.Stage,R.Point,R.View,R.Samples,*Here.ToString());
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!M||!F.Test||!F.TrialMode||F.Dead||F.TrialFail||F.Practice||F.Proof.Active||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxTheatreViews"))){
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
        UE_LOG(LogTemp,Display,TEXT("TheatreViews view %s%d"),Label,R.Variant);
    };
    const auto Assemble=[&](int Cut){
        BuildArena(World,8663,1,false,false,false,false,false,false,false,1,false,false,false,-1,-1,false,false,Cut);
        F.Nav.Init(World);
    };
    F.Ready=true;F.Menu=F.Chart=F.Clear=F.SavePending=false;
    F.Wait=0;F.Spawn=999;F.Left=21;F.BossPending=false;F.Evade=3;F.ToastTime=0;F.LineOps.Present=false;
    if(!R.Stage){
        FParse::Value(FCommandLine::Get(),TEXT("Theatre="),R.Variant);
        if(R.Variant<0||R.Variant>2){Fail(TEXT("Theatre must be 0, 1 or 2"));return;}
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
        if(R.View==int(UE_ARRAY_COUNT(Frames))){
            if(FVector::Dist(R.Start,Art->Basket->GetComponentLocation())<48.||Art->Release>0.){Fail(TEXT("hoist or reveal"));return;}
            M->StopMovementImmediately();M->SetMovementMode(MOVE_Walking);
            F.SetActorLocation(Site->Arrival+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
            F.Weapon->SetHiddenInGame(false,true);PC->SetControlRotation(FRotator::ZeroRotator);
            R.Moved=F.Clock;Go(3);return;
        }
        const auto& View=Frames[R.View];
        F.SetActorLocation(View.Eye-FVector(0,0,64),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((View.Focus-View.Eye).Rotation());
        Go(2);return;
    }
    if(R.Stage==2){
        if(Age<.49f)return;
        Snap(Frames[R.View++].Name);Go(1);return;
    }
    if(R.Stage==3){
        if(Age<.25f){Stick(0);return;}
        const FVector Feet=Here-FVector(0,0,98),Offset=R.Route[R.Point]-Feet;
        if(Feet.Z>128.&&Feet.Z<391.&&R.Point==1)R.First=true;
        if(Feet.Z>641.&&Feet.Z<905.&&R.Point==7)R.Top=true;
        if(Offset.Size2D()<85.&&FMath::Abs(Offset.Z)<65.){
            Stick(0);R.Moved=F.Clock;
            const int Reached=R.Point++;
            if(Reached==0||Reached==6||Reached==10){
                if(!Connectivity(F,R,R.Gates)){Fail(TEXT("gate before opening"));return;}
                Set(World,R.Gates+1,(1<<R.Gates)-1,false);
                if(Open(World,R.Gates)){Fail(TEXT("early latch"));return;}
                PC->SetControlRotation((Site->Gate[R.Gates]+FVector(0,0,244)-Here).Rotation());
                Go(4);return;
            }
            if(R.Point==R.Route.Num()){
                if(!R.First||!R.Top||R.Gates!=3||FVector::Dist(Feet,Site->Exit)>137.){Fail(TEXT("controller crossings"));return;}
                Set(World,4,15,true);
                PC->SetControlRotation(FRotator(9,0,0));
                UE_LOG(LogTemp,Display,TEXT("TheatreViews controller PASS ramps=2 gates=3 time=%.2f"),F.Clock);
                Go(5);return;
            }
            return;
        }
        if(F.Clock-R.Moved>22.f){Fail(TEXT("blocked controller"));return;}
        PC->SetControlRotation(Offset.GetSafeNormal2D().Rotation());
        Stick(float(FMath::Clamp(Offset.Size2D()/304.,.41,1.)));return;
    }
    Stick(0);
    if(R.Stage==4){
        const int N=R.Gates;
        const auto* Panel=Art->Door[N].Get();
        auto* Blocker=Art->Block[N].Get();
        FTransform Box;
        if(!Panel||!Blocker||!Blocker->GetInstanceTransform(0,Box,true)||
            FVector::Dist(Panel->GetComponentLocation()+FVector(0,0,340),Box.GetLocation())>.25){
            Fail(TEXT("panel collision alignment"));return;
        }
        const double Motion=Art->Time-Art->LiftAt[N];
        if(Open(World,N)!=TheatreClock::Pass(Motion)){Fail(TEXT("pass threshold"));return;}
        if(N==0&&R.Clicked==0&&Motion>.57){Snap(TEXT("TheatreUnlatch"));++R.Clicked;}
        if(Motion<1.37){if(Age>4.f)Fail(TEXT("door stalled"));return;}
        if(!Connectivity(F,R,N+1)||Blocker->IsCollisionEnabled()){Fail(TEXT("crossing refresh"));return;}
        ++R.Gates;
        Set(World,0,0,false);
        if(!Open(World,N)){Fail(TEXT("stale stamp relocked"));return;}
        R.Moved=F.Clock;Go(3);return;
    }
    if(R.Stage==5){
        if(Age<2.87f)return;
        if(Art->Release<.999||!Art->Chest.IsValid()||!Art->Chest->IsVisible()){Fail(TEXT("reveal"));return;}
        Snap(TEXT("TheatreCoda"));Go(6);return;
    }
    if(R.Stage==6){
        if(Age<.42f)return;
        F.Weapon->SetHiddenInGame(true,true);
        F.SetActorLocation(FVector(-2400,5120,1122),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(11.,180.,0.));Go(7);return;
    }
    if(R.Stage==7){
        if(Age<.5f)return;
        Snap(TEXT("TheatreEncore"));Go(8);return;
    }
    if(R.Stage==8){
        if(Age<.3f)return;
        Assemble((R.Variant+1)%3);
        Set(World,2,3,false);
        if(R.Old.IsValid()||!Connectivity(F,R,2)){Fail(TEXT("checkpoint restore"));return;}
        auto* NewStage=Locate(World);
        R.Old=NewStage->Basket;
        F.SetActorLocation(NewStage->Site.Landing[1]+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-6.,180.,0.));F.Weapon->SetHiddenInGame(false,true);
        Go(9);return;
    }
    if(R.Stage==9){
        if(Age<.5f)return;
        F.AddBot(0);
        if(F.Bots.Num()!=1||!F.Bots[0].Actor){Fail(TEXT("spawn"));return;}
        auto& B=F.Bots[0];
        R.Last=B.Prev=B.Pos=FVector(-2920,-5120,0);
        B.Actor->SetActorLocation(B.At(85));
        F.Flow=0;Go(10);return;
    }
    if(F.Bots.Num()!=1||Age>41.f){Fail(TEXT("pursuit"));return;}
    auto& B=F.Bots[0];
    if(FVector::Dist(B.Pos,R.Last)>238.||FMath::Abs(F.Nav.OnFloor(B.Pos).Z-B.Pos.Z)>4.){Fail(TEXT("enemy relocation"));return;}
    R.Last=B.Pos;
    if(B.Pos.Z>128.&&B.Pos.Z<383.){
        if(!R.Climbed)Snap(TEXT("TheatrePursuit"));
        R.Climbed=true;
    }
    if(!R.Climbed||B.Pos.Z<504.||FVector::Dist2D(Here,B.Pos)>355.)return;
    F.Sector();
    if(R.Old.IsValid()||Read(World)){Fail(TEXT("release"));return;}
    R.End=true;
    UE_LOG(LogTemp,Display,TEXT("TheatreViews complete PASS variant=%d views=%d checks=%d gates=3 floors=3 chase=1 restore=1"),
        R.Variant,R.View+4,R.Samples);
    FPlatformMisc::RequestExit(false);
}
#endif
