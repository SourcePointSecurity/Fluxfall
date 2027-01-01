#pragma once
#include "BreakshoreRules.h"
#include "Progress.h"
#include "Campaign.h"

// Historical camera and art acceptance tests deliberately replay their
// original profiles. Live gameplay tests locate their assigned card instead.
namespace PolarGallery
{
inline void Restore44(UFluxSave& P)
{
    P.CacheMask=0;
    P.CacheWave=P.DistrictWave=P.HighlineWave=P.DriftWave=P.RelayfallWave=P.Wave;
    P.StormRosterWave=P.CarillonRosterWave=P.RootwakeRosterWave=P.Wave;
    P.UndertowWave=P.LongreachWave=P.WhitecapWave=P.RailheadWave=P.SkyvaultWave=P.CisternWave=P.CanopyWave=P.ZephyrWave=P.CausewayWave=0;
    // A trial may already have opened the same wave on the current deck.
    // An old profile has no stamp for the replacement regional scenery.
    P.BreakshoreWave=P.RainfrontWave=P.WildcoastWave=0;
}
// The last 192-card save before regional variants still has the old studios.
inline void RestoreBeforeRegions(UFluxSave& P)
{
    Restore44(P);
    P.UndertowWave=P.LongreachWave=P.WhitecapWave=P.RailheadWave=P.SkyvaultWave=P.CisternWave=P.Wave;
    P.CanopyWave=P.ZephyrWave=P.CausewayWave=P.SummitRosterWave=P.Wave;
}
inline void Restore192(UFluxSave& P)
{
    RestoreBeforeRegions(P);
    P.WildcoastWave=P.Wave;
}
inline int Sector(int Seed,int Plan,bool Prior=false)
{
    // An end-of-chapter warden owns a separate court. The district at
    // that deck index only exists as scenery on a later regular visit.
    if(Plan<0||Plan>=(Prior?Causeway::Count:Breakshore::Count))return 0;
    for(int Wave=1;Wave<=Breakshore::Count*12;++Wave)
        if((Prior?Causeway::Card:Breakshore::Card)(uint32(Seed)+uint32(Wave)*7919u,Wave)==Plan&&
           FluxRun::SummitSlot(Seed,Wave)==INDEX_NONE)return Wave;
    return 0;
}
}
