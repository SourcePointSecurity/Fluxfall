#pragma once
#include "RailCards.h"

namespace Skyvault
{
constexpr int First=104,Total=24,Count=128;
static_assert(First==Railhead::Count&&Total+First==Count);

// Keep the previous 104-card stream intact. Put six excursions into each
// 32-sector window, spanning all four regions before revisiting a region.
inline int Card(uint32_t Seed,int Wave)
{
    const uint32_t Campaign=Seed-uint32_t(Wave)*7919u;
    const int N=Wave>0?Wave-1:0;
    const uint32_t Cycle=Whitecap::Mix(Campaign+0x4ef527f3u*(1+N/Count));
    const int Quarter=(N/32)%4;
    const uint32_t Key=Whitecap::Mix(Cycle+0xa731274du*(Quarter+1));
    const int I=N%32;
    int Before=0;
    for(;Before<6;++Before)
    {
        const int Slot=2+Before*5+int((Key>>(Before*5))&3u);
        if(I<Slot)break;
        if(I==Slot)
        {
            const int Index=Quarter*6+Before;
            const int Region=(int(Cycle%4)+Index*(Cycle&8u?1:3))%4;
            int Perm[]={0,1,2,3,4,5};
            uint32_t Shuffle=Whitecap::Mix(Cycle+0x7e85b9c3u*(1+Region));
            for(int K=5;K>0;--K)
            {
                Shuffle=Whitecap::Mix(Shuffle+0x9e3779b9u);
                const int Other=int(Shuffle%uint32_t(K+1));
                const int Temp=Perm[K];Perm[K]=Perm[Other];Perm[Other]=Temp;
            }
            return First+6*Region+Perm[Index/4];
        }
    }
    const int Earlier=(N/32)*26+I-Before+1;
    return Railhead::Card(Campaign+uint32_t(Earlier)*7919u,Earlier);
}
}
