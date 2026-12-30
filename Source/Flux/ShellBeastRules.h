#pragma once
#include "SaltVowRules.h"

// Decisions are pure functions of the district and reinforcement. A specialist
// takes a regular seat. It neither advances the loot stream nor adds a kill.
namespace ShellBeasts
{
enum EFamily:int {None,KilnCrab,Needletail};
constexpr unsigned Mix(unsigned V)
{
    V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;
    return V^(V>>16);
}
constexpr int Feature(unsigned Seed,int District,int Mode,int Round)
{
    if(District<1||(Mode!=0&&Mode!=1)||(Round!=2&&Round!=5&&Round!=8))return None;
    const unsigned Key=Mix(Seed^unsigned(District)*0xa1635b09u^unsigned(Mode)*417u);
    if(District>5&&Round!=2+3*int((Key>>3)%3u))return None;
    const unsigned Flip=Round==8?(Key>>6):Round==5?1:0;
    return (Key^Flip)&1u?Needletail:KilnCrab;
}
constexpr bool Ordinary(int Type){return Type==0||Type==1||Type==2||Type==4||Type==7||Type==9;}
constexpr bool Seat(int Type,int Variant,int Override,int Round,int Taken,int Left,int Quota)
{
    return Override<0&&!Variant&&Ordinary(Type)&&Taken!=Round&&Left>=2&&Left<=Quota-1;
}
constexpr float Range(int Family){return SaltVow::Kind(Family)?SaltVow::Style(Family).Reach:Family==KilnCrab?1680.f:2240.f;}
constexpr float Pace(int Family){return SaltVow::Kind(Family)?SaltVow::Style(Family).Speed:Family==KilnCrab?262.f:378.f;}
constexpr float Tell(int Family){return SaltVow::Kind(Family)?SaltVow::Style(Family).Wind:Family==KilnCrab?1.26f:1.08f;}
constexpr int Legs(int Family){return SaltVow::Kind(Family)?2:Family==KilnCrab?6:4;}
constexpr int Parts(int Family){return SaltVow::Kind(Family)?22:10+Legs(Family)*2;}
constexpr float Armor(int Family){return SaltVow::Kind(Family)?SaltVow::Style(Family).Base:Family==KilnCrab?496.f:374.f;}
constexpr float Exposure=1.48f;
constexpr float Stagger=.57f;
constexpr float Bonus=1.35f;
struct FShell
{
    int Family=None,Releases=0,Cracks=0,Denied=0;
    float Open=0.f,Shock=0.f,Time=0.f;
    bool Telling=false;
    bool Tight=false;
    constexpr void Advance(float Dt)
    {
        if(Dt>0.f){Open=Open>Dt?Open-Dt:0.f;Time+=Dt;}
    }
    constexpr void Begin(){Shock=0.f;Telling=true;}
    constexpr void End(bool Success)
    {
        if(!Telling)return;
        Telling=false;
        if(Success)++Releases;else ++Denied;
    }
    constexpr bool Hit(float Fraction,bool Crit,bool Primed,bool Stunned)
    {
        if(!Telling||!(Fraction>0.f))return false;
        Shock+=Fraction*(Primed?1.85f:1.f);
        const float Gate=Family==KilnCrab?.215f:.17f;
        if(!Crit&&!Stunned&&Shock<Gate)return false;
        Telling=false;++Cracks;Open=Exposure;Shock=0.f;
        return true;
    }
};
static_assert(Parts(KilnCrab)==22&&Parts(Needletail)==18);
static_assert(Feature(1,2,0,2)!=Feature(1,2,0,5)&&!Feature(1,4,2,8));
}

