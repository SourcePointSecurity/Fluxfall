#include "Field.h"
#include "PolarGallery.h"
#include "SkystepCorridors.h"
#include "RelayTransit.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "TempestRoutes.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTransitTest,"Flux.Arena.Relayfall",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxTransitTest::RunTest(const FString& Parameters)
{
    using namespace RelayTransit;
    for(int Id=0;Id<4;++Id)for(int Sign:{-1,1})
    {
        FLine Line{Id,Sign};
        if(FVector::Dist(Line.Point(0),Line.Point(Line.Length()))>.001)
            return TestTrue(TEXT("Closed track"),false);
        for(int I=0;I<2;++I)
        {
            const FVector C=FLine::Station(I);
            const double At=FirstArrival+Line.Period()*.5*I;
            if(FVector::Dist2D(C,Line.Car(At).GetLocation())>.01||
               !FTraffic::Within(C+FVector(0,Radius,99),I)||
               FTraffic::Within(C+FVector(Radius+1,0,99),I))
                return TestTrue(TEXT("Station alignment and shoulder"),false);
            for(int Hz:{20,30,60,120})
            {
                int Ticks=0;
                for(int J=0;J<Line.Period()*Hz;++J)
                    if(Line.Phase(double(J)/Hz,I)<Duration)++Ticks;
                if(FMath::Abs(Ticks-double(Hz)*Duration)>1.01)
                    return TestTrue(TEXT("Frame-rate independent activation"),false);
            }
        }
        for(int J=0;J<1200;++J)
        {
            const double T=J*Line.Period()/1200.;
            const auto Engine=Line.Car(T);
            const auto Next=Line.Car(T+.016);
            const FVector P=Engine.GetLocation();
            if(P.ContainsNaN()||P.Z<970.||P.GetAbs().GetMax()>8950.||
               FVector::Dist(P,Next.GetLocation())>75.||FVector::Dist(P,Next.GetLocation())<10.||
               (Engine.GetRotation().GetForwardVector()|Next.GetRotation().GetForwardVector())<.996)
                return TestTrue(TEXT("Continuous bounded vehicle motion"),false);
        }
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace RelayQa
{
enum class EPhase { Load, Travel, Far, Turn, Inside, Finish };
struct FCircuit
{
    TWeakObjectPtr<AField> Pawn;
    TWeakObjectPtr<UProceduralMeshComponent> PriorCab;
    EPhase Phase=EPhase::Load;
    int Id=0,Shots=0,Step=0,InitialLevel=1;
    float Since=0,HP=0;
    bool Done=false,Reached=false;
    FVector Room{},Cab{};
};

static bool Survey(AField& F,FCircuit& Run)
{
    auto Broken=[&](int Where){
        UE_LOG(LogTemp,Error,TEXT("Relayfall survey line=%d district=%d wave=%d layoutSeed=%d"),Where,Run.Id+40,F.P->Wave,F.LayoutSeed);
        return false;
    };
    auto* World=F.GetWorld();
    const auto* Line=FluxTraffic(World);
    if(!Line||Line->Route.Id!=Run.Id||!Line->Loaded||!FluxPlates(World).IsEmpty())return Broken(__LINE__);
    const int Cars=Run.Id==2?1:Run.Id==0?3:2;
    if(Cars!=Line->CarCount)return Broken(__LINE__);
    int Sections=0,Triangles=0;
    for(int I=0;I<Cars;++I)
    {
        auto* C=Line->Cars[I].Get();
        if(!C||!C->IsVisible()||!C->IsRegistered()||C->IsCollisionEnabled()||C->GetNumSections()<3)return Broken(__LINE__);
        for(int S=0;S<C->GetNumSections();++S)
        {
            const auto* Part=C->GetProcMeshSection(S);
            if(!C->GetMaterial(S)||!Part||!Part->bSectionVisible)return Broken(__LINE__);
            ++Sections;Triangles+=Part->ProcIndexBuffer.Num()/3;
        }
    }
    auto* Yard=Line->Cars[0]->GetOwner();
    TInlineComponentArray<UProceduralMeshComponent*> Props(Yard);
    TInlineComponentArray<UInstancedStaticMeshComponent*> Batches(Yard);
    int Kiosks=0,Instances=0;
    for(auto* C:Props)
        if(C->ComponentHasTag(TEXT("RelayKiosk"))&&!C->IsCollisionEnabled())Kiosks+=C->GetNumSections();
    // A vehicle can follow the correct spline even if no rails were submitted.
    // Inspect the visible twin rails and the alignment of their centers on every chord.
    int Rails=0;
    TSet<int32> Matches;
    constexpr int32 Chords=136;
    const double Stride=Line->Route.Length()/Chords;
    for(auto* C:Batches)
    {
        Instances+=C->GetInstanceCount();
        if(!C->IsRegistered()||!C->IsVisible()||C->IsCollisionEnabled()||!C->GetStaticMesh())continue;
        for(int32 K=0;K<C->GetInstanceCount();++K)
        {
            FTransform T;
            if(!C->GetInstanceTransform(K,T,true))return Broken(__LINE__);
            const FVector S=T.GetScale3D();
            if(FMath::Abs(S.Y-.44)>.0001||FMath::Abs(S.Z-.38)>.0001||T.GetLocation().Z<950.)continue;
            for(int32 J=0;J<Chords;++J)
            for(int Side:{-1,1})
            {
                const double U=Stride*J,V=U+Stride;
                const FVector A=Line->Route.Point(U)+Line->Route.Right(U)*(Side*130.);
                const FVector B=Line->Route.Point(V)+Line->Route.Right(V)*(Side*130.);
                const FVector Center=(A+B)*.5-FVector(0,0,19.);
                if(FVector::Dist(T.GetLocation(),Center)>.12)continue;
                if((T.GetRotation().GetForwardVector()|(B-A).GetSafeNormal())<.9999)return Broken(__LINE__);
                Matches.Add(J*2+(Side>0?1:0));++Rails;
            }
        }
    }
    const int32 Expected=Run.Id==2?0:2*Chords;
    UE_LOG(LogTemp,Display,TEXT("Relayfall rails=%d distinct=%d expected=%d"),Rails,Matches.Num(),Expected);
    if(Rails!=Expected||Matches.Num()!=Expected)return Broken(__LINE__);
    const bool Lite=FParse::Param(FCommandLine::Get(),TEXT("LiteTransit"));
    const int VehicleFaces=(Lite?1648:6040)+(Cars-1)*(Lite?904:3112)+(Run.Id==2?3896:0);
    const int VehicleSections=(Lite?8:9)+(Cars-1)*(Lite?7:9)+(Run.Id==2?6:0);
    UE_LOG(LogTemp,Display,TEXT("Relayfall vehicle kiosk=%d faces=%d/%d sections=%d/%d batches=%d instances=%d"),
        Kiosks,Triangles,VehicleFaces,Sections,VehicleSections,Batches.Num(),Instances);
    if(Kiosks!=(Lite?8:9)||Triangles!=VehicleFaces||Sections!=VehicleSections||Batches.Num()>130||Instances>22000)return Broken(__LINE__);
    int Halls=0,Caches=0;
    FCollisionQueryParams Params(NAME_None,false,&F);
    auto Path=[&](FVector A,FVector B)
    {
        const FVector Raise(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+5.);
        FHitResult Obstruction;
        if(!World->SweepSingleByChannel(Obstruction,A+Raise,B+Raise,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(F.GetCapsuleComponent()->GetScaledCapsuleRadius(),float(Raise.Z-5.)),Params))return true;
        UE_LOG(LogTemp,Error,TEXT("Relayfall path %s to %s blocked by %s / %s at %s"),
            *A.ToString(),*B.ToString(),*GetNameSafe(Obstruction.GetActor()),*GetNameSafe(Obstruction.GetComponent()),*Obstruction.ImpactPoint.ToString());
        return false;
    };
    for(auto& I:F.Supplies)Caches+=int(I.Type==4);
    for(auto& R:FluxMap(World))
        if(R.Kind==2&&R.Half.X>1700.)
        {
            ++Halls;Run.Room=R.Center;
            if(!Path(R.Center-FVector(1890,0,0),R.Center+FVector(1890,0,0))||
               !Path(R.Center-FVector(0,885,0),R.Center+FVector(0,885,0)))return Broken(__LINE__);
        }
    UE_LOG(LogTemp,Display,TEXT("Relayfall structures halls=%d caches=%d spans=%d"),Halls,Caches,F.Nav.Spans.Num());
    if(!Halls||Caches!=6||(Run.Id==2&&F.Nav.Spans.Num()!=4))return Broken(__LINE__);
    for(int I=0;I<2;++I)
    {
        const FVector At=RelayTransit::FLine::Station(I);
        if(!Line->Stops[I].Label.IsValid()||!Line->Stops[I].Wake.IsValid()||
           !Path(At-FVector(930,0,0),At+FVector(930,0,0))||
           !Path(At-FVector(0,890,0),At+FVector(0,890,0)))return Broken(__LINE__);
        if(!World->LineTraceTestByChannel(At+FVector(I?-665.:665.,257,105),
                At+FVector(I?-665.:665.,628,105),ECC_Visibility,Params))return Broken(__LINE__);
    }
    // Reject the exact crossing obstruction formerly dealt by campaign
    // 757 at sector 265, independently of future changes to the shuffle.
    for(int I=0;I<2;++I){
        Skystep::FFlight Blocker;
        Blocker.Foot=RelayTransit::FLine::Station(I)+FVector(-140.,0.,0.);
        Blocker.Direction=FVector::RightVector;
        Blocker.Steps=3;
        if(Skystep::KeepsLanes(F,Blocker))return Broken(__LINE__);
    }
    for(const auto& Built:F.SkySteps.Routes)
        if(!Skystep::KeepsLanes(F,Built))return Broken(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("Relayfall clear pads district=%d flights=%d portals=2"),40+Run.Id,F.SkySteps.Routes.Num());
    const auto Sites=FluxObjectiveSites(World);
    if(Sites.Num()!=5)return Broken(__LINE__);
    for(int I=0;I<5;++I)
    {
        auto R=TempestRoutes::Pick(Sites,F.LayoutSeed,I);
        if(!R.Valid()||R.Alternate<0||R.Seconds<20||R.Seconds>105)return Broken(__LINE__);
    }
    Run.PriorCab=Line->Cars[0];Run.Cab=Run.PriorCab->GetComponentLocation();
    UE_LOG(LogTemp,Display,TEXT("Relayfall scene district=%d wave=%d cars=%d faces=%d sections=%d stopSections=%d halls=%d caches=%d batches=%d instances=%d"),
        Run.Id+40,F.P->Wave,Cars,Triangles,Sections,Kiosks,Halls,Caches,Batches.Num(),Instances);
    return true;
}
}
#endif

void FluxRelayfallTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using Phase=RelayQa::EPhase;
    static RelayQa::FCircuit R;
    if(R.Pawn.Get()!=&F||Previous<=0){R=RelayQa::FCircuit{};R.Pawn=&F;}
    if(R.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* W=F.GetWorld();
    auto* Move=F.GetCharacterMovement();
    auto Stop=[&](const TCHAR* Reason)
    {
        R.Done=true;
        if(Reason||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Relayfall complete FAIL line=%d phase=%d step=%d t=%.2f player=%s reason=%s sector=%d operatorLevel=%d hp=%.3f"),
                R.Id,int(R.Phase),R.Step,F.Clock,*F.GetActorLocation().ToString(),Reason?Reason:TEXT("prior failure"),
                F.P?F.P->Wave:0,F.P?F.P->Level:0,F.HP);
        }
        else UE_LOG(LogTemp,Display,TEXT("Relayfall complete PASS views=%d lines=4 bolts=16 bypass=4"),R.Shots);
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!F.P||!F.TrialMode||!F.Test||F.Practice||F.Seed!=757||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Stop(TEXT("disposable offscreen profile required"));return;}
    if(F.Clock<.14f)return;
    if(F.Clock>65||F.Clock-R.Since>15){Stop(TEXT("timeout"));return;}
    bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Capture=[&](const TCHAR* Suffix)
    {
        const FString Name=FString::Printf(TEXT("%s%d%s"),FParse::Param(FCommandLine::Get(),TEXT("LiteTransit"))?TEXT("Lite"):TEXT("Relay"),40+R.Id,Suffix);
        if(Gallery)
        {
            if(FScreenshotRequest::IsScreenshotRequested()){Stop(TEXT("screenshot overlap"));return;}
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        }
        ++R.Shots;
        UE_LOG(LogTemp,Display,TEXT("Relayfall view %s"),*Name);
    };
    auto Go=[&](Phase State){R.Phase=State;R.Since=F.Clock;R.Step=0;};
    auto Hide=[&](bool State)
    {
        F.Weapon->SetHiddenInGame(State,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=!State;
    };
    auto Place=[&](FVector Eye,FVector Target)
    {
        F.SetActorLocation(Eye-FVector(0,0,68),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Target-Eye).Rotation());
    };
    F.Ready=true;F.SavePending=false;
    if(R.Phase==Phase::Finish)
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        F.P->Level=R.InitialLevel;F.P->CacheWave=0;F.P->Wave=1;F.Sector();
        if(FluxTraffic(W)||(R.PriorCab.IsValid()&&R.PriorCab->IsRegistered())||R.Shots!=20)
        {Stop(TEXT("scene replacement or missing views"));return;}
        Stop(nullptr);return;
    }
    if(R.Phase==Phase::Load)
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        constexpr int Wave[]={4,15,11,25};
        const int N=Wave[R.Id];
        // Simulate an existing, partly looted Drift sector. All old cache bits
        // and its selector must survive a redeployment before the new roll.
        if(R.Id==0)R.InitialLevel=F.P->Level;
        F.P->Level=R.InitialLevel;
        F.P->Wave=F.P->CacheWave=F.P->DistrictWave=F.P->HighlineWave=F.P->DriftWave=N;
        F.P->RelayfallWave=0;F.P->CacheMask=5;
        F.Sector();
        if(FluxTraffic(W)||F.P->CacheMask!=5||F.P->RelayfallWave||
            F.District!=FluxDistrictName(F.LayoutSeed,false,false,false,true)||
            (R.PriorCab.IsValid()&&R.PriorCab->IsRegistered()))
        {Stop(TEXT("old save selector, cache or stale train"));return;}
        F.P->Wave=PolarGallery::Sector(F.Seed,40+R.Id);
        if(F.P->Wave<1){Stop(TEXT("transit district missing from deck"));return;}
        // The expanded deck can place a station hundreds of sectors in.
        // Scale only this disposable operator. Sector() supplies normal HP,
        // and every damage probe still uses the actual sector and attack.
        F.P->Level=FMath::Clamp(F.P->Wave,1,100000000);
        F.P->CacheWave=0;F.Sector();
        const FString District=F.District;
        if(!FluxTraffic(W)||F.P->WhitecapWave!=F.P->Wave||F.P->CacheMask!=0)
        {Stop(TEXT("new sector did not select transit"));return;}
        F.P->CacheMask=5;F.Sector();
        if(District!=F.District||F.P->CacheMask!=5||!RelayQa::Survey(F,R))
        {Stop(TEXT("redeploy, vehicle kit, collision, station or route check"));return;}
        UE_LOG(LogTemp,Display,TEXT("Relayfall operator district=%d sector=%d operatorLevel=%d hp=%.3f"),
            40+R.Id,F.P->Wave,F.P->Level,F.HP);
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();F.Spawn=999;F.BossPending=false;F.Left=1;F.Anomaly=0;F.ToastTime=0;
        Move->StopMovementImmediately();Move->GravityScale=1;Move->SetMovementMode(MOVE_Falling);
        Hide(false);
        PC->SetControlRotation(FRotator(7,0,0));R.Reached=false;
        Go(Phase::Travel);return;
    }
    const auto* T=FluxTraffic(W);
    if(!T||!R.PriorCab.IsValid()){Stop(TEXT("missing route state"));return;}
    if(F.Dead||F.Clear||F.Wait>0.f||F.HP<=0){Stop(TEXT("unexpected end during traffic checks"));return;}
    const double Now=T->Elapsed;
    const float Age=F.Clock-R.Since;
    const int Dir=T->Route.Sign;
    const FVector Here=F.GetActorLocation();
    if(R.Phase==Phase::Travel)
    {
        // Normal gamepad movement all the way from insertion to the field.
        if(!R.Reached&&Here.X>=3800.){R.Reached=true;Move->StopMovementImmediately();}
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftY,
            R.Reached?0.f:1.f,F.Clock-Previous,1,FPlatformTime::Cycles64()));
        if(R.Step==0&&Now>1.5){Capture(TEXT("Approach"));++R.Step;}
        if(R.Step==1&&Now>3.)
        {
            if(Here.X<1180.||T->Open(0)){Stop(TEXT("movement or warning clock"));return;}
            F.Bolt(Here+FVector(194,0,0),Here,860,3);R.HP=F.HP;++R.Step;
        }
        if(R.Step==2&&Now>3.7)
        {
            if(F.HP>=R.HP||T->Stops[0].Hits!=0){Stop(TEXT("unprotected ingress"));return;}
            F.HP=F.P->MaxHP();
            PC->SetControlRotation(FRotator(-13,0,0));++R.Step;
        }
        if(R.Step==3&&Now>6.77)
        {
            if(!R.Reached||!Move->IsMovingOnGround()||!T->Open(0)||T->Open(1)||!T->Within(Here,0)||
               !T->Stops[0].Wake->IsVisible()||FVector::Dist(R.Cab,R.PriorCab->GetComponentLocation())<3500.)
            {Stop(TEXT("field timing, walk or movement"));return;}
            R.HP=F.HP;
            for(int K=0;K<4;++K)F.Bolt(Here+FRotator(0,K*90.,0).Vector()*217.,Here,1100,4);
            ++R.Step;
        }
        if(R.Step==4&&Now>7.08)
        {
            if(T->Stops[0].Hits!=4||!F.Bolts.IsEmpty()||F.HP<R.HP)
            {Stop(TEXT("four live bolt interceptions"));return;}
            Capture(TEXT("Shield"));++R.Step;
        }
        if(R.Step==5&&Now>7.32)
        {
            R.HP=F.HP;F.Zone(Here,202,4,.38f);++R.Step;
        }
        if(R.Step==6&&Now>8.04)
        {
            if(!T->Open(0)||F.HP>=R.HP||T->Stops[0].Hits!=4)
            {Stop(TEXT("ground strike must bypass shelter"));return;}
            // Measure the post-expiry bolt independently of the ground strike.
            UE_LOG(LogTemp,Display,TEXT("Relayfall ground wave=%d loss=%.3f remaining=%.3f"),F.P->Wave,R.HP-F.HP,F.HP);
            F.HP=F.P->MaxHP();
            ++R.Step;
        }
        if(R.Step==7&&Now>8.91)
        {
            if(T->Open(0)||T->Stops[0].Wake->IsVisible()){Stop(TEXT("field expiry"));return;}
            F.Bolt(Here+FVector(221,0,0),Here,910,5);R.HP=F.HP;++R.Step;
        }
        if(R.Step==8&&Now>9.39)
        {
            if(F.HP>=R.HP||T->Stops[0].Hits!=4){Stop(TEXT("bolt damage after expiry"));return;}
            UE_LOG(LogTemp,Display,TEXT("Relayfall expired wave=%d loss=%.3f remaining=%.3f"),F.P->Wave,R.HP-F.HP,F.HP);
            Hide(true);Move->StopMovementImmediately();Move->DisableMovement();
            // Only the gallery skips to a selected phase. Its route and poses
            // are still advanced through the arena's real update function.
            const double Arrive=RelayTransit::FirstArrival+T->Route.Period()*.5;
            TickArena(W,float(Arrive-.72-T->Elapsed));
            const FVector P=T->Route.Car(Arrive).GetLocation();
            const FVector Offset=R.Id==1?FVector(3260,-Dir*1840.,623):FVector(3180,-Dir*1410.,704);
            Place(P+Offset,P+FVector(0,0,R.Id==2?658:147));
            Go(Phase::Far);
        }
        return;
    }
    if(R.Phase==Phase::Far&&Age>.70f)
    {
        if(!T->Open(1)||T->Open(0)||FVector::Dist2D(R.PriorCab->GetComponentLocation(),T->Route.Station(1))>214.)
        {Stop(TEXT("second station arrival"));return;}
        Capture(TEXT("Station"));Go(Phase::Turn);
    }
    else if(R.Phase==Phase::Turn&&R.Step==0&&Age>.23f)
    {
        const double TurnAt=RelayTransit::FirstArrival+T->Route.Period()*.695;
        TickArena(W,float(TurnAt-.65-T->Elapsed));
        const FVector P=T->Route.Car(TurnAt).GetLocation();
        const FVector Offset(2570.,Dir*1950.,R.Id==2?1090:663);
        Place(P+Offset,P+FVector(0,0,R.Id==2?668:161));
        R.Step=1;R.Since=F.Clock;
    }
    else if(R.Phase==Phase::Turn&&R.Step==1&&Age>.64f)
    {
        Capture(TEXT("Turn"));Go(Phase::Inside);
    }
    else if(R.Phase==Phase::Inside&&R.Step==0&&Age>.25f)
    {
        Place(R.Room+FVector(-1433,-78,152),R.Room+FVector(137,98,258));
        R.Step=1;R.Since=F.Clock;
    }
    else if(R.Phase==Phase::Inside&&R.Step==1&&Age>.64f)
    {
        Capture(TEXT("Inside"));
        UE_LOG(LogTemp,Display,TEXT("Relayfall OK district=%d crossed=%d bypass=1 intercepted=%d"),
            40+R.Id,int(R.Reached),T->Stops[0].Hits);
        if(++R.Id==4)Go(Phase::Finish);else Go(Phase::Load);
    }
#endif
}
