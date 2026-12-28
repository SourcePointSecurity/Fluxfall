#pragma once
#include "ZephyrCards.h"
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
    P.UndertowWave=P.LongreachWave=P.WhitecapWave=P.RailheadWave=P.SkyvaultWave=P.CisternWave=P.CanopyWave=P.ZephyrWave=0;
}
inline int Sector(int Seed,int Plan)
{
    // An end-of-chapter warden owns a separate court. The district at
    // that deck index only exists as scenery on a later regular visit.
    if(Plan<0||Plan>=Zephyr::Count)return 0;
    for(int Wave=1;Wave<=Zephyr::Count*8;++Wave)
        if(Zephyr::Card(uint32(Seed)+uint32(Wave)*7919u,Wave)==Plan&&
           FluxRun::SummitSlot(Seed,Wave)==INDEX_NONE)return Wave;
    return 0;
}
}
