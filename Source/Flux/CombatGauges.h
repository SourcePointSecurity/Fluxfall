#pragma once

// Pure presentation rules, shared by the first-person and cover HUDs.
// History is anchored at the incoming hit. Healing, re-equipping armor or
// receiving fresh shields must never make the damage trace grow.
namespace CombatGauges
{
constexpr float Unit(float Amount)
{
    return !(Amount>0.f)?0.f:Amount>=1.f?1.f:Amount;
}
constexpr float Fraction(float Value,float Cap)
{
    return Cap>0.f?Unit(Value/Cap):0.f;
}
constexpr float Blend(float Phase)
{
    const float T=Unit(Phase);
    return T*T*(3.f-2.f*T);
}
struct FVitals
{
    float Health=0,Barrier=0,Damage=0,Absorbed=0,Opacity=0;
    bool Critical=false;
};

constexpr FVitals Vitals(float HP,float MaxHP,float Shield,float PriorHP,float PriorShield,
                         float Seconds,bool Reduced=false)
{
    FVitals V;
    V.Health=Fraction(HP,MaxHP);
    V.Barrier=Fraction(Shield,MaxHP);
    V.Critical=V.Health>0.f&&V.Health<.32f;
    // Never project a red bar onto a lethal hit or a respawn.
    if(!(HP>0.f&&MaxHP>0.f&&Seconds>=0.f&&Seconds<.84f))return V;
    const float Left=1.f-Blend((Seconds-.19f)/.65f);
    const float Width=Reduced?1.f:Left;
    V.Damage=Unit(Fraction(PriorHP,MaxHP)-V.Health)*Width;
    V.Absorbed=Unit(Fraction(PriorShield,MaxHP)-V.Barrier)*Width;
    V.Opacity=Reduced?.72f*Left:1.f-Blend((Seconds-.49f)/.35f);
    return V;
}

enum class EReserve:unsigned char { Loaded, Low, Empty, Cycling };
struct FMagazine
{
    EReserve State=EReserve::Loaded;
    float Fill=0;
    int Tenths=0;
    // The notch marks the last fifth of magazines with five or more
    // rounds. A single-shot launcher never warns on a full chamber.
    float Notch=0;
};

constexpr FMagazine Weapon(int Ammo,int Capacity,float Reload,float Duration)
{
    FMagazine Clip;
    if(Capacity<=0){Clip.State=EReserve::Empty;return Clip;}
    if(Reload>0.f){
        Clip.State=EReserve::Cycling;
        Clip.Fill=Duration>0.f?1.f-Fraction(Reload,Duration):0.f;
        const float Time=Reload<99.9f?Reload*10.f:999.f;
        Clip.Tenths=int(Time)+int(float(int(Time))<Time);
        return Clip;
    }
    const int Threshold=Capacity/5;
    Clip.State=Ammo<=0?EReserve::Empty:Ammo<=Threshold?EReserve::Low:EReserve::Loaded;
    Clip.Notch=float(Threshold)/float(Capacity);
    Clip.Fill=Fraction(float(Ammo),float(Capacity));
    return Clip;
}
}
