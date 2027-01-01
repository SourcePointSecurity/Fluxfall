#pragma once
#include "OutlandsAtlas.h"

// A rival claim lives on a completed order marker. The profile only persists
// wins, so an interrupted attempt never steals an order, a dock or a cache.
namespace Outland
{
constexpr int Fleets=6;
constexpr int Fleet(uint32_t Seed,int Id,int Cycle)
{
    return (int(Seed%Fleets)+Safe(Id)%Shore+int(Id>=Shore)*3+Region(Cycle)*5)%Fleets;
}
constexpr int PrizeSite(uint32_t Seed,int Id,int Cycle)
{
    return (int((Seed>>4)%3u)+Safe(Id)/Width+2*(Safe(Id)%Width)+Region(Cycle))%3;
}
constexpr bool Intercept(int Id,int64_t Taken,int64_t Repelled,bool Final)
{
    return Has(Taken,Id)&&!Has(Repelled,Id)&&!(Final&&Id==Home);
}
constexpr int Watch(int Id,int64_t Taken,int64_t Repelled)
{
    return Neighbors(Id,Bits(Repelled)&Bits(Taken));
}
constexpr float GuardShare(int SafePorts,int Watchers)
{
    return .055f*SafePorts+.025f*Watchers;
}
struct FRaceClock
{
    float Remaining=0,Total=0,Jammed=0,Scan=0,Cool=0;
    int Blocks=0;
    bool Running=false,Warning=false,Pending=false;
    constexpr void Start(int Danger,int Outposts)
    {
        Running=true;
        Warning=Pending=false;
        Blocks=0;
        Remaining=Total=39.f-1.5f*Danger+1.5f*Outposts;
        Jammed=Cool=0.f;
        Scan=5.f;
    }
    constexpr void Block()
    {
        if(Running&&Jammed<=0.f&&Blocks<3)Pending=true;
    }
    constexpr bool Interrupt()
    {
        if(!Pending||!Running)return false;
        Pending=Warning=false;
        ++Blocks;
        Jammed=3.5f;
        Scan=4.25f;
        return true;
    }
    constexpr bool Tick(float Dt)
    {
        if(Dt<=0.f)return false;
        if(!Running)
        {
            Cool=Cool>Dt?Cool-Dt:0.f;
            return false;
        }
        const float Held=Jammed<Dt?Jammed:Dt;
        Jammed-=Held;
        Remaining-=Dt-Held;
        Scan-=Dt-Held;
        return Remaining<=0.f;
    }
    constexpr void Stop(bool Won)
    {
        Running=Warning=Pending=false;
        Remaining=Jammed=Scan=0.f;
        Cool=Won?0.f:14.f;
    }
};
static_assert(Intercept(49,Bit(49),0,false)&&!Intercept(Home,All,0,true));
static_assert(Watch(Home,All,All)==4&&PrizeSite(7,24,1)<3);
}
