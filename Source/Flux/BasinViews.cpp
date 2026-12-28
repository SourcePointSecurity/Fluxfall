#include "BasinDecor.h"
#include "EstuaryClock.h"
#include "EstuaryRoute.h"
#include "Field.h"
#include "StormWarden.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxEstuaryCheck,"Flux.Arena.Estuary",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxEstuaryCheck::RunTest(const FString&)
{
    using namespace EstuaryClock;
    const BasinPlan::FSite Plan;
    for(int W=0;W<3;++W){
        const auto& P=Plan.Ward[W];
        for(auto A:{P.Start,P.Chest,P.Risk,P.Goal[0],P.Goal[1],P.Goal[2]}){
            if(A.Z!=P.Elite.Z||(A-P.Elite).Size()<930.)return TestTrue(TEXT("Event station apron"),false);
        }
    }
    for(int Hz:{20,30,60,120,240}){
        double Charge=0.,Yaw=0.;
        for(int I=0;I<64*Hz;++I){
            const auto T=double(I)/Hz;
            const auto A=Packet(T),B=Packet(T+1./Hz);
            const double Speed=Hz*std::hypot(A.X-B.X,A.Y-B.Y);
            if(A.Z<2445.||A.Z>2895.||Speed<440.||Speed>780.||std::abs(Sway(T,3))>1.00001)
                return TestTrue(TEXT("Gondola velocity and weather limits"),false);
            const double After=Mix(Charge,I>=Hz*12&&I<Hz*33?1.:0.,2.8,1./Hz);
            Yaw=Turn(Yaw,2,Charge,After,1./Hz);Charge=After;
        }
        if(std::abs(Yaw-19.*(64.+1.92*21.))>.001)
            return TestTrue(TEXT("Rotor travel across rates"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace BasinPlan
{
namespace Tour
{
struct FPhoto { const TCHAR* Name; FVector Eye,Point;int Ward,Step,Risk;bool Pay; };
static const FPhoto Views[]={
    {TEXT("BasinEstuary"),{-8670,-8280,11340},{410,230,321},-1,0,0,false},
    {TEXT("BasinPier"),{0,-111,172},{11,-7130,465},-1,0,0,false},
    {TEXT("BasinBeds"),{-211,-4340,242},{-32,-8810,479},0,0,0,false},
    {TEXT("BasinPunt"),{2800,-7910,214},{1820,-8850,109},0,1,0,false},
    {TEXT("BasinRush"),{1840,-6260,177},{2540,-6820,109},0,2,1,false},
    {TEXT("BasinCascade"),{-740,-6740,275},{0,-8710,465},0,3,2,false},
    {TEXT("BasinHerbarium"),{4270,-7620,158},{4311,-8500,123},0,3,2,true},
    {TEXT("BasinReward"),{-1680,-4460,164},{-1110,-4020,60},0,3,2,true},
    {TEXT("BasinArcade"),{3048,1110,452},{3130,3430,811},1,0,0,false},
    {TEXT("BasinCellar"),{5020,5180,179},{5830,5690,141},1,0,0,false},
    {TEXT("BasinCourier"),{5840,2610,735},{6230,3010,771},1,0,0,false},
    {TEXT("BasinHoney"),{5400,5960,703},{5230,7399,987},1,1,1,false},
    {TEXT("BasinPress"),{3770,5720,801},{4790,7480,904},1,2,2,false},
    {TEXT("BasinLinks"),{-280,3640,731},{-5980,3450,1490},2,0,0,false},
    {TEXT("BasinCoil"),{-5540,2440,1192},{-6220,2950,1194},2,0,0,false},
    {TEXT("BasinStorm"),{-4170,3771,1220},{-7020,6180,1570},2,1,1,false},
    {TEXT("BasinKite"),{-5310,7180,1260},{-6590,7840,1560},2,2,2,false},
    {TEXT("BasinSpur"),{-5030,8002,1320},{-5180,10040,914},2,3,2,true},
    {TEXT("BasinHome"),{-2634,-4300,2277},{-125,414,653},-1,0,0,false}
};
struct FSurvey
{
    TWeakObjectPtr<AField> Player;
    TWeakObjectPtr<USceneComponent> Old;
    TArray<FVector> Route;
    FVector Initial{},Last{};
    float Since=0,Moved=0;
    int Stage=0,View=0,Point=0,Samples=0;
    bool End=false,First=false,Top=false,Returned=false,Reached=false,Seen=false;
};
static bool Clearances(AField& F,FSurvey& R)
{
    auto* World=F.GetWorld();
    const auto* KitScene=Locate(World);
    if(!KitScene||!KitScene->Loaded||!KitScene->Spin.IsValid()||!KitScene->Cargo.IsValid()||
       !KitScene->Moor.IsValid()||!KitScene->Courier.IsValid()||KitScene->Parts>164||KitScene->Sections>1000)return false;
    const auto& P=KitScene->Site;
    if(P.Tiles.Num()!=84||P.Ramps.Num()!=11||F.Nav.Spans.Num()!=95||!F.Nav.Layered())return false;
    const FCollisionQueryParams Ignore(NAME_None,false,&F);
    auto Sweep=[&](FVector A,FVector B,float Radius=42.f,float Half=96.f){
        ++R.Samples;
        const auto Z=FVector(0,0,Half+11.);
        return !World->SweepTestByChannel(A+Z,B+Z,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Radius,Half),Ignore);
    };
    auto Walk=[&](FVector Q){
        FHitResult Touch;
        ++R.Samples;
        return F.Nav.Connected(Q)&&World->LineTraceSingleByChannel(Touch,Q+FVector(0,0,124),Q-FVector(0,0,42),ECC_Visibility,Ignore)&&
            FMath::Abs(Touch.ImpactPoint.Z-Q.Z)<3.;
    };
    auto Open=[&](FVector C,bool Large=false){
        if(!Walk(C))return false;
        for(int J=0;J<18;++J){
            const auto Pt=C+FRotator(0,J*20.,0).Vector()*(Large?700.:185.);
            if(!Sweep(C,Pt,Large?200.f:42.f,Large?290.f:96.f))return false;
            if(!Large&&World->LineTraceTestByChannel(Pt+FVector(0,0,160),C+FVector(0,0,87),ECC_Visibility,Ignore))return false;
        }
        return true;
    };
    F.Nav.Update(P.Arrival);
    if(!Open(P.Arrival)||!Open(P.Departure))return false;
    for(auto S:P.Secret)if(!Open(S))return false;
    for(int I=0;I<3;++I){
        const auto& W=P.Ward[I];
        if(!Open(W.Elite,true)||!Open(W.Start)||!Open(W.Risk)||!Open(W.Chest)||!Open(P.Vista[I]))return false;
        for(auto B:W.Spawn)if(!Walk(B))return false;
        for(auto K:W.Goal)if(!Open(K))return false;
        if(!KitScene->Rotor[I].IsValid()||!KitScene->Lid[I].IsValid()||!KitScene->Motor[I].IsValid())return false;
    }
    for(auto Span:P.Ramps){
        const auto Axis=(Span.High-Span.Low).GetSafeNormal2D();
        for(int J=-2;J<=2;++J){
            const auto V=FVector(-Axis.Y,Axis.X,0)*(J*154.);
            const auto A=Span.Low+V,B=Span.High+V;
            if(!Sweep(A-Axis*185.,A)||!Sweep(A,B)||!Sweep(B,B+Axis*185.))return false;
            for(int N=0;N<=10;++N)if(!Walk(A+(B-A)*(.1*N)))return false;
            if(A.Z>490.){
                const auto Ground=FVector(A.X,A.Y,0.);
                if(!Sweep(Ground+Axis*180.,Ground+Axis*1760.)||!Walk(Ground+Axis*920.))return false;
            }
        }
    }
    R.Old=KitScene->Cargo;
    R.Initial=KitScene->Cargo->GetComponentLocation();
    Walkway(R.Route);
    UE_LOG(LogTemp,Display,TEXT("BasinViews physical PASS probes=%d surfaces=%d sections=%d ramps=%d trees=%d"),R.Samples,KitScene->Parts,KitScene->Sections,P.Ramps.Num(),KitScene->Fans.Num());
    return true;
}
}
}


void FluxBasinViews(AField& F,float Previous)
{
    using namespace BasinPlan;
    using namespace BasinPlan::Tour;
    static FSurvey R;
    if(Previous<=0||R.Player.Get()!=&F){R=FSurvey{};R.Player=&F;}
    if(R.End)return;
    auto* World=F.GetWorld();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* M=F.GetCharacterMovement();
    const auto Here=F.GetActorLocation();
    const float Dt=FMath::Clamp(F.Clock-Previous,.001f,.05f),Age=F.Clock-R.Since;
    auto Fail=[&](const TCHAR* Why){
        R.End=F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("BasinViews FAIL %s t=%.2f stage=%d point=%d views=%d probes=%d at=%s"),Why,F.Clock,R.Stage,R.Point,R.View,R.Samples,*Here.ToString());
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!M||!F.Test||!F.TrialMode||F.Dead||F.TrialFail||F.Practice||F.Proof.Active||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxBasinViews"))){
        Fail(TEXT("offscreen disposable trial required"));return;
    }
    if(F.Clock>163.f||Age>112.f){Fail(TEXT("timeout"));return;}
    if(F.Clock<.28f||FScreenshotRequest::IsScreenshotRequested())return;
    const auto Go=[&](int S){R.Stage=S;R.Since=F.Clock;};
    const auto Stick=[&](float Push){PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftY,Push,Dt,1,FPlatformTime::Cycles64()));};
    F.Ready=true;F.Menu=F.Chart=F.Clear=F.SavePending=false;
    F.Wait=0;F.Spawn=999;F.Left=21;F.BossPending=false;F.Evade=3;F.ToastTime=0;F.LineOps.Present=false;
    if(!R.Stage){
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();
        for(auto& S:F.Supplies)if(S.Actor)S.Actor->Destroy();
        F.Supplies.Reset();
        M->DisableMovement();F.Weapon->SetHiddenInGame(true,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
        BuildArena(World,8663,1,false,false,false,false,false,false,false,1,false,false,false,-1,-1,false,true);
        F.Nav.Init(World);
        if(!Clearances(F,R)){Fail(TEXT("assembly or geometry"));return;}
        Go(1);return;
    }
    const auto* Site=Read(World);
    auto* Art=Locate(World);
    if(!Site||!Art){Fail(TEXT("missing venue"));return;}
    if(R.Stage==1){
        if(R.View==int(UE_ARRAY_COUNT(Views))){
            if(FVector::Dist(R.Initial,Art->Cargo->GetComponentLocation())<560.||!R.Seen||!R.Reached){Fail(TEXT("rig update"));return;}
            M->StopMovementImmediately();M->SetMovementMode(MOVE_Walking);
            F.SetActorLocation(Site->Arrival+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
            F.Weapon->SetHiddenInGame(false,true);
            PC->SetControlRotation(FRotator::ZeroRotator);
            Go(3);return;
        }
        const auto& View=Views[R.View];
        F.SetActorLocation(View.Eye-FVector(0,0,64),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((View.Point-View.Eye).Rotation());
        Set(World,View.Ward,View.Step,View.Risk,R.View>=18?7:R.View>=13?3:R.View>=8?1:0,0,0,View.Pay);
        Go(2);return;
    }
    if(R.Stage==2){
        if(Age<(R.View==10?2.36f:.54f))return;
        const auto& View=Views[R.View];
        if(View.Ward==2&&View.Step<3){
            const auto Center=Site->Ward[2].Goal[View.Step]+FVector(0,0,170);
            if(!Art->Coil.IsValid()||!Art->Coil->IsVisible()||
               FVector::Dist(Art->Coil->GetComponentLocation(),Center)>.05){Fail(TEXT("live induction target"));return;}
        }
        if(View.Risk==1){
            if(!Art->Beacon[View.Ward]->IsVisible()){Fail(TEXT("risk wheel"));return;}
            R.Seen=true;
        }
        if(View.Pay){
            if(!Art->Chest[View.Ward]->IsVisible()||Art->Reveal[View.Ward]<.76){
                Fail(TEXT("reward plinth"));return;
            }
            R.Reached=true;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(View.Name)+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("BasinViews view %s"),View.Name);
        ++R.View;Go(1);return;
    }
    if(R.Stage==3){
        // From this point on, walk the actual loop. The route includes the
        // high court and a different return staircase. Never teleport.
        if(Age<.25f){Stick(0);return;}
        const auto Feet=Here-FVector(0,0,98);
        const auto Offset=R.Route[R.Point]-Feet;
        if(Feet.Z>128.&&Feet.Z<391.&&R.Point<6)R.First=true;
        if(Feet.Z>641.&&Feet.Z<905.)R.Top=true;
        if(R.Top&&Feet.Z>616.&&Feet.Z<897.&&R.Point>9)R.Returned=true;
        if(Offset.Size2D()<85.&&FMath::Abs(Offset.Z)<65.){
            Stick(0);
            R.Moved=F.Clock;
            if(++R.Point==R.Route.Num()){
                if(!R.First||!R.Top||!R.Returned||FVector::Dist(Feet,Site->Departure)>137.){Fail(TEXT("four ascents and descents"));return;}
                Go(4);
            }
            return;
        }
        if(F.Clock-R.Moved>18.f&&R.Point>0){Fail(TEXT("blocked crossing"));return;}
        PC->SetControlRotation(Offset.GetSafeNormal2D().Rotation());
        Stick(float(FMath::Clamp(Offset.Size2D()/304.,.41,1.)));return;
    }
    Stick(0);
    if(R.Stage==4&&Age<.45f)return;
    if(R.Stage==4){
        F.AddBot(0);
        if(F.Bots.Num()!=1){Fail(TEXT("spawn"));return;}
        auto& B=F.Bots[0];
        R.Last=B.Prev=B.Pos=FVector(1024,2940,512);
        B.Actor->SetActorLocation(B.At(85));
        F.Flow=0;PC->SetControlRotation(FRotator(-3,60,0));Go(5);return;
    }
    if(F.Bots.Num()!=1){Fail(TEXT("pursuer removed"));return;}
    auto& B=F.Bots[0];
    if((B.Pos-R.Last).Size()>238.||FMath::Abs(F.Nav.OnFloor(B.Pos).Z-B.Pos.Z)>3.){Fail(TEXT("relocation"));return;}
    R.Last=B.Pos;
    if(B.Pos.Z>117.&&B.Pos.Z<362.)R.First=false;
    if(R.First||B.Pos.Z>7.||FVector::Dist2D(Here,B.Pos)>355.)return;
    F.Sector();
    if(R.Old.IsValid()||Read(World)){Fail(TEXT("venue release"));return;}
    R.End=true;
    UE_LOG(LogTemp,Display,TEXT("BasinViews complete PASS views=%d checks=%d ramps=11 controller=4 chase=1"),R.View,R.Samples);
    FPlatformMisc::RequestExit(false);
}
#endif
