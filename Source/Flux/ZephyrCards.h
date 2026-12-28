#pragma once
#include "FurnaceCards.h"

namespace Zephyr
{
constexpr int First=Glasshouse::Count, Total=12, Count=First+Total;
static_assert(First==150&&Count==162);

// One draw of every existing card in its former relative order plus four
// visits to each new region. Only the selector sees the compacted seed.
inline int Card(uint32_t Seed,int Wave)
{
    const uint32_t Campaign=Seed-uint32_t(Wave)*7919u;
    const int N=Wave>0?Wave-1:0;
    const int Deck=N/Count,Index=N%Count;
    const uint32_t Key=Whitecap::Mix(Campaign+0xa59709edu*uint32_t(Deck+1));
    int Skip=0;
    for(;Skip<Total;++Skip)
    {
        const uint32_t Pick=Whitecap::Mix(Key+0x918a1065u*uint32_t(Skip+1));
        const int Slot=3+Skip*Count/Total+int(Pick%8);
        if(Index<Slot)break;
        if(Index!=Slot)continue;
        const int Region=(int(Key%3)+Skip*((Key&4u)?2:1))%3;
        const uint32_t Group=Whitecap::Mix(Key+0xac509d01u*(Region+1));
        return First+Region*4+((int(Group&3u)+(Skip/3)*(Group&16u?3:1))&3);
    }
    const int Prior=Deck*First+Index-Skip+1;
    return Glasshouse::Card(Campaign+uint32_t(Prior)*7919u,Prior);
}
}
