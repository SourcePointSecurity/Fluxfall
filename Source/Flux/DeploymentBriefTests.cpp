#include "Field.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "DeploymentBrief.h"
#include "LifelinePrivate.h"
#include "OutlandsPrivate.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCoastalDeparture,
    "Flux.Frontier.DeploymentBrief",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxCoastalDeparture::RunTest(const FString&)
{
    using namespace DeploymentBrief;
    UFluxSave* P=NewObject<UFluxSave>();
    P->CampaignSeed=931;
    P->ProfileSlot=9;
    P->Level=28;
    P->Wave=171;
    const FString MapName=TEXT("West landing");
    auto Brief=[&](){return Card(*P,8108,MapName);};
    for(int32 Mode=0;Mode<FluxJourney::Lifeline;++Mode)
    {
        P->JourneyId=Mode;
        if(!TestTrue(TEXT("Original modes keep sector numbers"),
            Slot(*P).Contains(TEXT("Sector 171"))&&Brief().Heading.IsEmpty()))return false;
    }
    P->JourneyId=FluxJourney::Lifeline;
    P->LifelineFreight=129;
    int32 Seen=0;
    for(int32 Run=1;Run<=240;++Run)
    {
        P->Wave=Run;
        P->LifelineLosses=Run%5;
        const auto C=Brief();
        const int32 Stage=1+(Run-1)%120;
        const auto Order=LifelineOps::Plan(8108,Run,Run%5).Jobs[0];
        Seen|=1<<int(Order);
        if(!TestTrue(TEXT("Stage, campaign and live first patrol order agree"),
            C.Goal.Contains(LifelineOps::JobName(Order))&&C.Line.Contains(MapName)&&
            C.Status.Contains(Run>120?TEXT("Campaign 2"):TEXT("Campaign 1"))&&
            C.Heading.Contains(TEXT("LAST STAND"))==(Stage%10==0)&&
            FMath::IsNearlyEqual(C.Fraction,float(Stage-1)/120.f)&&
            Slot(*P).Contains(FString::Printf(TEXT("Stage %03d/120"),Stage))&&
            Slot(*P).Contains(TEXT("129 banked"))&&P->LifelineLosses==Run%5))return false;
    }
    TestEqual(TEXT("All four patrol orders"),Seen,15);
    P->JourneyId=FluxJourney::Outlands;
    P->OutlandsJobs.SetNumZeroed(Outland::Sites);
    int32 Kinds=0;
    for(int32 Site=0;Site<Outland::Sites;++Site)
    {
        P->OutlandsSite=Site;
        P->OutlandsTaken=0;
        const auto Job=Outland::Job(931,Site,0);
        Kinds|=1<<int(Job);
        for(int32 Mask=0;Mask<8;++Mask)
        {
            P->OutlandsJobs[Site]=Mask;
            const auto C=Brief();
            if(!TestTrue(TEXT("Job progress follows the saved bits, even out of order"),
                C.Heading==FString(Outland::AreaName(Site)).ToUpper()&&
                C.Line.Contains(MapName)&&P->OutlandsJobs[Site]==Mask&&
                (Mask==7?C.Goal.Contains(TEXT("guardian")):
                 (C.Goal.Contains(Outland::JobName(Job))&&C.Hint==Outland::JobHint(Job,Outland::Pop(Mask),0.f)&&
                  C.Goal.Contains(FString::Printf(TEXT("%d of 3"),Outland::Pop(Mask)))))))return false;
        }
        P->OutlandsTaken=Outland::Bit(Site);
        P->OutlandsRivals=0;
        const auto Paid=Brief();
        if(!TestTrue(TEXT("Freshly secured district shows a valid destination and local rival"),
            Paid.Goal.Contains(Outland::AreaName(Outland::Suggested(*P,Site)))&&
            Paid.Hint.Contains(TEXT("rival"))&&Slot(*P).Contains(TEXT("1 of 50"))&&
            FMath::IsNearlyEqual(Paid.Fraction,.02f)))return false;
        P->OutlandsRivals=P->OutlandsTaken;
        if(!TestFalse(TEXT("Cleared fleets do not return in briefings"),Brief().Hint.Contains(TEXT("rival"))))return false;
    }
    TestEqual(TEXT("All eight district orders"),Kinds,255);
    P->CampaignSeed=757;
    P->OutlandsSite=11;
    for(int32 Saved:{0,1,3}){
        P->OutlandsTaken=0;
        P->OutlandsJobs[11]=Saved;
        const auto Race=Brief();
        if(!TestTrue(TEXT("Only an unstarted flood run offers a fresh timed bonus"),
            Race.Goal.Contains(TEXT("Beat the flood"))&&Race.Hint.Contains(TEXT("55s"))==!Saved&&
            Race.Hint.Contains(TEXT("remaining"))==bool(Saved)))return false;
    }
    TestTrue(TEXT("Live timer and completed run have different advice"),
        FString(Outland::JobHint(Outland::EJob::Race,2,.01f)).Contains(TEXT("timer"))&&
        FString(Outland::JobHint(Outland::EJob::Race,3,9.f)).Contains(TEXT("guardian")));
    P->OutlandsSite=Outland::Sites-1;
    P->OutlandsTaken=Outland::All;
    const auto Turn=Brief();
    TestTrue(TEXT("J5 to C3 for the home defense"),Turn.Hint.Contains(TEXT("C3"))&&
        Turn.Line.StartsWith(TEXT("J5"))&&Turn.Fraction==1.f);
    P->OutlandsSite=Outland::Home;
    TestTrue(TEXT("Final defense at the dock"),Brief().Hint.Contains(TEXT("guardian"))&&Slot(*P).Contains(TEXT("C3")));
    P->OutlandsJobs[Outland::Home]=0;
    TestTrue(TEXT("Guardian down opens a new chart"),Brief().Hint.Contains(TEXT("new region")));
    P->OutlandsCycle=Outland::LastCycle;
    TestFalse(TEXT("No new chart after the final region"),Brief().Hint.Contains(TEXT("new region")));
    TestTrue(TEXT("Browsing cannot award freight or advance saves"),P->LifelineFreight==129&&
        P->Wave==240&&P->ProfileSlot==9&&!P->SaveRevision());
    return true;
}
#endif
