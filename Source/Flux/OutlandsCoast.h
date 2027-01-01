#pragma once

#include "OutlandsAtlas.h"
#include "BreakshoreRules.h"

namespace Outland
{
constexpr int Zones=Breakshore::Count/Sites;
static_assert(Breakshore::Count==Zones*Sites&&Zones==9&&Breakshore::Courses==Zones+1);

// The center ferry has matching sea approaches on both shores. Three
// secondary harbors carry the spare course of each kind every nine regions.
constexpr int Water(int Site,int Cycle)
{
    const int Row=Region(Cycle)%Zones;
    if(Site==Home||(Site==21&&Row==0))return Breakshore::Strand;
    if(Site==22||(Site==23&&Row==3))return Breakshore::Offshore;
    if(Site==27||(Site==28&&Row==6))return Breakshore::Delta;
    return Breakshore::Inland;
}

// Only built on crossing. Deal from four disjoint queues to guarantee
// a beach, an open-ocean rig and a tidal delta on every atlas without
// replacing a single one of the 450 underlying campaign draws.
struct FShoreMap
{
    int Ticket[Breakshore::Count]{};
    explicit FShoreMap(uint32_t Seed,int Cycle)
    {
        const int Base=(Region(Cycle)/Zones)*Breakshore::Count;
        int Waterways[3][Breakshore::Courses]{},Tail[3]{},Front[3]{};
        int Inland[Breakshore::Count]{},Count=0,Next=0;
        for(int N=1;N<=Breakshore::Count;++N)
        {
            const int Wave=Base+N;
            const int Kind=Breakshore::Coast(Breakshore::Card(Seed+7919u*uint32_t(Wave),Wave));
            if(Kind==0)Inland[Count++]=Wave;
            else if(Tail[Kind-1]<Breakshore::Courses)Waterways[Kind-1][Tail[Kind-1]++]=Wave;
        }
        for(int Row=0;Row<Zones;++Row)
        {
            for(int Site=0;Site<Sites;++Site)
            {
                const int Kind=Water(Site,Row);
                int& Value=Ticket[Card(Site,Row)-1];
                Value=Kind?Waterways[Kind-1][Front[Kind-1]++]:Inland[Next++];
                if(Value<=0)Value=Base+Card(Site,Row);
            }
        }
    }
    int Draw(int Site,int Cycle)const
    {
        return Ticket[Card(Site,Region(Cycle)%Zones)-1];
    }
};
}
