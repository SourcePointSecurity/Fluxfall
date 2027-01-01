#pragma once
#include "EdgeLaw.h"

// Pure envelopes for XInput's two physical motors. Times in seconds. The
// short high-frequency edge and the weight of a hit decay separately.
namespace ArsenalFeel
{
struct FPair
{
    float Low=0,High=0,Body=0,Edge=0;
    constexpr bool Any()const{return Low>0||High>0;}
};
constexpr float Limit(float Value,float Min,float Max)
{
    return Value>=Min?(Value<=Max?Value:Max):Min;
}
constexpr FPair Scale(FPair In,float Level)
{
    const float Gain=Limit(Level,0.f,1.f);
    return {Limit(In.Low,0.f,1.f)*Gain,Limit(In.High,0.f,1.f)*Gain,
            Limit(In.Body,0.f,.18f),Limit(In.Edge,0.f,.12f)};
}
constexpr FPair Shot(float Interval,int Pellets,float Force,float Duration,bool Heavy,bool Last)
{
    const float Period=Limit(Interval,.035f,2.f);
    const float Slow=Limit((Period-.07f)/.51f,0.f,1.f);
    const float Spread=Limit((Pellets-1)*.021f,0.f,.14f);
    const float Power=Limit(Force,.08f,1.f);
    const float Mass=Limit(.085f+Power*.39f+Slow*.25f+Spread+(Heavy?.16f:0.f),.12f,.92f);
    const float Snap=Limit(.19f+Power*.59f+Spread*.23f+(Last?.14f:0.f),.20f,.94f);
    // Even rapid guns get a quiet interval before the next shot. A fixed
    // minimum keeps the event visible to a gamepad at ordinary frame rates.
    const float Body=Limit(Duration*.88f+.015f+Slow*.022f,.022f,Limit(Period*.60f,.022f,.142f));
    const float Edge=Limit(Body*.57f+(Last?.015f:0.f),.020f,Limit(Period*.53f,.020f,.079f));
    return {Mass,Snap,Body,Edge};
}
enum class EContact:unsigned char { Miss, Cover, Machine, Parry, Hit };
constexpr FPair Blade(int Item,EContact Contact,bool Heavy,bool Technique,bool Counter,bool Critical)
{
    if(!EdgeLaw::Valid(Item)||Contact==EContact::Miss)return {};
    if(Contact==EContact::Cover)return {.09f,.18f,.040f,.028f};
    if(Contact==EContact::Machine)return {.16f,.25f,.051f,.033f};
    if(Contact==EContact::Parry)return {.27f,.65f,.073f,.045f};
    // A foil or a pair of shears answers with a crisp edge. Impact tools
    // carry more low-frequency weight through the recovery of the swing.
    constexpr float Weight[]={
        .42f,.98f,.34f,.71f,.48f,.31f,.64f,.88f,.57f,.62f,.92f,.28f,
        .22f,.26f,.66f,.82f,.44f,.72f,.60f,.36f,.51f,.93f,.80f,.15f,
        .94f,.69f,.55f,.52f,.37f,.78f
    };
    static_assert(sizeof(Weight)/sizeof(*Weight)==EdgeLaw::Families);
    const float Mass=Weight[EdgeLaw::Family(Item)];
    const float Low=.15f+Mass*.46f+(Heavy?.16f:0.f)+(Technique?.08f:0.f);
    const float High=.41f+(1.f-Mass)*.19f+(Critical?.12f:0.f)+(Counter?.16f:0.f)+(Technique?.05f:0.f);
    return {Low,High,.048f+Mass*.038f+(Heavy?.028f:0.f)+(Technique?.017f:0.f),Counter?.059f:.036f};
}
struct FRoute
{
    bool Centered=false,Pad=false;
    void Read(bool Ready,bool Idle,bool ControllerAttack,bool DesktopAttack,bool Stick,bool Keys)
    {
        if(!Ready){Centered=Pad=false;return;}
        if(!Centered){Centered=Idle;Pad=false;return;}
        if(DesktopAttack)Pad=false;
        else if(ControllerAttack)Pad=true;
        else if(Keys)Pad=false;
        else if(Stick)Pad=true;
    }
    bool Send(bool VerifiedDevice,bool Muted,bool Synthetic)const
    {
        return Centered&&Pad&&VerifiedDevice&&!Muted&&!Synthetic;
    }
};
}
