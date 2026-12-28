#pragma once
#include "CisternCards.h"

// One of each card in every 150. Keep the old draw order when skipping
// the twelve new slots. The compacted seed never reaches the level builder.
namespace Glasshouse
{
constexpr int First=Waterway::Count,Total=12,Count=First+Total;
inline int Card(uint32_t Seed,int Wave)
{
    const uint32_t Campaign=Seed-uint32_t(Wave)*7919u;
    const int N=Wave>0?Wave-1:0;
    const int Deck=N/Count,Index=N%Count;
    const uint32_t Key=Whitecap::Mix(Campaign+0x7929be41u*uint32_t(Deck+1));
    int Skip=0;
    for(;Skip<Total;++Skip)
    {
        const uint32_t Pick=Whitecap::Mix(Key+0x83a2bf2du*uint32_t(Skip));
        const int Slot=3+Skip*Count/Total+int(Pick&7u);
        if(Index<Slot)break;
        if(Index!=Slot)continue;
        const int Biome=(int(Key%4)+Skip*(Key&4u?3:1))%4;
        const uint32_t Group=Whitecap::Mix(Key+0xfc974281u*(Biome+1));
        return First+Biome*3+(int(Group%3)+(Skip/4)*(1+int((Group>>9)&1)))%3;
    }
    const int Prior=Deck*First+Index-Skip+1;
    return Waterway::Card(Campaign+uint32_t(Prior)*7919u,Prior);
}
}
