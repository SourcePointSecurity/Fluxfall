#pragma once
#include <cstdint>
#include "ZephyrCards.h"

namespace Causeway
{
constexpr int First=Zephyr::Count,Total=18,Interval=First+Total,Count=Interval+12;
static_assert(First==162&&Interval==180&&Count==192);

// Draw a new card in each group of ten. One of each region per three
// groups, one of each authored layout per deck. Other draws walk the
// unmodified 1.2 deck in order. Never remap the seed used for construction.
inline int Inner(uint32_t Seed,int Wave)
{
    const uint32_t Campaign=Seed-uint32_t(Wave)*7919u;
    const int N=Wave>0?Wave-1:0,Deck=N/Interval,Index=N%Interval,Group=Index/10;
    const uint32_t Key=Whitecap::Mix(Campaign+0x11cd54ebu*uint32_t(Deck+1));
    const uint32_t Draw=Whitecap::Mix(Key+uint32_t(Group+1)*0x57511be1u);
    const int Insert=Deck==0&&Group==0?0:10*Group+2+int(Draw%6u);
    if(Insert==Index)
    {
        const int Biome=(int(Key%3u)+Group*((Key&32u)?1:2))%3;
        const uint32_t Order=Whitecap::Mix(Key+0x371ddc91u*uint32_t(1+Biome));
        return First+6*Biome+(int(Order%6u)+(Group/3)*((Order&32u)?1:5))%6;
    }
    const int Prior=Deck*First+Index-Group-(Index>Insert?1:0)+1;
    return Zephyr::Card(Campaign+uint32_t(Prior)*7919u,Prior);
}

// The first three assignments introduce bells, rail tactics, then classic
// exploration. Insert one rail visit per sixteen without shuffling the
// remaining 180 cards. Both 1.3 regions share the Causeway save stamp.
inline int Card(uint32_t Seed,int Wave)
{
    const uint32_t Campaign=Seed-uint32_t(Wave)*7919u;
    const int N=Wave>0?Wave-1:0,Deck=N/Count,Index=N%Count,Group=Index/16;
    const uint32_t Key=Whitecap::Mix(Campaign+0xf344fa89u*uint32_t(Deck+1));
    const uint32_t Draw=Whitecap::Mix(Key+uint32_t(Group+1)*0x765fd9fdu);
    const int Insert=Deck==0&&Group==0?1:16*Group+2+int(Draw%12u);
    if(Insert==Index)
    {
        const int Zone=(int(Key%3u)+Group*((Key&32u)?1:2))%3;
        const uint32_t Order=Whitecap::Mix(Key+0xb872dba9u*uint32_t(1+Zone));
        return Interval+4*Zone+((int(Order&3u)+(Group/3)*((Order&32u)?1:3))&3);
    }
    const int Prior=Deck*Interval+Index-Group-(Index>Insert?1:0)+1;
    return Inner(Campaign+uint32_t(Prior)*7919u,Prior);
}

// These shrines supply battle resources only. No item, XP or currency is
// farmable by respawning. The first bell unlocks both side bells. Either
// order pays the 3/3 reward. A fresh round needs real kills after the last.
constexpr int Refill=30,Full=7;
constexpr double Radius=235.;
struct FRun
{
    int Bits=0,LastKills=0;
    constexpr int Paid()const{return (Bits&1)+((Bits>>1)&1)+((Bits>>2)&1);}
    constexpr int Need(int Kills)const
    {
        if(Bits!=Full)return 0;
        const int Since=Kills>=LastKills?Kills-LastKills:0;
        return Since>=Refill?0:Refill-Since;
    }
    constexpr bool Live(int Index)const
    {
        return Index>=0&&Index<3&&!(Bits&(1<<Index))&&(!Index||(Bits&1));
    }
    constexpr bool Rearm(int Kills)
    {
        if(Bits!=Full||Need(Kills))return false;
        Bits=0;return true;
    }
    constexpr bool Enter(int Index,double XY2,double Z,int Kills)
    {
        if(!Live(Index)||!(XY2>=0.&&XY2<=Radius*Radius&&Z>=-30.&&Z<=290.)||Kills<0)return false;
        Bits|=1<<Index;
        if(Bits==Full)LastKills=Kills;
        return true;
    }
};
}
