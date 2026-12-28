#pragma once
#include "SkyCards.h"

namespace Waterway
{
constexpr int First=128,Total=10,Count=First+Total;
static_assert(First==Skyvault::Count);

// Insert ten alternating chambers into the existing sequence. Only the
// card lookup is compacted, never the physical layout's RNG or save key.
inline int Card(uint32_t Seed,int Wave)
{
    const uint32_t Campaign=Seed-uint32_t(Wave)*7919u;
    const int N=Wave>0?Wave-1:0;
    const int Deck=N/Count,Index=N%Count;
    const uint32_t Key=Whitecap::Mix(Campaign+0xe16b4abdu*uint32_t(Deck+1));
    int Prior=0;
    for(;Prior<Total;++Prior)
    {
        const int Slot=2+Prior*Count/Total+int((Key>>(3*Prior))&7u);
        if(Index<Slot)break;
        if(Index!=Slot)continue;
        const int Region=(Prior+int((Key>>30)&1))%2;
        const uint32_t Group=Whitecap::Mix(Key+0xa5198325u*(Region+1));
        return First+5*Region+(int(Group%5)+Prior/2*(1+int((Group>>6)%4)))%5;
    }
    const int Old=Deck*First+Index-Prior+1;
    return Skyvault::Card(Campaign+uint32_t(Old)*7919u,Old);
}
}
