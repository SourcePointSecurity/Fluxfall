#include "Undertow.h"
#include "Field.h"
#include "PolarGallery.h"
#include "StormWarden.h"
#include "TempestRoutes.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxUndertowTest,"Flux.Arena.Undertow",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxUndertowTest::RunTest(const FString& Parameters)
{
    using namespace Undertow;
    for(int Hz:{20,30,60,120})
    {
        int Hits=0;
        for(int I=0;I<Period*10.*Hz;++I)
        {
            const double T=I/double(Hz);
            const double Clear=GateLift(T,false),Other=GateLift(T,true);
            if(FMath::Abs(Clear+Other-199.)>.001||Clear<0.||Other<0.||
               (Phase(T)==EPhase::Live&&Clear<198.9))return TestTrue(TEXT("Shutter synchronization"),false);
            if(Phase(T)==EPhase::Live)++Hits;
            if(Left(T)<0.||Left(T)>Period-Charge-Surge+.001)return TestTrue(TEXT("Phase bounds"),false);
        }
        if(FMath::Abs(Hits-10.*Hz*Surge)>10.)return TestTrue(TEXT("Frame independent duty"),false);
    }
    for(int I=0;I<4;++I)
    {
        FPlan P;
        P.Id=2*I;
        const FVector D=FRotator(0,90.*I,0).Vector();
        P.Runs.Add({FVector(8000,-6000,0),D,2380.});
        auto& R=P.Runs[0];
        FVector Stop;
        if(!R.CanRide(R.At(0,0,98),D)||R.CanRide(R.Center,-D)||R.CanRide(R.At(0,159),D)||
            R.CanRide(R.At(0,0,132),D)||R.CanRide(R.Center,D*.1))
            return TestTrue(TEXT("Forward sprint gate"),false);
        if(!P.Intercept(R.At(0,0,40),R.At(0,0,40),Stop)||P.Intercept(R.At(0,-640,260),R.At(0,640,260),Stop)||
            P.Intercept(R.At(2490,-640,60),R.At(2490,640,60),Stop))
            return TestTrue(TEXT("Stationary, high, outside"),false);
        for(double S:{-1.,1.})
        {
            if(!P.Intercept(R.At(0,S*1900.,45),R.At(0,-S*1900.,190),Stop)||
               FMath::Abs(R.Local(Stop).Y-S*Spread)>.001)return TestTrue(TEXT("Swept entry"),false);
            if(!P.Intercept(R.At(S*4100.,0,50),R.At(0,0,50),Stop)||
               FMath::Abs(R.Local(Stop).X-S*R.Half)>.001)return TestTrue(TEXT("End cap"),false);
        }
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace TideCheck
{
enum class EStage { Load, Run, Gallery, Exit };
struct FTour
{
    TWeakObjectPtr<AField> Pawn;
    TWeakObjectPtr<UProceduralMeshComponent> Prior;
    int32 Id=0,Step=0,Views=0;
    float Since=0,HP=0;
    double Peak=0.,Cap=0.,Base=0.;
    EStage Stage=EStage::Load;
    bool Click=false,Arrived=false,Done=false;
};

static bool Shutters(AField& F,const Undertow::FPlan& Plan,bool Live)
{
    FCollisionQueryParams Params(NAME_None,false,&F);
    for(auto& Run:Plan.Runs)if(Run.Half>1200.)
    for(double S:{-1.,1.})
    {
        const bool Pressure=S==(Plan.Id%2?-1.:1.);
        for(double Z:{60.,170.,310.})
        {
            const bool Blocked=F.GetWorld()->LineTraceTestByChannel(Run.At(0,1450.*S,Z),
                Run.At(0,1890.*S,Z),ECC_Visibility,Params);
            if(Blocked!=(Z!=170.||Pressure!=Live))return false;
        }
    }
    return true;
}

static bool Audit(AField& F,FTour& R)
{
    auto* World=F.GetWorld();
    auto* Machine=FluxTides(World);
    if(!Machine||Machine->Plan.Id!=R.Id||Machine->Plan.Runs.Num()!=3||
       Machine->Plan.Doors.Num()!=2||Machine->Meshes!=7||Machine->Sections>60||
       Machine->Triangles<14000||Machine->Triangles>40000||!Machine->Glow.IsValid()||
       !Machine->Chase.IsValid()||Machine->Chase->GetInstanceCount()!=144)return false;
    for(int K=0;K<2;++K)
    {
        for(auto* Object:{Machine->Core[K].Get(),Machine->Rotor[K].Get()})
            if(!Object||!Object->IsRegistered()||Object->IsCollisionEnabled()||
                Object->GetNumSections()<1||!Object->GetMaterial(0))return false;
        if(FVector::Dist(Machine->Rotor[K]->GetComponentLocation(),Machine->Plan.Stand+FVector(0,0,380))>.001)
            return false;
    }
    if(!Shutters(F,Machine->Plan,false))return false;
    R.Prior=Machine->Rotor[0];
    auto* Owner=R.Prior->GetOwner();
    TInlineComponentArray<UInstancedStaticMeshComponent*> Batches(Owner);
    int32 Count=0,Caches=0;
    for(auto* M:Batches)Count+=M->GetInstanceCount();
    for(auto& Drop:F.Supplies)Caches+=int(Drop.Type==4);
    UE_LOG(LogTemp,Display,TEXT("FluxUndertow scene plan=%d sector=%d components=%d faces=%d sections=%d batches=%d instances=%d caches=%d"),
        R.Id+44,F.P->Wave,Machine->Meshes,Machine->Triangles,Machine->Sections,Batches.Num(),Count,Caches);
    if(Caches!=6||Batches.Num()>145||Count>24000)return false;

    auto* Capsule=F.GetCapsuleComponent();
    const float Radius=Capsule->GetScaledCapsuleRadius(),Height=Capsule->GetScaledCapsuleHalfHeight();
    FCollisionQueryParams Params(NAME_None,false,&F);
    auto Through=[&](FVector A,FVector B)
    {
        const FVector Up(0,0,Height+5.);
        if(!World->SweepTestByChannel(A+Up,B+Up,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Radius,Height),Params))return true;
        UE_LOG(LogTemp,Warning,TEXT("FluxUndertow blocked path %s to %s"),*A.ToString(),*B.ToString());
        return false;
    };
    auto Solid=[&](FVector A,FVector B)
    {
        return World->LineTraceTestByChannel(A,B,ECC_Visibility,Params);
    };
    const auto Sites=FluxObjectiveSites(World);
    if(Sites.Num()!=5)return false;
    for(int I=0;I<5;++I)
    {
        const auto Route=TempestRoutes::Pick(Sites,F.LayoutSeed,I);
        if(!Route.Valid()||Route.Alternate<0||Route.Seconds<20.f||Route.Seconds>105.f)return false;
        for(int K=0;K<4;++K)
            if(!Through(Sites[I],Sites[I]+FRotator(0,K*90.,0).Vector()*462.))return false;
    }
    for(const auto& Run:Machine->Plan.Runs)
    {
        for(double Y:{-156.,0.,156.})
            if(!Through(Run.At(-Run.Half,Y),Run.At(Run.Half,Y)))return false;
        for(double X=-Run.Half;X<=Run.Half;X+=110.)
        {
            FHitResult Floor;
            if(!F.Nav.Walkable(Run.At(X,0))||
               !World->LineTraceSingleByChannel(Floor,Run.At(X,0,77),Run.At(X,0,-55),ECC_Visibility,Params)||
               FMath::Abs(Floor.ImpactPoint.Z)>.6)return false;
        }
        if(Run.Half<1200.)continue;
        for(double Slot:{-95.,0.,95.})
        {
            if(!Through(Run.At(-2925.,Slot),Run.At(2925.,Slot)))return false;
            for(double S:{-1.,1.})
                if(!Through(Run.At(1700.*S+Slot,-1910.),Run.At(1700.*S+Slot,1910.)))return false;
        }
        // Bullet channels over sills and below lintels. Probe through the
        // shell from both sides of each true cutout, including roof seams.
        for(double S:{-1.,1.})
        {
            if(!Solid(Run.At(S*2600.,0,362),Run.At(S*2920.,0,362)))return false;
            for(double K:{-1.,1.})
            {
                if(!Solid(Run.At(K*2520.,S*1540.,575),Run.At(K*2940.,S*1960.,575))||
                   !Solid(Run.At(K*2630.,S*1530.,610),Run.At(K*2630.,S*1530.,1390.))||
                   !Solid(Run.At(K*1040.,S*455.,72.),Run.At(K*1040.,S*980.,72.)))return false;
            }
        }
    }
    return true;
}

static void ClearOpponents(AField& F)
{
    for(auto& Enemy:F.Bots)
    {
        StormWarden::Silence(Enemy);
        if(Enemy.Actor)Enemy.Actor->Destroy();
    }
    F.Bots.Reset();F.Spawn=999;F.Left=20;F.BossPending=false;F.Anomaly=0;F.ToastTime=0;
}
}
#endif

void FluxUndertowTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    using E=TideCheck::EStage;
    static TideCheck::FTour R;
    if(R.Pawn.Get()!=&F||Previous<=0){R=TideCheck::FTour{};R.Pawn=&F;}
    if(R.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* Move=F.GetCharacterMovement();
    auto* World=F.GetWorld();
    auto Finish=[&](const TCHAR* Why)
    {
        R.Done=true;
        if(Why||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("FluxUndertow complete FAIL district=%d phase=%d step=%d at=%.3f pos=%s reason=%s"),
                44+R.Id,int(R.Stage),R.Step,F.Clock,*F.GetActorLocation().ToString(),Why?Why:TEXT("prior failure"));
        }
        else UE_LOG(LogTemp,Display,TEXT("FluxUndertow complete PASS plans=8 halls=16 doors=96 sprints=8 absorbed=32 controls=8 interrupts=8 views=%d"),R.Views);
        FPlatformMisc::RequestExit(false);
    };
    if(!World||!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||!F.P||F.Seed!=757||F.P->CampaignSeed!=757||
        !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Finish(TEXT("only disposable offscreen test profile"));return;}
    if(F.Clock<.14f)return;
    if(F.Clock>110||F.Clock-R.Since>14){Finish(TEXT("timeout"));return;}
    if(FScreenshotRequest::IsScreenshotRequested())return;
    F.Ready=true;F.SavePending=false;
    auto Go=[&](E To){R.Stage=To;R.Since=F.Clock;R.Step=0;};
    auto Capture=[&](const TCHAR* Suffix)
    {
        const FString Name=FString::Printf(TEXT("Undertow%d%s"),R.Id+44,Suffix);
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        ++R.Views;
        UE_LOG(LogTemp,Display,TEXT("FluxUndertow view %s"),*Name);
    };
    auto Visible=[&](bool Play)
    {
        F.Weapon->SetHiddenInGame(!Play,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=Play;
    };
    if(R.Stage==E::Exit)
    {
        F.P->CacheWave=0;F.P->Wave=1;F.Sector();
        if(FluxTides(World)||R.Views!=40||(R.Prior.IsValid()&&R.Prior->IsRegistered()))
        {Finish(TEXT("cleanup or view count"));return;}
        Finish(nullptr);return;
    }
    if(R.Stage==E::Load)
    {
        constexpr int Waves[]={17,6,13,104,118,97,48,37};
        const int N=Waves[R.Id];
        F.P->Wave=F.P->CacheWave=F.P->DistrictWave=F.P->HighlineWave=F.P->DriftWave=F.P->RelayfallWave=N;
        F.P->UndertowWave=0;F.P->CacheMask=5;
        F.Sector();
        if(FluxTides(World)||F.P->CacheMask!=5||F.P->UndertowWave||
           F.District!=FluxDistrictName(F.LayoutSeed,false,false,false,false,true)||
           (R.Prior.IsValid()&&R.Prior->IsRegistered()))
        {Finish(TEXT("pre-Undertow selection, cache or cleanup"));return;}
        F.P->Wave=PolarGallery::Sector(F.Seed,44+R.Id);
        F.P->CacheWave=0;F.Sector();
        const FString Name=F.District;
        if(!FluxTides(World)||F.P->CacheMask!=0||F.P->WhitecapWave!=F.P->Wave)
        {Finish(TEXT("new campaign roll"));return;}
        F.P->CacheMask=5;F.Sector();
        if(F.District!=Name||F.P->CacheMask!=5||!TideCheck::Audit(F,R))
        {Finish(TEXT("redeploy, contents, geometry or route"));return;}
        TideCheck::ClearOpponents(F);
        Move->StopMovementImmediately();Move->GravityScale=1;Move->SetMovementMode(MOVE_Falling);
        Visible(true);PC->SetControlRotation(FRotator(-6,0,0));
        R.Peak=R.Base=R.Cap=0.;R.Click=R.Arrived=false;
        Go(E::Run);return;
    }

    auto* Gear=FluxTides(World);
    if(!Gear||!R.Prior.IsValid()||Gear->Plan.Id!=R.Id){Finish(TEXT("missing arena state"));return;}
    if(R.Stage==E::Run)
    {
        const FVector Here=F.GetActorLocation();
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        const double T=Gear->Time;
        if(R.Step==0&&T>.33)
        {
            // Full damage pipeline in a charge phase. No movement yet.
            F.Shield=0;R.HP=F.HP;
            F.Bolt(Here+FVector(247,0,0),Here,1024,.6f);
            ++R.Step;
        }
        if(R.Step==1&&T>.76)
        {
            if(F.HP>=R.HP||Gear->Blocked||!F.Bolts.IsEmpty())
            {Finish(TEXT("charge should not intercept"));return;}
            F.HP=F.P->MaxHP();
            Capture(TEXT("Charge"));++R.Step;
        }
        if(R.Step<2)return;
        const bool Press=T>.90&&!R.Arrived&&Here.X<2130.;
        if(Press!=R.Click)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftThumbstick,
                Press?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
            R.Click=Press;
        }
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftY,Press?1.f:0.f,
            F.Clock-Previous,1,FPlatformTime::Cycles64()));
        if(R.Step==2)
        {
            R.Peak=FMath::Max(R.Peak,Move->Velocity.Size2D());
            if(Gear->Riding)R.Cap=FMath::Max(R.Cap,double(Move->MaxWalkSpeed));
            else if(Here.X<860.)R.Base=FMath::Max(R.Base,double(Move->MaxWalkSpeed));
            if(Here.X<2130.)return;
            R.Arrived=true;Move->StopMovementImmediately();
            if(!Move->IsMovingOnGround()||Gear->State!=Undertow::EPhase::Live||Gear->Catches!=1||
                R.Base<950.||R.Cap<R.Base*1.54||R.Peak<R.Base*1.13||Gear->Plan.Lane(Here)!=0)
            {Finish(TEXT("gamepad sprint direction, speed or pressure clock"));return;}
            // Cross the boundary from both sides, and start two bolts
            // already in the field. End at the actual capsule.
            R.HP=F.HP;
            for(int K=0;K<4;++K)F.Bolt(Here+FRotator(0,90.*K,0).Vector()*349.,Here,1320,2.f);
            F.AddBot(0);
            if(F.Bots.Num()!=1){Finish(TEXT("stun setup"));return;}
            auto& Enemy=F.Bots[0];
            Enemy.Pos=Enemy.Prev=FVector(1560,0,0);Enemy.Attack=30.f;
            Enemy.Actor->SetActorLocation(Enemy.At(85));
            R.Since=F.Clock;++R.Step;return;
        }
        if(R.Step==3&&F.Clock-R.Since>.40f)
        {
            if(!TideCheck::Shutters(F,Gear->Plan,true)){Finish(TEXT("firing bay pressure transfer"));return;}
            if(Gear->Blocked!=4||F.HP<R.HP-.01f||!F.Bolts.IsEmpty()||Gear->Stuns!=1||
               F.Bots.Num()!=1||F.Bots[0].Stun<=0||Gear->Riding||Move->MaxWalkSpeed>=R.Base||
               Gear->Angle==0.||Gear->Chase->GetInstanceCount()!=144)
            {Finish(TEXT("live absorption, stagger or released sprint"));return;}
            UE_LOG(LogTemp,Display,TEXT("FluxUndertow run plan=%d base=%.1f cap=%.1f peak=%.1f intercepted=%d stagger=%d"),
                R.Id+44,R.Base,R.Cap,R.Peak,Gear->Blocked,Gear->Stuns);
            TideCheck::ClearOpponents(F);
            Move->StopMovementImmediately();Move->DisableMovement();
            Visible(false);Go(E::Gallery);
        }
        return;
    }
    // Gallery teleports are isolated from the completed controller test.
    // Capture each main chamber with the real rotor, arrow lights and LOD.
    const auto& Door=Gear->Plan.Doors[0];
    const FRotator Axis(0,Door.Yaw,0);
    const FVector Center=Door.At-Axis.Vector()*2779.5;
    const FVector Shrine=Gear->Plan.Stand;
    const FVector Forward=FRotator(0,Gear->Plan.Yaw,0).Vector();
    const FVector Side=Axis.Vector();
    auto Point=[&](FVector Eye,FVector Aim)
    {
        F.SetActorLocation(Eye-FVector(0,0,68),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Aim-Eye).Rotation());
        R.Since=F.Clock;++R.Step;
    };
    if(R.Step%2==0)
    {
        switch(R.Step)
        {
            case 0:Point(Center+Side*1925.+FVector(0,0,214),Center-Side*617.+FVector(0,0,317));break;
            case 2:Point(Shrine+Forward*1082.+Side*(R.Id%2?371.:-371.)+FVector(0,0,84),Shrine+FVector(0,0,280));break;
            case 4:Point(Door.At+Axis.RotateVector({-750.,802.,236.}),Door.At+Axis.RotateVector({-70.,1006.,320.}));break;
            case 6:
            {
                const double Dx=Center.X>=0.?-1.:1.,Dy=Center.Y>=0.?-1.:1.;
                Point(Center+FVector(Dx*4030.,Dy*3710.,3200.),Center+FVector(0,0,666.));break;
            }
            default:Finish(TEXT("invalid gallery state"));break;
        }
        return;
    }
    if(F.Clock-R.Since<.38f)return;
    const bool Near=R.Step!=7;
    if(Gear->Far==Near||R.Prior->IsVisible()!=Near||Gear->Rotor[1]->IsVisible()==Near)
    {Finish(TEXT("detail transition"));return;}
    const TCHAR* Names[]={TEXT("Lane"),TEXT("Drive"),TEXT("Relief"),TEXT("Roof")};
    Capture(Names[R.Step/2]);
    if(++R.Step==8)
    {
        Visible(true);
        Move->SetMovementMode(MOVE_Falling);
        Go(++R.Id<8?E::Load:E::Exit);
    }
#endif
}
