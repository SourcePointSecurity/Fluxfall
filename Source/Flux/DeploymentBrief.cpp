#include "DeploymentBrief.h"
#include "Field.h"
#include "LifelinePrivate.h"
#include "OutlandsPrivate.h"

// The two coastal modes have their own clocks. Wave is a monotonically
// increasing save index in Lifeline, and is not a district ID in Outlands.
// Reuse the actual route, job, finale and recommendation rules. Reading a
// briefing never starts a new encounter or changes the random stream.
namespace DeploymentBrief
{
static FString Grid(int32 Site)
{
    return FString::Printf(TEXT("%c%d"),TCHAR('A'+Site/Outland::Width),1+Site%Outland::Width);
}

FString Location(const UFluxSave& P)
{
    if(P.JourneyId==FluxJourney::Lifeline)
        return FString::Printf(TEXT("Stage %03d/%d"),LifelineOps::Road::Stage(P.Wave),LifelineOps::Road::Stages);
    if(P.JourneyId==FluxJourney::Outlands&&P.OutlandsReach==1)
        return FString::Printf(TEXT("Cinder %s   /   %d of %d"),*Grid(Outland::Safe(P.OutlandsSite)),Outland::Pop(P.OutlandsTaken),Outland::Sites);
    if(P.JourneyId==FluxJourney::Outlands)
        return FString::Printf(TEXT("%s   /   %d of %d secured"),*Grid(Outland::Safe(P.OutlandsSite)),
            Outland::Pop(P.OutlandsTaken),Outland::Sites);
    return FString::Printf(TEXT("Sector %02d"),P.Wave);
}

FString Slot(const UFluxSave& P)
{
    if(P.JourneyId==FluxJourney::Outlands)
        return FString::Printf(TEXT("Level %d    /    %s"),P.Level,*Location(P));
    if(P.JourneyId==FluxJourney::Lifeline)
        return FString::Printf(TEXT("Level %d    /    %s    /    %d banked"),P.Level,*Location(P),P.LifelineFreight);
    return FString::Printf(TEXT("Level %d    /    Sector %d    /    %d weapons"),P.Level,P.Wave,P.Owned.Num());
}

FCard Card(const UFluxSave& P,int32 LayoutSeed,const FString& District)
{
    FCard C;
    if(P.JourneyId==FluxJourney::Lifeline)
    {
        using namespace LifelineOps;
        const auto Route=Plan(uint32(LayoutSeed),P.Wave,P.LifelineLosses);
        const int32 Stage=Road::Stage(P.Wave);
        C.Heading=FString::Printf(TEXT("STAGE %03d   /   %s"),Stage,Road::Final(P.Wave)?TEXT("LAST STAND"):TEXT("EXTRACTION"));
        C.Line=FString::Printf(TEXT("%s   /   %d cargo banked"),*District,P.LifelineFreight);
        C.Goal=FString::Printf(TEXT("First order    /    %s"),JobName(Route.Jobs[0]));
        C.Hint=TEXT("LT + View or Y key    Tap to ping. Hold for orders.");
        C.Status=FString::Printf(TEXT("Campaign %d    /    %d of %d cleared"),1+Road::Cycle(P.Wave),Stage-1,Road::Stages);
        C.Fraction=float(Stage-1)/Road::Stages;
        return C;
    }
    if(P.JourneyId!=FluxJourney::Outlands)return C;
    using namespace Outland;
    const int32 Site=Safe(P.OutlandsSite);
    const int32 Done=Pop(P.OutlandsTaken);
    const int32 Cleared=P.OutlandsJobs.IsValidIndex(Site)?Pop(P.OutlandsJobs[Site]&7):0;
    C.Heading=FString(AreaName(Site,P.OutlandsReach)).ToUpper();
    C.Line=FString::Printf(TEXT("%s   /   %s"),*Grid(Site),*District);
    C.Status=FString::Printf(TEXT("%s %d    /    %d of %d secured"),ReachName(P.OutlandsReach),1+Region(P.OutlandsCycle),Done,Sites);
    C.Fraction=float(Done)/Sites;
    if(Crowned(P))
    {
        C.Goal=FString::Printf(TEXT("Region secured. %s is safe."),AreaName(Home,P.OutlandsReach));
        C.Hint=P.OutlandsCycle<LastCycle?TEXT("Open the map to start a new region with your gear."):
            TEXT("D-pad right or M    Return to any secured district.");
    }
    else if(Stronghold(P))
    {
        C.Goal=FString::Printf(TEXT("Final defense    /    %s"),AreaName(Home,P.OutlandsReach));
        C.Hint=Site==Home?TEXT("Repel five waves, then defeat the last guardian."):
            TEXT("D-pad right or M    Set a course for C3.");
    }
    else if(Has(P.OutlandsTaken,Site))
    {
        const int32 Next=Suggested(P,Site);
        C.Goal=Valid(Next)?FString::Printf(TEXT("Next district    /    %s   %s"),*Grid(Next),AreaName(Next,P.OutlandsReach)):
            FString(TEXT("District secured."));
        C.Hint=Intercept(Site,P.OutlandsTaken,P.OutlandsRivals,false)?
            TEXT("Repel the rival fleet or plot a route with D-pad right / M."):
            TEXT("D-pad right or M    Plan a route to the next district.");
    }
    else if(Cleared==3)
    {
        C.Goal=TEXT("Orders complete    /    Waves and guardian");
        C.Hint=TEXT("Stand on the dock to start the defense.");
    }
    else
    {
        const EJob Kind=JobAt(P,Site);
        C.Goal=FString::Printf(TEXT("%s    /    %d of 3"),JobName(Kind),Cleared);
        C.Hint=JobHint(Kind,Cleared,0.f);
    }
    return C;
}
}
