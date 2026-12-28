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
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCisternTest,"Flux.Arena.Cistern",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxCisternTest::RunTest(const FString&)
{
    for(uint32 Seed=0;Seed<256;++Seed)
    {
        const uint32 Base=Seed*2654435761u;
        int Previous=-1,Old=0;
        for(int Deck=0;Deck<8;++Deck)
        {
            bool Seen[Waterway::Count]={};
            int LastRegion=-1;
            for(int Slot=1;Slot<=Waterway::Count;++Slot)
            {
                const int Wave=Deck*Waterway::Count+Slot;
                const int Card=Waterway::Card(Base+uint32(Wave)*7919u,Wave);
                if(Card<0||Card>=Waterway::Count||Card==Previous||Seen[Card])
                    return TestTrue(TEXT("Unique 138-card order"),false);
                if(Card<Waterway::First)
                {
                    ++Old;
                    if(Card!=Skyvault::Card(Base+uint32(Old)*7919u,Old))
                        return TestTrue(TEXT("Historical 128-card subsequence"),false);
                }
                else
                {
                    const int Region=(Card-Waterway::First)/5;
                    if(Region==LastRegion||Previous>=Waterway::First||Slot<3)
                        return TestTrue(TEXT("Alternating chambers with spacing"),false);
                    LastRegion=Region;
                }
                Previous=Card;
                Seen[Card]=true;
            }
        }
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
namespace FlowTrial
{
struct FRun
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<AActor> Prior;
    int Step=0,Id=0,Views=0,Pads=0,Ramps=0;
    float Since=0;
    bool Done=false,Mid=false,Chase=false;
    FVector Last{},Start{};
};
static bool Probe(AField& F,const FCistern& C,FRun& R)
{
    auto* World=F.GetWorld();
    const auto* Capsule=F.GetCapsuleComponent();
    const double Half=Capsule->GetScaledCapsuleHalfHeight();
    const auto Volume=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius()+4,float(Half));
    const FCollisionQueryParams Ignore(NAME_None,false,&F);
    auto Open=[&](FVector A,FVector B)
    {
        const FVector H(0,0,Half+8.);
        return !World->SweepTestByChannel(A+H,B+H,FQuat::Identity,ECC_Pawn,Volume,Ignore);
    };
    auto Face=[&](FVector P,double Height)
    {
        FHitResult Hit;
        return World->LineTraceSingleByChannel(Hit,P+FVector(0,0,116),P-FVector(0,0,64),ECC_Visibility,Ignore)
            &&FMath::Abs(Hit.ImpactPoint.Z-Height)<3.5;
    };
    if(!F.Nav.Layered()||C.Ramps.Num()<2||C.Pads.Num()<8||C.Doors.Num()!=4||C.Fountains.Num()!=(C.Garden()?0:4))return false;
    for(const auto& Door:C.Doors)
    {
        const auto P=Door.GetLocation(),Ahead=Door.GetRotation().RotateVector(FVector(1,0,0));
        if(!Open(P-Ahead*233.,P+Ahead*205.))return false;
    }
    for(const auto& Ramp:C.Ramps)
    {
        const auto Forward=(Ramp.High-Ramp.Low).GetSafeNormal2D();
        const FVector Across(-Forward.Y,Forward.X,0);
        for(double Y:{-248.,0.,248.})
        {
            const auto A=Ramp.Low+Y*Across,B=Ramp.High+Y*Across;
            if(!Open(A,B)||!Open(B,B+Forward*167.)||!Open(A-Forward*125.,A))return false;
            for(int K=1;K<=8;++K)
            {
                const auto Point=A+(B-A)*(K/8.);
                if(!Face(Point,Point.Z))return false;
            }
        }
        ++R.Ramps;
    }
    for(const auto& Pad:C.Pads)
    {
        const FVector A=Pad.Center-FVector(0,0,512),B=Pad.Center;
        if(!Face(A,0)||!Face(B,512)||!F.Nav.Walkable(A)||!F.Nav.Walkable(B)||F.Nav.Line(A,B))return false;
        if(!World->LineTraceTestByChannel(A+FVector(0,0,90),B+FVector(0,0,90),ECC_Visibility,Ignore))return false;
        ++R.Pads;
    }
    return true;
}
}
bool FluxVerifyGallery(AField& F,const FCistern& C,int& Pads,int& Ramps)
{
    FlowTrial::FRun Probe;
    if(!FlowTrial::Probe(F,C,Probe))return false;
    Pads+=Probe.Pads;Ramps+=Probe.Ramps;
    return true;
}
#endif

void FluxCisternTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
    static FlowTrial::FRun R;
    if(Previous<=0||R.Owner.Get()!=&F){R=FlowTrial::FRun{};R.Owner=&F;}
    if(R.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    auto* World=F.GetWorld();
    auto* P=F.P.Get();
    auto* Move=F.GetCharacterMovement();
    auto* Plant=FluxWaterway(World);
    const auto Here=F.GetActorLocation();
    auto Go=[&](int Step){R.Since=F.Clock;R.Step=Step;};
    auto Finish=[&](const TCHAR* Failure)
    {
        R.Done=true;
        if(Failure||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Cistern complete FAIL %s id=%d step=%d time=%.3f position=%s"),
               Failure?Failure:TEXT("prior failure"),R.Id,R.Step,F.Clock,*Here.ToString());
        }
        else UE_LOG(LogTemp,Display,TEXT("Cistern complete PASS maps=10 pads=%d ramps=%d chases=2 views=%d"),
               R.Pads,R.Ramps,R.Views);
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Automation||!PC||!P||!Move||
        !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Finish(TEXT("requires isolated offscreen trial"));return;}
    if(F.Clock<.22f)return;
    const float Age=F.Clock-R.Since;
    if(F.Clock>154.f||Age>49.f||F.Dead){Finish(TEXT("timeout"));return;}
    F.Ready=true;
    F.SavePending=false;
    F.Evade=2.f;
    auto View=[&](const FString& Name)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("Cistern view %s"),*Name);
        ++R.Views;
    };
    auto Clear=[&](bool Play)
    {
        for(auto& B:F.Bots){StormWarden::Silence(B);if(B.Actor)B.Actor->Destroy();}
        F.Bots.Reset();F.Left=20;F.Spawn=999;F.BossPending=false;F.Anomaly=0;
        F.ToastTime=0;F.LineOps.Present=false;F.Menu=F.Chart=false;
        F.Weapon->SetHiddenInGame(!Play,true);
        if(PC->GetHUD())PC->GetHUD()->bShowHUD=Play;
    };
    if(R.Step<4&&FScreenshotRequest::IsScreenshotRequested())return;
    if(R.Step==0)
    {
        if(R.Id==10)
        {
            P->Wave=PolarGallery::Sector(F.Seed,128);P->CacheWave=0;
            Move->SetMovementMode(MOVE_Walking);
            F.Sector();Clear(true);Go(4);return;
        }
        P->Wave=PolarGallery::Sector(F.Seed,128+R.Id);
        PolarGallery::Restore44(*P);
        P->LongreachWave=P->UndertowWave=P->WhitecapWave=P->RailheadWave=P->SkyvaultWave=P->Wave;
        P->CacheMask=5;F.Sector();
        const FString Old=FluxDistrictName(F.LayoutSeed,false,false,false,false,false,false,false,P->Wave,false,true);
        if(FluxCistern(World)||P->CisternWave||P->CacheMask!=5||F.District!=Old||R.Prior.IsValid())
        {Finish(TEXT("resume 128 district profile"));return;}
        P->CacheWave=0;F.Sector();
        Plant=FluxWaterway(World);
        if(!Plant||Plant->Plan.Id!=R.Id||P->CisternWave!=P->Wave||P->CacheMask)
        {Finish(TEXT("new selector"));return;}
        const FString Name=F.District;
        P->CacheMask=5;F.Sector();
        Plant=FluxWaterway(World);
        if(!Plant||Plant->Plan.Id!=R.Id||P->CacheMask!=5||Name!=F.District){Finish(TEXT("new cache"));return;}
        if(Plant->Sections<20||Plant->Sections>300){Finish(TEXT("mesh section budget"));return;}
        for(auto& T:Plant->Tower)if(!T.IsValid()||!T->IsRegistered()||!T->GetNumSections())
        {Finish(TEXT("tower assembly"));return;}
        R.Prior=Plant->Tower[0]->GetOwner();
        Move->DisableMovement();Clear(false);
        const auto& C=Plant->Plan;
        const auto& Ramp=C.Ramps[0];
        FVector Ahead=(Ramp.High-Ramp.Low).GetSafeNormal2D(),Side(-Ahead.Y,Ahead.X,0);
        auto ViewFrom=Ramp.Low-Ahead*719.+Side*641.+FVector(0,0,1460);
        auto Focus=Ramp.High+Ahead*733.;
        if(R.Id%5==1||R.Id%5==4)
        {
            Ahead=(-C.Hero).GetSafeNormal2D();
            Side=FVector(-Ahead.Y,Ahead.X,0);
            ViewFrom=C.Hero+Ahead*1282.+Side*325.+FVector(0,0,313);
            Focus=C.Hero+FVector(0,0,459);
            if(R.Id==6)
            {
                // The western balcony has a closed parapet. Move the camera
                // inside the open court and show the face of the clock.
                ViewFrom=C.Hero+Ahead*924.-Side*153.+FVector(0,0,367);
                Focus=C.Hero+FVector(0,0,408);
            }
        }
        if(R.Id%5==2)
        {
            const auto Port=C.Doors[0];
            Ahead=Port.GetRotation().RotateVector(FVector(1,0,0));
            ViewFrom=Port.GetLocation()-Ahead*433.+FVector(0,0,93.);
            Focus=ViewFrom-Ahead*1370.+FVector(0,0,110);
        }
        F.SetActorLocation(ViewFrom,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Focus-ViewFrom-FVector(0,0,68)).Rotation());
        Go(1);return;
    }
    if(!Plant){Finish(TEXT("scene missing"));return;}
    const auto& Plan=Plant->Plan;
    if(R.Step==1)
    {
        if(Age<.35f)return;
        if(!FlowTrial::Probe(F,Plan,R)){Finish(TEXT("slab visibility or capsule sweep"));return;}
        View(FString::Printf(TEXT("Cistern%d"),128+R.Id));
        Go(2);return;
    }
    if(R.Step==2){++R.Id;Go(0);return;}
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](float Amount)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftY,Amount,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    const auto Center=Plan.Sites[1];
    const auto Along=Center.GetSafeNormal2D();
    const double D=Here|Along;
    // From the actual spawn onwards the player uses only the left stick.
    if(R.Step==4||R.Step==6)
    {
        const bool Up=R.Step==4;
        if(Age<.28f)return;
        if(Plan.Id!=0||FMath::Abs(Here.X)>200.){Finish(TEXT("lane drift"));return;}
        if(Here.Z>310.&&Here.Z<428.)R.Mid=true;
        if(Up?D<4350.:D>1520.)
        {
            PC->SetControlRotation((Up?Along:-Along).Rotation());
            Axis(1.f);return;
        }
        Axis(0.f);
        if(!R.Mid||(Up?Here.Z<583.:Here.Z>129.)){Finish(TEXT("ramp travel"));return;}
        R.Mid=false;Go(Up?5:7);return;
    }
    Axis(0.f);
    if(R.Step==5||R.Step==7)
    {
        if(Age<.42)return;
        const bool Up=R.Step==5;
        if(!R.Chase)
        {
            Clear(true);
            F.AddBot(0);
            if(F.Bots.Num()!=1){Finish(TEXT("spawn"));return;}
            auto& B=F.Bots[0];
            R.Start=Center+FVector(0,0,Up?0.:512.);
            B.Prev=B.Pos=R.Last=R.Start;
            B.Actor->SetActorLocation(B.At(85));
            F.Flow=0;
            R.Chase=true;
            PC->SetControlRotation((Up?-Along:Along).Rotation());
            View(Up?TEXT("CisternLanding"):TEXT("CisternApron"));
            return;
        }
        if(F.Bots.Num()!=1){Finish(TEXT("lost pursuer"));return;}
        auto& B=F.Bots[0];
        if((B.Pos-R.Last).Size()>170.||FMath::Abs(F.Nav.OnFloor(B.Pos).Z-B.Pos.Z)>3.)
        {Finish(TEXT("pursuit teleport"));return;}
        R.Last=B.Pos;
        if(B.Pos.Z>172.&&B.Pos.Z<371.)R.Mid=true;
        if(!R.Mid||FMath::Abs(Here.Z-B.Pos.Z)>165.||FVector::Dist2D(Here,B.Pos)>354.)return;
        UE_LOG(LogTemp,Display,TEXT("Cistern chase %d OK seconds=%.2f"),Up?1:2,Age);
        R.Chase=false;R.Mid=false;Clear(true);
        if(Up){Go(6);return;}
        R.Prior=Plant->Tower[0]->GetOwner();
        P->Wave=PolarGallery::Sector(F.Seed,0);P->CacheWave=0;
        F.Sector();
        if(FluxCistern(World)||R.Prior.IsValid()||F.Nav.Layered()){Finish(TEXT("cleanup"));return;}
        Finish(nullptr);return;
    }
    Finish(TEXT("phase"));
#endif
}
