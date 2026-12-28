#include "SignalDetail.h"
#include "SignalRotor.h"
#include "Field.h"
#include "StormWarden.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Camera/CameraComponent.h"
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxKeeperTest,"Flux.Arena.Signal",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxKeeperTest::RunTest(const FString&)
{
    using namespace SignalPlan;
    for(int Rate:{20,30,60,120,240}){
        double Value=.28,Low=180.,High=180.,Previous=OpticalYaw(0.);
        for(int J=1;J<=Rate*30;++J){
            const double T=double(J)/Rate,A=OpticalYaw(T);
            Value=Track(Value,Brightness(true,3),1./Rate);
            if(FMath::Abs(A-Previous)>19.4/Rate||A<133.||A>227.||FMath::Abs(Gust(T,4))>1.000001)
                return TestTrue(TEXT("Lens speed, cloth and travel limits"),false);
            Low=FMath::Min(Low,A);High=FMath::Max(High,A);Previous=A;
        }
        if(Low>133.02||High<226.98||Value<.9999)return TestTrue(TEXT("Stable mechanical sweep"),false);
    }
    TArray<Highline::FSpan> Sample;
    Highline::FSpan Grade;
    Grade.Center={5120,1024,512};Grade.Axis={1,0,0};Grade.Width=448;Grade.Layer=4;
    Sample.Add(Grade);
    for(int I=0;I<=32;++I){
        const auto A=Grade.Center+FVector(I*64.,0,I*16.);
        const auto B=FVector(A.X,A.Y,0.);
        if(Highline::Floor(Sample,A)!=A.Z||Highline::Floor(Sample,B)!=0.)
            return TestTrue(TEXT("Bridge and undercroft are separate"),false);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace SignalPlan
{
namespace Gallery
{
struct FView
{
    const TCHAR* Name;
    FVector Eye,Point;
};
static const FView Views[]={
    {TEXT("SignalHarbour"),{-2320,5100,4700},{4860,0,705}},
    {TEXT("SignalGate"),{60,0,167},{4520,0,658}},
    {TEXT("SignalGarden"),{71,-312,190},{1292,-917,106}},
    {TEXT("SignalWreck"),{540,4520,403},{2100,3650,319}},
    {TEXT("SignalLocker"),{2120,2820,155},{2120,3820,122}},
    {TEXT("SignalArches"),{931,-2048,409},{4310,-1920,918}},
    {TEXT("SignalCloister"),{3560,1243,680},{4170,61,699}},
    {TEXT("SignalBridge"),{4530,1024,710},{8920,393,1710}},
    {TEXT("SignalBelow"),{6570,3001,325},{5880,348,369}},
    {TEXT("SignalCrown"),{7380,-980,1260},{9760,0,1760}},
    {TEXT("SignalBeam"),{6350,-4720,2440},{8620,0,2100}},
    {TEXT("SignalLantern"),{8360,-680,2700},{9910,0,2592}},
    {TEXT("SignalReturn"),{7880,-218,1220},{3020,528,670}}
};
struct FRun
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<USceneComponent> Last;
    int Step=0,Frame=0,Checks=0,Course=0;
    float Since=0;
    FVector Initial{},Prior{};
    bool Done=false,First=false,Second=false,Chase=false;
};

static bool Probe(AField& F,FRun& Run)
{
    auto* World=F.GetWorld();
    auto* Site=LocateTower(World);
    if(!Site||!Site->Loaded||!Site->Lens.IsValid()||!Site->Cloth.IsValid()||
       !Site->Light.IsValid()||!Site->Fire.IsValid()||!Site->Haze.IsValid()||
       !F.Nav.Layered()||Site->Parts!=32||Site->Sections>320)return false;
    auto& P=Site->Plan;
    if(P.Ramps.Num()!=5||P.Tiles.Num()!=26||F.Nav.Spans.Num()!=31)return false;
    const FCollisionQueryParams Ignore(NAME_None,false,&F);
    auto Sweep=[&](FVector A,FVector B,float Radius=42.f,float Half=96.f){
        ++Run.Checks;
        const FVector Up(0,0,Half+9.);
        return !World->SweepTestByChannel(A+Up,B+Up,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Radius,Half),Ignore);
    };
    auto Reach=[&](FVector Point){
        ++Run.Checks;
        FHitResult Touch;
        return F.Nav.Connected(Point)&&World->LineTraceSingleByChannel(Touch,Point+FVector(0,0,124),Point-FVector(0,0,54),ECC_Visibility,Ignore)&&
            FMath::Abs(Touch.ImpactPoint.Z-Point.Z)<3.;
    };
    F.Nav.Update(P.Arrival);
    if(!Reach(P.Escape)||!Reach(P.Boss)||!Reach(P.Arrival))return false;
    for(auto Spawn:P.Spawn)if(!Reach(Spawn))return false;
    for(int I=0;I<3;++I){
        const auto Goal=P.Goal[I],Cache=P.Secret[I];
        if(!Reach(P.Landing[I])||!Reach(Goal)||!Reach(Cache)||!Site->Face[I].IsValid()||!Site->Face[I+3].IsValid())return false;
        for(int K=0;K<16;++K){
            const auto Axis=FRotator(0,K*22.5,0).Vector();
            if(!Sweep(P.Landing[I],P.Landing[I]+Axis*93.)||!Sweep(Goal,Goal+Axis*210.)||!Sweep(Cache,Cache+Axis*145.))return false;
        }
        for(double Y:{-120.,0.,120.})for(auto Receiver:{FVector(0,-125,144),FVector(0,0,144),FVector(0,0,188),FVector(0,125,144)}){
            ++Run.Checks;
            if(World->LineTraceTestByChannel(Goal+FVector(-600,Y,160),Goal+Receiver,ECC_Visibility,Ignore))return false;
        }
    }
    for(int K=0;K<36;++K){
        auto N=FRotator(0,K*10.,0).Vector();
        if(!Sweep(P.Boss,P.Boss+N*900.,243.f,248.f))return false;
    }
    if(FVector::Dist2D(P.Boss,P.Landing[2])<1800.||!Site->Directions[0].IsValid()||!Site->Directions[1].IsValid())return false;
    if(World->LineTraceTestByChannel(P.Arrival+FVector(0,0,160),P.Boss+FVector(0,0,220),ECC_Visibility,Ignore))return false;
    for(auto R:P.Ramps){
        const auto N=(R.High-R.Low).GetSafeNormal2D();
        const auto Across=FVector(-N.Y,N.X,0);
        for(double Side:{-308.,-180.,0.,180.,308.}){
            const auto A=R.Low+Across*Side,B=R.High+Across*Side;
            if(!Sweep(A-N*180.,A)||!Sweep(A,B)||!Sweep(B,B+N*180.))return false;
            for(int K=0;K<=16;++K)if(!Reach(A+(B-A)*(K/16.)))return false;
            if(A.Z>450.){
                const auto Base=FVector(A.X,A.Y,0.);
                if(!Sweep(Base+N*180.,Base+N*1750.)||!Reach(Base+N*848.))return false;
                if(F.Nav.Line(Base+N*1024.,A+(B-A)*.5))return false;
            }
        }
    }
    Run.Initial=Focus(World);
    Run.Last=Site->Lens;
    UE_LOG(LogTemp,Display,TEXT("SignalViews physical checks=%d parts=%d sections=%d ramps=%d"),Run.Checks,Site->Parts,Site->Sections,P.Ramps.Num());
    return true;
}
}
}

void FluxSignalViews(AField& F,float Previous)
{
    using namespace SignalPlan;
    using namespace SignalPlan::Gallery;
    static FRun R;
    if(Previous<=0||R.Owner.Get()!=&F){R=FRun{};R.Owner=&F;}
    if(R.Done)return;
    auto* World=F.GetWorld();
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* M=F.GetCharacterMovement();
    const auto Here=F.GetActorLocation();
    const float Dt=FMath::Clamp(F.Clock-Previous,.001f,.05f),Age=F.Clock-R.Since;
    auto Fail=[&](const TCHAR* Why){
        R.Done=true;F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("SignalViews FAIL %s t=%.2f step=%d course=%d shots=%d checks=%d position=%s"),Why,F.Clock,R.Step,R.Course,R.Frame,R.Checks,*Here.ToString());
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!M||!F.Test||!F.TrialMode||F.Dead||F.TrialFail||F.Practice||F.Proof.Active||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxSignalViews"))){
       Fail(TEXT("offscreen disposable trial required"));return;
    }
    if(F.Clock<.28f||FScreenshotRequest::IsScreenshotRequested())return;
    if(F.Clock>102.f||Age>41.f){Fail(TEXT("timeout"));return;}
    const auto Go=[&](int S){R.Step=S;R.Since=F.Clock;};
    const auto Stick=[&](float Push){PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftY,Push,Dt,1,FPlatformTime::Cycles64()));};
    F.Ready=true;F.Menu=F.Chart=F.Clear=F.SavePending=false;
    F.Wait=0;F.Spawn=999;F.Left=21;F.BossPending=false;F.Evade=3;F.ToastTime=0;F.LineOps.Present=false;
    if(!R.Step){
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();
        for(auto& S:F.Supplies)if(S.Actor)S.Actor->Destroy();
        F.Supplies.Reset();
        M->DisableMovement();F.Weapon->SetHiddenInGame(true,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
        BuildArena(World,8675309,1,false,false,false,false,false,false,false,1,false,false,false,-1,-1,true);
        F.Nav.Init(World);
        if(!Probe(F,R)){Fail(TEXT("assembly, visibility or swept path"));return;}
        Go(1);return;
    }
    const auto* Site=Read(World);
    if(!Site){Fail(TEXT("missing site"));return;}
    if(R.Step==1){
        if(R.Frame==int(UE_ARRAY_COUNT(Views))){
            if(FVector::DistSquared(R.Initial,Focus(World))<.02||!LocateTower(World)->On){Fail(TEXT("optical sweep"));return;}
            M->StopMovementImmediately();M->SetMovementMode(MOVE_Walking);
            F.SetActorLocation({0,0,98},false,nullptr,ETeleportType::TeleportPhysics);
            F.Weapon->SetHiddenInGame(false,true);
            PC->SetControlRotation(FRotator::ZeroRotator);
            Go(3);return;
        }
        const auto& Photo=Views[R.Frame];
        F.SetActorLocation(Photo.Eye-FVector(0,0,64),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Photo.Point-Photo.Eye).Rotation());
        Set(World,R.Frame>=10?3:R.Frame>=7?2:R.Frame>=5?1:0,R.Frame>=8?5:0,R.Frame>=10);
        Go(2);return;
    }
    if(R.Step==2){
        if(Age<.47f)return;
        const auto* Name=Views[R.Frame].Name;
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("SignalViews view %s"),Name);
        ++R.Frame;Go(1);return;
    }
    if(R.Step==3){
        // No relocations after the start. Drive round the arcade and make
        // both ascents using actual controller input and the stock capsule.
        const FVector Route[]={{-300,0,0},{-300,-2048,0},{2570,-2048,512},{3570,-2048,512},{3570,-1024,512},{4910,-1024,512},{8000,-1024,1024}};
        if(Age<.26f){Stick(0);return;}
        if(Here.Z>231.&&Here.Z<498.)R.First=true;
        if(Here.Z>719.&&Here.Z<982.)R.Second=true;
        const auto Delta=Route[R.Course]-Here;
        if(Delta.Size2D()<96.){
            Stick(0);
            if(++R.Course==int(UE_ARRAY_COUNT(Route))){
                if(!R.First||!R.Second||Here.Z<1102.){Fail(TEXT("both physical ascents"));return;}
                Go(4);
            }
            return;
        }
        PC->SetControlRotation(Delta.GetSafeNormal2D().Rotation());
        Stick(float(FMath::Clamp(Delta.Size2D()/208.,.47,1.)));return;
    }
    Stick(0);
    if(Age<.4f)return;
    if(!R.Chase){
        F.AddBot(0);
        if(F.Bots.Num()!=1){Fail(TEXT("spawn"));return;}
        auto& B=F.Bots[0];
        R.Prior=B.Prev=B.Pos=FVector(4040,-1024,512);
        B.Actor->SetActorLocation(B.At(85));
        F.Flow=0;R.Chase=true;
        PC->SetControlRotation(FRotator(-5,180,0));return;
    }
    if(F.Bots.Num()!=1){Fail(TEXT("pursuer removed"));return;}
    auto& B=F.Bots[0];
    if((B.Pos-R.Prior).Size()>174.||FMath::Abs(F.Nav.OnFloor(B.Pos).Z-B.Pos.Z)>3.){Fail(TEXT("pursuer relocation"));return;}
    R.Prior=B.Pos;
    if(B.Pos.Z>650.&&B.Pos.Z<880.)R.First=false;
    if(R.First||B.Pos.Z<1019.||FVector::Dist2D(Here,B.Pos)>350.)return;
    F.Sector();
    if(R.Last.IsValid()||Read(World)||!Focus(World).IsNearlyZero()){Fail(TEXT("cleanup"));return;}
    R.Done=true;
    UE_LOG(LogTemp,Display,TEXT("SignalViews complete PASS views=%d checks=%d ramps=5 controller=2 chase=1"),R.Frame,R.Checks);
    FPlatformMisc::RequestExit(false);
}
#endif
