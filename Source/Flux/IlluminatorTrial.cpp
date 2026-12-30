#include "IlluminatorClock.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxLanternCycle,"Flux.Illuminator.Telescope",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxLanternCycle::RunTest(const FString&)
{
    using namespace Illuminator;
    TestEqual(TEXT("Coronation"),Finish(20),2);
    TestEqual(TEXT("Swallow"),Finish(5),1);
    TestEqual(TEXT("Reed"),Finish(4),0);
    TestTrue(TEXT("Hold near"),Nearby(true,2200.*2200.));
    TestFalse(TEXT("Hold far"),Nearby(false,2200.*2200.));
    for(bool Soft:{false,true})
    {
        for(int32 I=0;I<=180;++I)
        {
            const auto A=Shape(I/180.f,Soft);
            TestTrue(TEXT("No hovering fixtures"),FMath::Abs(GuideSeat+GuideHeight*A.Scale-A.Carriage)<.001f);
            TestTrue(TEXT("In order"),A.Angle[0]>=A.Angle[1]&&A.Angle[1]>=A.Angle[2]);
        }
        const auto B=Shape(.60f,Soft);
        TestTrue(TEXT("Two-stage release"),B.Fill[0]==1.f&&B.Fill[1]>0&&B.Fill[1]<1.f&&B.Fill[2]==0.f);
    }
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Illuminator.h"
#include "Continuity.h"
#include "StormWarden.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace IlluminatorStudy
{
struct FEmpty final:FFluxStorage
{
    int32 Journey()const override{return 1;}
    EFluxRead Read(int32,TArray<uint8>& Data)override{Data.Reset();return EFluxRead::Missing;}
    bool Write(int32,const TArray<uint8>&)override{return false;}
};
enum class ETake {Load,Settle,Approach,First,Grace,Link,Last,Receipt,Replay};
struct FReel
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> PreviousPart;
    FVector Distant=FVector::ZeroVector;
    float Started=0.f,Stopped=0.f;
    ETake Step=ETake::Load;
    int32 Index=0,Checks=0,Frames=0,Stock=0;
    bool Done=false;
};
static bool Approach(AField& F,FVector& Camera)
{
    const FVector Center=F.LineOps.Site;
    FCollisionQueryParams Q(NAME_None,false,&F);
    for(double D:{695.,565.,425.,350.})
        for(int32 K=0;K<16;++K)
        {
            const FVector Spot=Center-FRotator(0.,K*22.5,0.).Vector()*D;
            const FVector Eye=Spot+FVector(0,0,166);
            if(!F.Nav.Walkable(Spot)||F.GetWorld()->LineTraceTestByChannel(Eye,Center+FVector(0,0,36),ECC_Visibility,Q))continue;
            Camera=Spot+FVector(0,0,98);
            return true;
        }
    return false;
}
}

void FluxIlluminatorTrial(AField& F,float Previous)
{
    using namespace IlluminatorStudy;
    using Rig=Illuminator::FSignal;
    static IlluminatorStudy::FReel R;
    if(Previous<=0||R.Owner.Get()!=&F){R={};R.Owner=&F;}
    if(R.Done)return;
    const TCHAR* Cmd=FCommandLine::Get();
    const bool Old=FParse::Param(Cmd,TEXT("ClassicIlluminator"))||FParse::Param(Cmd,TEXT("ClassicWaymarks"))||FParse::Param(Cmd,TEXT("BasicRailArt"));
    auto* PC=Cast<APlayerController>(F.GetController());
    auto& Site=F.LineOps;
    auto Need=[&](bool OK,const TCHAR* Why)
    {
        ++R.Checks;
        if(!OK)
        {
            R.Done=F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Illuminator FAIL %s at take=%d step=%d t=%.2f site=%d claim=%.4f"),
                Why,R.Index,int32(R.Step),F.Clock,int32(Site.Present),Site.Claim);
            FPlatformMisc::RequestExit(false);
        }
        return OK;
    };
    if(!Need(PC&&F.P&&F.P->GetOuter()==GetTransientPackage()&&F.Test&&F.TrialMode&&!F.Practice&&!F.Proof.Active&&
        !F.Story&&!F.Automation&&!F.TrialFail&&!F.SaveFail&&F.Clock<44.f&&FParse::Param(Cmd,TEXT("NoGamepad"))&&
        FParse::Param(Cmd,TEXT("RenderOffscreen")),TEXT("disposable offscreen trial only")))return;
    const int32 Sector[]={1,14,47},Counts[]={0,5,20};
    const int32 Wave=Sector[R.Index],Marked=Counts[R.Index];
    const float Age=F.Clock-R.Started;
    auto Step=[&](ETake Next){R.Step=Next;R.Started=F.Clock;};
    auto Record=[&](const TCHAR* Label)
    {
        if(FScreenshotRequest::IsScreenshotRequested())return false;
        if(FParse::Param(Cmd,TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                FString::Printf(TEXT("Illuminator%s%d%s.png"),Old?TEXT("Old"):TEXT(""),R.Index,Label),true,false);
        ++R.Frames;
        return true;
    };
    auto Place=[&](FVector Feet,FVector Aim)
    {
        F.SetActorLocation(Feet,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Aim-Feet-FVector(0,0,68)).Rotation());
    };
    auto Center=[&]()
    {
        const double Heading=12.+120.*double(R.Index);
        Place(Site.Site+FVector(0,0,98),Site.Site+FRotator(0.,Heading,0.).Vector()*268.+FVector(0,0,60));
    };
    if(R.Step==ETake::Load)
    {
        if(Age<.3f||FScreenshotRequest::IsScreenshotRequested())return;
        FEmpty Store;F.P=FFluxContinuity::Load(Store);
        if(!Need(F.P&&F.P->JourneyId==1,TEXT("memory-only journey")))return;
        auto& P=*F.P;
        P.Wave=Wave;P.TrekPaid=Driftbound::Hall(Wave)-1;P.Level=2+Wave;P.CampaignSeed=F.Seed=757;
        P.Equipped=0;P.BeaconCount=Marked;P.BeaconWave=0;
        if(!Need(Driftbound::Book(P,Driftbound::Temper,0),TEXT("signed keep")))return;
        F.Tune[6]=R.Index==1?0.f:1.f;
        F.OutputCab.Applied.Flash=R.Index==1?0:100;
        F.Ready=true;F.Sector();
        if(!Need(!F.Trek.Pending&&!F.HasBoss&&Site.Present&&Site.Pad.IsValid()&&P.BeaconCount==Marked,TEXT("sector relay")))return;
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        F.Spawn=999.f;F.Left=26;F.Anomaly=0;F.ToastTime=0;
        for(auto& B:F.Bots){StormWarden::Silence(B);if(IsValid(B.Actor))B.Actor->Destroy();}
        F.Bots.Reset();F.Squad.Reset();
        R.Stock=P.Alloy;
        if(!Need(Old?!Site.Lanterns&&Site.Pylons.Num()==9:Site.Lanterns&&Site.Lanterns->Tier==R.Index&&Site.Pylons.IsEmpty(),TEXT("fallback or new assembly")))return;
        if(auto* Art=Site.Lanterns.Get())
        {
            for(auto& Handle:Art->Mesh)
            {
                const auto* Part=Handle.Get();
                if(!Need(Part&&Part->IsRegistered()&&Part->GetNumSections()==1&&Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
                   !Part->CanEverAffectNavigation()&&!Part->GetGenerateOverlapEvents()&&!Part->CastShadow,TEXT("single section and no contact")))return;
            }
            R.PreviousPart=Art->Mesh[Rig::Bridge];
            for(double Range:{2800.,2220.,1750.,2180.,2400.,700.})
            {
                Art->Pose(F,0.f,Range*Range);
                const bool Active=Range<=2180.;
                if(!Need(Art->Near==Active,TEXT("hysteresis")))return;
                for(int32 K=0;K<Rig::Count;++K)
                    if(!Need(Art->Mesh[K]->IsVisible()==((K==Rig::Far)!=Active),TEXT("exclusive LOD")))return;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Illuminator signed sector=%d biome=%d district=%s hardware=%d"),Wave,F.Biome,*F.District,Marked);
        Step(ETake::Settle);return;
    }
    if(R.Step==ETake::Settle)
    {
        if(Age<.22f)return;
        if(!Need(Approach(F,R.Distant),TEXT("open approach")))return;
        Place(R.Distant,Site.Site+FVector(0,0,41));Step(ETake::Approach);return;
    }
    if(R.Step==ETake::Approach)
    {
        if(Age<.4f)return;
        if(!Need(Site.Present&&Site.Claim==0.f,TEXT("neutral until entry")))return;
        if(Record(TEXT("Wide")))Step(ETake::First);
        return;
    }
    if(R.Step==ETake::First)
    {
        if(Age<.15f)return;
        if(FVector::DistSquared2D(F.GetActorLocation(),Site.Site)>1.)Center();
        if(Site.Claim<.35f)return;
        R.Stopped=Site.Claim;
        Place(R.Distant,Site.Site+FVector(0,0,56));Step(ETake::Grace);return;
    }
    if(R.Step==ETake::Grace)
    {
        if(Age<.28f)
        {
            Need(FMath::IsNearlyEqual(R.Stopped,Site.Claim,.001f),TEXT("outside grace"));return;
        }
        if(Site.Claim>R.Stopped-.055f)return;
        if(!Need(Site.Claim>.12f&&Site.Hold<=0,TEXT("decay retained")))return;
        Center();Step(ETake::Link);return;
    }
    if(R.Step==ETake::Link)
    {
        if(Site.Claim<.55f)return;
        if(!Need(Site.Present&&F.P->BeaconCount==Marked&&Site.Hold>0,TEXT("relink before reward")))return;
        if(auto* Art=Site.Lanterns.Get())
        {
            const auto State=Illuminator::Shape(Site.Claim,R.Index==1);
            if(!Need(Art->Near&&Art->Reduced==(R.Index==1)&&Art->Dim==(R.Index==1),TEXT("comfort controls")))return;
            const auto Origin=Site.Site+FVector(0,0,State.Carriage);
            if(!Need(Art->Mesh[Rig::Bridge]->GetComponentLocation().Equals(Origin,.015),TEXT("telescoping stroke")))return;
            for(int32 K=0;K<3;++K)
            {
                auto* Part=Art->Mesh[Rig::Wings+K*2].Get();
                const double Tilt=Part->GetComponentRotation().Roll;
                if(!Need(Art->Lamps[K].IsValid()&&FMath::Abs(Tilt-State.Angle[K])<.02,TEXT("stage and color controls")))return;
            }
        }
        if(Record(TEXT("Link")))Step(ETake::Last);
        return;
    }
    if(R.Step==ETake::Last)
    {
        if(Site.Claim<.93f)return;
        if(!Need(Site.Present&&F.P->BeaconCount==Marked,TEXT("final spread while unpaid")))return;
        if(Record(TEXT("Spread")))Step(ETake::Receipt);
        return;
    }
    if(R.Step==ETake::Receipt)
    {
        if(Site.Present||Age<.58f||FScreenshotRequest::IsScreenshotRequested())return;
        if(!Need(!Site.Lanterns&&Site.Pylons.IsEmpty()&&!Site.Pad.IsValid()&&Site.Rewards>0.f&&F.P->BeaconWave==Wave&&
            F.P->BeaconCount==Marked+1&&F.P->Alloy>=R.Stock+25&&F.Relay>0&&
            (!R.PreviousPart.IsValid()||!R.PreviousPart->IsRegistered()),TEXT("paid and released once")))return;
        F.Sector();F.Spawn=999;Step(ETake::Replay);return;
    }
    if(Age<.2f)return;
    if(!Need(!Site.Present&&!Site.Lanterns&&Site.Pylons.IsEmpty()&&F.P->BeaconCount==Marked+1&&F.P->BeaconWave==Wave,TEXT("paid replay")))return;
    if(++R.Index<3){Step(ETake::Load);return;}
    if(!Need(R.Frames==9,TEXT("gallery coverage")))return;
    R.Done=true;
    UE_LOG(LogTemp,Display,TEXT("FluxIlluminator PASS old=%d checks=%d views=%d"),int32(Old),R.Checks,R.Frames);
    FPlatformMisc::RequestExit(false);
}

#endif
