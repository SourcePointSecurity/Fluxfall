#pragma once
#include "WhitecapRules.h"

namespace Railhead
{
constexpr int First=80,Total=24,Count=First+Total;
inline int Card(uint32_t LayoutSeed,int Wave)
{
    // Interleave six visits to each region before repeating any site.
    // Removing these 24 slots recovers the exact previous 80-card order.
    const uint32_t Campaign=LayoutSeed-uint32_t(Wave)*7919u;
    const int N=Wave>0?Wave-1:0;
    const uint32_t Deck=Whitecap::Mix(Campaign+0x67bd126du*(1+N/Count));
    const uint32_t Key=Whitecap::Mix(Deck+0x903170d1u*(1+(N/26)%4));
    const int I=N%26;
    int J=0;
    for(;J<6;++J)
    {
        const int Slot=2+J*4+int((Key>>(J*4))%3u);
        if(I<Slot)break;
        if(I==Slot)
        {
            const int Visit=(N/26%4)*6+J;
            const int Region=(int(Deck%4)+(Deck&4u?1:3)*Visit)%4;
            int Pool[6]={0,1,2,3,4,5};
            uint32_t Order=Whitecap::Mix(Deck+0x21fae48du*(1+Region));
            for(int K=5;K>0;--K)
            {
                Order=Whitecap::Mix(Order+0x7d42f559u);
                const int L=int(Order%uint32_t(K+1));
                const int A=Pool[K];Pool[K]=Pool[L];Pool[L]=A;
            }
            return First+6*Region+Pool[Visit/4];
        }
    }
    const int Earlier=N/26*20+(I-J)+1;
    return Whitecap::Card(Campaign+uint32_t(Earlier)*7919u,Earlier);
}
}
