#pragma once
#include "LifelineRules.h"

// Policies shared by live squad combat and the headless campaign audit.
// A route determines its difficulty before deployment. Buying a better gun
// or landing more critical hits cannot cause a tougher counter-wave.
namespace LifelineOps
{
namespace PatrolRules
{
constexpr int TierAt(int Wave)
{
    return Wave<3?0:Wave<6?1:Wave<10?2:Wave<25?3:Wave<60?4:5;
}
constexpr int Posts(int Wave){return Wave<5?0:Wave<10?1:2;}
constexpr float TroopScale(int Tier)
{
    constexpr float Values[]={1.f,1.16f,1.42f,1.83f,2.17f,2.56f};
    return Values[Tier];
}
constexpr float LeaderScale(int Tier)
{
    constexpr float Values[]={1.f,1.18f,1.40f,1.82f,2.08f,2.34f};
    return Values[Tier];
}
constexpr float TeamScale(int Tier,int Role,bool Important)
{
    if(!Tier)return 1.f;
    const float Rise=Role==0?.36f:Role==1?.51f:.47f;
    return (1.f+Tier*Rise)*(Important?1.38f:1.f);
}
constexpr float Net(int Active,bool Critical,bool Disrupted)
{
    // Even two conductors never confer invulnerability. A headshot
    // penetrates part of the protection and a disruption weakens it again.
    const int N=Active<1?0:Active>2?2:Active;
    return 1.f-N*(Critical?.22f:.37f)*(Disrupted?.5f:1.f);
}
constexpr bool Live(bool ClearPath,double DistanceSquared,float Stun,float Mark,float Break)
{
    return ClearPath&&DistanceSquared<=2350.*2350.&&Stun<=0&&Mark<=0&&Break<=0;
}
constexpr bool Ease(int Standing,float Health,bool Recovering)
{
    return Standing<=1||Health<.31f||Recovering;
}
enum class EPattern : unsigned char { Column, Cross, Pincer, Boarding };
constexpr EPattern Pattern(int Wave,int Group,bool Docked,bool Aggressive)
{
    if(Wave<3||Group==0)return EPattern::Column;
    if(Docked&&Wave>=5)return EPattern::Boarding;
    if(Aggressive)return EPattern::Pincer;
    if((Group+Road::Front(Wave))%3!=0)return EPattern::Column;
    return Road::Rule(Wave)==Road::Crossfire||Group%2?EPattern::Cross:EPattern::Pincer;
}
constexpr int BodyCount(int Tier,int Base,bool Hard,bool Relief,bool Lift)
{
    if(!Tier)return Base;
    if(Relief)return Base>1?2:1;
    const int Extra=Tier<2?int(Hard):Tier<4?1:1+int(Hard||Lift);
    return Base+Extra;
}
constexpr float Gap(int Tier,int Group,bool Relief,bool Dock)
{
    if(!Tier)return 1.f;
    if(Relief)return 1.48f;
    if(Dock)return Tier>=3?.97f:1.08f;
    // Telegraph, quick follow-up, then a chance to reload and call support.
    return Group%3==0?.75f:Group%3==1?1.26f:.99f;
}
constexpr float LungeTime=.76f;
constexpr float Warning(int Tier){return Tier<3?1.83f:Tier<5?1.68f:1.54f;}
constexpr float Sprint(float Part)
{
    return Part<=0?0.f:Part>=1?1.f:Part*Part*(3.f-2.f*Part);
}
}
}
