#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "BoltTrack.h"
#include "SunRules.h"
#include "ProceduralMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBoltPathTest,"Flux.Combat.BoltPath",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FFluxBoltPathTest::RunTest(const FString&)
{
    using BoltTrack::Entry;
    TestTrue(TEXT("Static radial boundary"),Entry(55,0,0,0,0,0)<0.);
    TestTrue(TEXT("Grazing the cylinder is a miss"),Entry(-29,55,0,1380./45.,0,0)<0.);
    TestTrue(TEXT("Static cap boundary"),Entry(0,0,93,0,0,0)<0.);
    TestTrue(TEXT("Vertical drop into the cylinder"),FMath::IsNearlyEqual(Entry(0,0,120,0,0,-54),.5,1.e-8));
    TestTrue(TEXT("Clipped wall wins a tie"),Entry(100,0,0,-90,0,0,.5)<0.);
    TestTrue(TEXT("Clear before rear surface"),Entry(100,0,0,-90,0,0,.51)==.5);
    TestTrue(TEXT("Partial life stops short"),Entry(-100,0,0,40,0,0)<0.);
    TestTrue(TEXT("Already within radius"),Entry(54,0,0,4,0,0)==0.);
    TestTrue(TEXT("Dash crosses the ray"),Entry(-29,80,0,69,-160,0)>=0.);
    TestTrue(TEXT("No stale track on relocation"),!BoltTrack::Continuous(700.*700.,.05));
    for(int Hz:{20,30,45,60,90,120,144,240})
    {
        const double Step=1380./Hz;
        for(double Offset:{-85.,-69.,-32.,0.,32.,69.,85.})
        {
            bool Hit=false;
            for(double X=-995.;X<56.;X+=Step)
                Hit|=Entry(X,-Offset-X*1060./1380.,0.,Step,-1060./Hz,0.)>=0.;
            TestEqual(*FString::Printf(TEXT("Sprinting %d Hz offset %.0f"),Hz,Offset),Hit,FMath::Abs(Offset)<69.4);
        }
    }
    const double Before=SunRules::Entry(80,0,0,-50,0,0);
    TestTrue(TEXT("Historic parry time within one bisection step"),
        FMath::Abs(Before-Entry(80,0,0,-50,0,0))<=1./16384.);
    return !HasAnyErrors();
}
#endif

// Isolated, nonvisual trial. No player input, profile storage or hardware reads.
void FluxBoltPathTrial(AField& F,float)
{
    static TWeakObjectPtr<AField> Done;
    if(Done.Get()==&F)return;
    if(!F.Test||!F.TrialMode||!F.P||F.Practice||F.Proof.Active||F.Story||
        !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Done=&F;F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("BoltPath FAIL requires isolated offscreen campaign trial"));
        FPlatformMisc::RequestExit(false);return;
    }
    F.Ready=true;F.Wait=.35f;
    if(F.Clock<.18f)return;
    Done=&F;
    int32 Checks=0;
    auto Check=[&](bool OK,const TCHAR* What)
    {
        ++Checks;
        if(!OK)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("BoltPath FAIL %s step=%d live=%d shield=%.3f catches=%d guard=%d"),
                What,Checks,F.Bolts.Num(),F.Shield,F.Constellation.Charges,F.Sol.Charges);
        }
    };
    F.Wait=0;F.Spawn=999;F.Evade=0;F.Dead=F.Clear=false;F.Tune[5]=F.Tune[6]=F.Tune[7]=0;
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->DisableMovement();
    F.Mobility.Reset(F);F.ResetFX();
    constexpr float Frame=.05f;
    const FVector Center(750,0,115);
    const FVector Ahead(1,0,0);
    const auto Origin=F.GetActorLocation();
    const auto Pilot=F.P->Hero;
    auto Move=[&](const FVector& At)
    {
        F.SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);
        Check(F.GetActorLocation().Equals(At,.01),TEXT("controlled pawn placement"));
    };
    auto Clean=[&]()
    {
        for(auto& V:F.Bolts)F.Recycle(V.Orb);
        F.Bolts.Reset();F.Shield=40;F.SinceHit=4;F.HP=F.P->MaxHP();
    };
    auto Round=[&](double X,double Y=0.,double Z=0.,float Speed=1380.f)
    {
        const auto Pos=Center+FVector(X,Y,Z);
        F.Bolt(Pos,Pos+Ahead*100.,Speed,2.f);
        Check(F.Bolts.Last().PreviousPawn.Equals(F.GetActorLocation(),.001),TEXT("spawn samples current pawn"));
    };
    auto Hit=[&](){return F.Shield<39.99f;};
    // Two bolts in the same pass. Only one existed during the dash.
    Clean();Move(Center+FVector(0,-80,0));Round(-29);Move(Center+FVector(0,80,0));Round(-29);
    F.UpdateFX(Frame);
    Check(Hit()&&F.Bolts.Num()==1&&F.Bolts[0].PreviousPawn.Equals(F.GetActorLocation(),.001),
        TEXT("simultaneous new and travelling rounds"));
    Clean();Move(Center+FVector(0,-80,0));Round(-29);Move(Center+FVector(0,80,0));F.UpdateFX(Frame);
    Check(Hit()&&F.Bolts.IsEmpty(),TEXT("opposite endpoints, full traversal"));
    Clean();Move(Center+FVector(0,-107.27536232,0));Round(-29);Move(Center+FVector(0,-54.27536232,0));
    F.UpdateFX(Frame);
    Check(!Hit()&&F.Bolts.Num()==1,TEXT("995 cm Lancer pass, nearest radius 67.41"));
    Clean();Move(Center+FVector(0,-260,0));Round(-29);Move(Center+FVector(0,260,0));F.UpdateFX(Frame);
    Check(!Hit()&&F.Bolts.Num()==1,TEXT("relocation does not sweep the map"));
    Move(Center);
    for(double Y:{-55.,55.,54.99})
    {
        Clean();Round(-29,Y);F.UpdateFX(Frame);
        Check(Hit()==(FMath::Abs(Y)<55.),TEXT("stationary radius"));
    }
    for(double Z:{-93.,93.,92.99})
    {
        Clean();Round(-29,0,Z);F.UpdateFX(Frame);
        Check(Hit()==(FMath::Abs(Z)<93.),TEXT("stationary vertical cap"));
    }
    for(double X:{-60.,-100.})
    {
        Clean();Round(X);F.Bolts.Last().Life=.01f;F.UpdateFX(Frame);
        Check(F.Bolts.IsEmpty()&&Hit()==(X>-70.),TEXT("last fraction of lifetime"));
    }
    Clean();Move(Center+FVector(0,90,0));Round(-10);F.Bolts.Last().Life=.01f;
    Move(Center);F.UpdateFX(Frame);
    Check(!Hit()&&F.Bolts.IsEmpty(),TEXT("expiry clips the pawn path too"));
    // Real visibility-channel geometry. It never blocks the character.
    auto* Wall=F.GetWorld()->SpawnActor<AActor>();
    Check(IsValid(Wall),TEXT("cover fixture"));
    if(IsValid(Wall))
    {
        auto* Box=NewObject<UBoxComponent>(Wall);
        Wall->SetRootComponent(Box);
        Box->SetGenerateOverlapEvents(false);
        Box->SetCanEverAffectNavigation(false);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Box->SetBoxExtent(FVector(3,100,100));
        Box->RegisterComponent();
        Box->SetWorldLocation(Center+FVector(-70,0,0));
        Clean();Round(-100);F.UpdateFX(Frame);
        Check(!Hit()&&F.Bolts.IsEmpty(),TEXT("wall before player"));
        Box->SetWorldLocation(Center+FVector(15,0,0));
        Clean();Round(-75,0,0,2100);F.UpdateFX(Frame);
        Check(Hit()&&F.Bolts.IsEmpty(),TEXT("surface after the player cannot erase a hit"));
        Box->SetBoxExtent(FVector(100,3,100));Box->SetWorldLocation(Center+FVector(0,22,0));
        Clean();Move(Center+FVector(0,49,0));Round(-35);F.UpdateFX(Frame);
        Check(!Hit()&&F.Bolts.Num()==1,TEXT("contact radius cannot wrap around cover"));
        Move(Center);Box->SetBoxExtent(FVector(3,100,100));Box->SetWorldLocation(Center+FVector(-71,0,0));
        F.P->Hero=Crew::Beryl;
        auto& Bell=F.Constellation;
        for(int I=0;I<2;++I)
        {
            Clean();Bell.Clear(F);Bell.Kit.Hero=Crew::Beryl;Bell.Kit.Capacity=4;
            Bell.Kit.Duration=6;Bell.Kit.Radius=5;
            Bell.Anchor=Center+FVector(I?-57:-84,0,0);
            Round(-105);F.Bolts.Last().Life=.042f;
            F.UpdateFX(Frame);
            Check(Bell.Charges==(I?0:1)&&!Hit()&&F.Bolts.IsEmpty(),TEXT("only a ward before the wall earns a catch"));
        }
        Bell.Clear(F);Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);Wall->Destroy();
    }
    {
        // Place a full-radius utility ward, with its front face 20 cm away.
        // The two openings differ only by the remaining clock on the bell.
        F.P->Hero=Crew::Beryl;
        auto& Bell=F.Constellation;
        auto Place=[&](float Left)
        {
            Clean();Bell.Clear(F);F.Shield=0;
            F.ActiveCrew=Crew::FCast{};
            F.ActiveCrew.Hero=Crew::Beryl;F.ActiveCrew.Capacity=5;F.ActiveCrew.Duration=6;
            F.ActiveCrew.Mode=1;F.ActiveCrew.Shield=.035f;F.ActiveCrew.Radius=260;
            Bell.Anchor=Center+FVector(-440,0,0);
            Bell.Begin(F);Bell.Elapsed=Bell.Kit.Duration-Left;
        };
        for(float Left:{.01f,.03f})
        {
            Place(Left);
            Round(-720,0,0,1000); // crosses the outer surface at 20 ms
            Bell.Update(F,Frame);
            const int32 Caught=Left>.02f?1:0;
            Check(!Bell.Active()&&Bell.Charges==Caught&&Bell.Pulses==Caught&&
                (F.Shield>0)==bool(Caught)&&F.Bolts.Num()==1-Caught,TEXT("bell honours its partial expiry frame"));
            F.UpdateFX(Frame);Bell.Update(F,Frame);
            Check(!Bell.Active()&&Bell.Pulses==Caught&&F.Bolts.Num()==1-Caught,TEXT("no late or duplicate release"));
        }
        Place(.03f);Round(-720,0,0,1000);F.Bolts.Last().Life=.015f;
        Bell.Update(F,Frame);F.UpdateFX(Frame);
        Check(!Bell.Active()&&Bell.Pulses==0&&F.Shield==0&&F.Bolts.IsEmpty(),TEXT("expired projectile grants no final catch"));
        Place(.03f);Round(-720,0,0,1000);F.Mobility.Reset(F);
        Bell.Update(F,Frame);F.UpdateFX(Frame);
        Check(!Bell.Active()&&!Bell.Body.IsValid()&&!Bell.Orbit.IsValid()&&Bell.Pulses==0&&F.Shield==0,
            TEXT("sector reset cannot leave a pending ward"));
    }
    {
        F.P->Hero=Crew::Kora;
        const auto Front=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
        for(float Elapsed:{.33f,.34f,1.82f,1.83f})
        {
            Clean();F.Sol.Reset(F);
            F.Sol.Running=true;F.Sol.Kit.Hero=Crew::Kora;F.Sol.Kit.Capacity=3;
            F.Sol.Kit.Duration=1.8f;F.Sol.Kit.Mark=.31f;F.Sol.Frame=Frame;
            F.Sol.Elapsed=Elapsed;F.Sol.Charges=0;F.Sol.Perfect=false;
            F.Bolt(Center+Front*80.,Center,1000,2.f);
            F.UpdateFX(Frame);
            Check(F.Sol.Charges==(Elapsed<1.83f?1:0)&&F.Sol.Perfect==(Elapsed==.33f)&&
                Hit()==(Elapsed==1.83f)&&F.Bolts.IsEmpty(),TEXT("parry contact at 25 ms, precision and expiry bounds"));
        }
    }
    F.Mobility.Reset(F);F.ActiveCrew=Crew::FCast{};F.P->Hero=Pilot;
    Move(Origin);F.ResetFX();F.Wait=.35f;
    Check(F.Bolts.IsEmpty()&&!F.Constellation.Active()&&!F.Sol.Active(),TEXT("clean exit"));
    if(!F.TrialFail)UE_LOG(LogTemp,Display,TEXT("BoltPath complete PASS checks=%d dash wall ward parry expiry reset"),Checks);
    FPlatformMisc::RequestExit(false);
}
#endif
