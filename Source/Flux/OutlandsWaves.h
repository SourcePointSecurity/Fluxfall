#pragma once
#include "OutlandsCoast.h"

// The second atlas uses a different hand from the same shuffled deck, with
// the ferry approaches shifted west. The original fifty draws stay stable
// for existing profiles. Each atlas has its own independent region counter.
namespace Outland::Reaches
{
constexpr int Count=2;
constexpr int Districts=Sites*Count;
constexpr int Rotate(int Cycle,int Reach)
{
    const int Row=Region(Cycle);
    const int Paired=Row-Row%Zones+(Row%Zones+4)%Zones;
    return Reach?(Paired>LastCycle?Paired-Zones:Paired):Row;
}
constexpr int Tile(int Id,int Reach)
{
    const int N=Safe(Id);
    return Reach?N-N%Width+(N%Width+2)%Width:N;
}
constexpr uint32_t LocalSeed(uint32_t Seed,int Reach)
{
    return Reach?Seed^0x57618A31u:Seed;
}
constexpr int Coast(int Id,int Cycle,int Reach)
{
    return Water(Tile(Id,Reach),Rotate(Cycle,Reach));
}
constexpr EJob Order(uint32_t Seed,int Id,int Cycle,int Reach)
{
    if(!Reach)return Job(Seed,Id,Cycle);
    // The new home is an industrial yard. Shut down the three kilns.
    if(Id==Home)return EJob::Break;
    if(Id==Home+Shore)return EJob::Rescue;
    return Job(LocalSeed(Seed,Reach),Id,Cycle);
}
constexpr int Warden(int Id,int Cycle,int Reach)
{
    return Boss(Id,Reach?(Region(Cycle)+7)%15:Cycle);
}
static_assert(Districts==100&&Warden(Home,0,0)!=Warden(Home,0,1));
}

namespace Outland::Dockcraft
{
constexpr int Branches=3;
constexpr int Levels=6;
constexpr int Threshold(int Tier)
{
    constexpr int Marks[]={0,200,650,1650,4100,9000};
    return Marks[Tier<1?0:Tier>Levels?Levels-1:Tier-1];
}
constexpr int Rank(int XP)
{
    int Tier=1;
    while(Tier<Levels&&XP>=Threshold(Tier+1))++Tier;
    return Tier;
}
constexpr float Cooldown(int Path,int Tier)
{
    return (Path==1?10.f:Path==2?9.f:7.f)-(Tier>=5?2.f:0.f);
}
static_assert(Rank(0)==1&&Rank(199)==1&&Rank(650)==3&&Rank(9000)==Levels);
}

namespace Outland::Assault
{
constexpr int Ranks=12;
constexpr int Platoons=10;
constexpr int Waves(int Site,int Cycle,int Reach,bool Last)
{
    if(Last)return 5;
    const int Threat=Risk(Site);
    const int Count=2+(Threat>=1)+(Threat>=4)+(Reach!=0||Region(Cycle)>0);
    return Count>5?5:Count;
}
constexpr int Strength(int Site,int Cycle,int Reach,bool Last,int Wave)
{
    const int Size=3+Wave+(Risk(Site)+1)/2+(Reach!=0)+(Region(Cycle)>0)+(Last?3:0);
    return Size>Ranks?Ranks:Size;
}
constexpr int Detachment(uint32_t Seed,int Site,int Cycle,int Reach,int Wave)
{
    if(Site==Home&&Cycle==0&&!Reach&&Wave<=2)return Wave-1;
    // Coprime stride prevents consecutive waves from repeating a squad.
    const uint32_t Key=Reaches::LocalSeed(Seed,Reach);
    const int Start=int((Key%997u+uint32_t(Safe(Site))*13u+uint32_t(Region(Cycle))*37u)%Platoons);
    return (Start+(Wave-1)*((Key&8u)?7:3))%Platoons;
}
constexpr int ClassAt(int Group,int I)
{
    // Standard host IDs only. The front pair enter first. Specialist and
    // airborne squads support them from the wings. No guardian IDs here.
    constexpr int Units[Platoons][Ranks]={
        {0,1,3,0,1,4,9,3,18,1,0,20},
        {1,0,3,1,4,0,7,8,1,17,3,19},
        {2,0,4,1,0,2,4,16,9,15,1,10},
        {8,1,3,17,0,20,8,3,17,1,19,20},
        {7,1,16,4,1,18,20,3,10,0,15,7},
        {9,0,1,19,15,4,2,9,0,3,16,1},
        {15,16,8,0,4,7,1,2,20,18,9,3},
        {17,3,19,8,18,20,1,7,19,8,3,4},
        {1,18,9,1,7,4,10,0,15,8,16,2},
        {0,3,4,16,7,1,2,18,8,20,19,10}
    };
    return Group<0||Group>=Platoons||I<0||I>=Ranks?1:Units[Group][I];
}
constexpr int Bearing(uint32_t Seed,int Site,int Cycle,int Reach,int Wave)
{
    const auto Key=Reaches::LocalSeed(Seed,Reach);
    return int(((Key>>5u)+uint32_t(Safe(Site))*7u+uint32_t(Region(Cycle))+
        uint32_t(Wave-1)*((Key&64u)?1u:3u))%4u);
}
constexpr float Lead(int Site,int Reach,bool Last)
{
    return Last?2.35f:(!Reach&&Site==Home?3.f:Reach?2.25f:2.65f);
}
constexpr float Breather=2.f;
static_assert(Waves(Home,0,0,false)==2&&Strength(Home,0,0,false,2)==5);
static_assert(Waves(49,2,1,true)==5&&Strength(49,2,1,true,5)==Ranks);
}
