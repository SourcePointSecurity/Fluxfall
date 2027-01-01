#pragma once
#include "CrewRules.h"

// World-space measurements in cm. Hit tests, trajectory art and the
// deterministic study use the same time parameter and aperture.
namespace OperatorShapes
{
using F=OperatorRules::ESkill;
constexpr double Bound(double N,double A=0.,double B=1.){return N<A?A:N>B?B:N;}
constexpr int Sign(int I){return (I&1)?1:-1;}
constexpr bool FreeHand(F Form)
{
    return !OperatorRules::Anchored(Form)&&Form!=F::Mines&&Form!=F::Hook&&Form!=F::Comb;
}
constexpr double Width(const Crew::FCast& K,int I)
{
    const auto Skill=OperatorRules::At(K.Hero).Form;
    const double P=OperatorRules::Phase(I,K.Shots);
    if(Skill==F::Piston)return K.Radius*(.48+.52*P);
    if(Skill==F::Venom)return K.Radius*(.59+.41*P);
    if(Skill==F::Bloom&&I+1==K.Shots)return K.Radius*1.41;
    if(Skill==F::Drill&&I+1==K.Shots)return K.Radius*1.82;
    return K.Radius;
}
constexpr double Wing(const Crew::FCast& K,int I)
{
    // A signed far-end offset, with a fixed lane for the last cut.
    const auto Skill=OperatorRules::At(K.Hero).Form;
    if(Skill==F::Shears)return I+1==K.Shots?0.:Sign(I)*.74*K.Radius;
    if(Skill==F::Relay)return Sign(I)*.82*K.Radius;
    if(Skill==F::Lances)return (I%3-1)*1.89*K.Radius;
    return 0.;
}
constexpr double Twist(const Crew::FCast& K,int I)
{
    return 34.+360.*I/(K.Shots>2?K.Shots-1:1);
}
constexpr double Offset(const Crew::FCast& K,int I)
{
    const auto Skill=OperatorRules::At(K.Hero).Form;
    if(Skill==F::Flare)return K.Radius*.87*(1.-OperatorRules::Phase(I,K.Shots));
    if(Skill==F::Bloom)return I+1==K.Shots?0.:K.Radius*.94;
    if(Skill==F::Orbit)return 127.+(K.Range-127.)*OperatorRules::Phase(I,K.Shots);
    return 0.;
}
constexpr double Cone(const Crew::FCast& K,int I,double Along)
{
    const auto Skill=OperatorRules::At(K.Hero).Form;
    const double Phase=K.Range>0?Bound(Along/K.Range):0.;
    const double WidthAt=Width(K,I);
    if(Skill==F::Venom)return WidthAt*(.40+1.17*Phase);
    if(Skill==F::Eclipse)return WidthAt*(.95+1.52*Phase);
    return WidthAt*(.62+.54*Phase);
}
constexpr double Travel(const Crew::FCast& K,double Time)
{
    const auto& P=OperatorRules::At(K.Hero);
    if(K.Interval<=0||K.Shots<=0)return 0.;
    return Bound((Time-P.Charge+K.Interval)/(K.Shots*K.Interval));
}
constexpr double Leg(const Crew::FCast& K,int I)
{
    return K.Shots>0?Bound(double(I+1)/K.Shots):0.;
}
constexpr double Charge(const Crew::FCast& K,double Time)
{
    const auto& P=OperatorRules::At(K.Hero);
    const double T=P.Charge<.0001?1.:Bound(Time/P.Charge);
    return T*T*(3.-2.*T);
}
constexpr double Scope(const Crew::FCast& K)
{
    switch(OperatorRules::At(K.Hero).Form)
    {
        case F::Hook:return K.Radius;
        case F::Rivet:return K.Radius*1.33;
        case F::Wire:return K.Radius*.81;
        case F::Mirror:return K.Radius*.71;
        case F::Glass:return K.Radius*1.05;
        case F::Drone:return K.Radius*2.41;
        case F::Comb:return K.Radius*.85;
        default:return 112.;
    }
}
inline double Threshold(const Crew::FCast& K,double Distance)
{
    // A distant lock stays precise. Lateral tolerance widens nearby.
    const double Depth=Bound(Distance,330.,1000000.);
    const double Ratio=Scope(K)/Depth;
    return 1./std::sqrt(1.+Ratio*Ratio);
}
constexpr float LastBonus(const Crew::FCast& K,int I,bool Core,bool Charged)
{
    const auto Form=OperatorRules::At(K.Hero).Form;
    if(Form==F::Glass&&Charged)return 1.46f;
    if(Form==F::Breakwater&&Charged)return 1.42f;
    if(Form==F::Convoy&&Charged)return 1.27f;
    if(Form==F::Scissor&&Core)return 1.54f;
    if(Form==F::Bell&&Core)return 1.31f;
    if(Form==F::Still&&Core&&I+1==K.Shots)return 1.51f;
    return OperatorRules::Flash(Form,I,K.Shots);
}
}
