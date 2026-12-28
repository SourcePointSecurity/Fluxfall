#pragma once
#include "StrongholdRules.h"

namespace Prizewind
{
template<class S> constexpr bool Milestone(const S& P)
{
    return P.JourneyId==1&&P.Wave>=24&&P.Wave%Driftbound::Length==0&&
           P.TrekHall==Driftbound::Hall(P.Wave)&&Driftbound::Route(P.TrekLane);
}
constexpr int Floor(int Level,int Stamps)
{
    if(Stamps<1)return 0;
    const int Rank=Level>=750?9:Level>=500?8:Level>=300?7:Level>=180?6:Level>=90?5:4;
    return Rank+(Stamps>=2?1:0);
}
enum class ETool : unsigned char { Bellows, Shuttle, Turnkey };
constexpr ETool Deal(unsigned Seed,int Wave,int Round)
{
    // A stable three-chapter rotation. Neither death nor switching routes rerolls the pair.
    const unsigned Offset=(Seed^(Seed>>13))%3u;
    const unsigned Index=unsigned(Wave/Driftbound::Length)+Offset;
    return ETool((Index+unsigned(Round))%3u);
}
struct FPress
{
    bool Active=false,InPlay=false,Done=false;
    ETool Tool=ETool::Bellows;
    int Stamps=0,Offered=0,Hits=0;
    float First=0;
    constexpr void Start(ETool Kind)
    {
        if(!Active||InPlay||Offered>=2)return;
        Tool=Kind;Done=false;InPlay=true;Hits=0;++Offered;
    }
    constexpr void Travel(double Across)
    {
        if(InPlay&&Tool==ETool::Shuttle&&(Across<=-210.||Across>=210.))Done=true;
    }
    constexpr void Hit(float Now,bool Clear)
    {
        if(!InPlay||Done)return;
        if(Tool==ETool::Bellows)Done=Clear;
        if(Tool!=ETool::Turnkey)return;
        if(!Hits){Hits=1;First=Now;}
        else if(Now-First>=.16f){Hits=2;Done=true;}
    }
    constexpr bool Close(bool Clean,bool Interrupted)
    {
        if(!InPlay)return false;
        InPlay=false;
        if(!Clean||(!Interrupted&&!Done))return false;
        ++Stamps;
        return true;
    }
};
}
