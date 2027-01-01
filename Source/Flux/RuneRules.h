#pragma once
#include "EdgeArtsRules.h"

// The follow-up clock is transient. Damage, tags, hero credit and controller
// feedback use the same resolution as ordinary melee after a confirmed hit.
namespace RuneArms
{
enum EMove:int { Skip=16,Orbit,Cloud,Lamp,Line,Bell,Reel,Keel };
struct FRule
{
    float Seconds,Radius,Power,Block;
    int Limit;
};
inline constexpr float Stand=140.f,Pull=180.f,BossLimit=.012f;
inline constexpr FRule Table[]={
    {.53f,100.f,.84f,0.f,3},
    {.90f,325.f,.67f,0.f,5},
    {.65f,218.f,.93f,0.f,3},
    {1.2f,300.f,0.f,0.f,0},
    {2.f,0.f,0.f,.60f,0},
    {2.f,345.f,1.07f,.35f,4},
    {.29f,0.f,0.f,0.f,0},
    {.78f,223.f,.90f,0.f,4}
};
inline constexpr bool Valid(int Mode){return Mode>=Skip&&Mode<=Keel;}
inline constexpr bool Brace(int Mode){return Mode==Line||Mode==Bell;}
inline constexpr FRule Rule(const EdgeArts::FStroke& S)
{
    const int M=S.Mode();
    if(!S.Live()||!Valid(M))return {};
    auto R=Table[M-Skip];
    if(S.Path(0)){
        if(Brace(M))R.Seconds+=1.f;
        if(M==Cloud||M==Lamp)R.Radius+=90.f;
    }
    if(S.Counter())R.Power*=.91f;
    return R;
}
inline constexpr float After(float Incoming,float Fraction,bool Major)
{
    if(!(Incoming>0.f&&Incoming<1.e12f&&Fraction>0.f&&Fraction<1.f))return Incoming;
    return Incoming*(1.f-Fraction*(Major?.40f:1.f));
}
inline constexpr float Force(float Damage,float Maximum,bool Major)
{
    if(!(Damage>0.f&&Maximum>0.f))return 0.f;
    return Major&&Damage>Maximum*BossLimit?Maximum*BossLimit:Damage;
}
inline constexpr float Draw(float Distance)
{
    return Distance<Stand?0.f:Distance>Stand+Pull?Pull:Distance-Stand;
}
inline constexpr float Ease(float T){return T<=0.f?0.f:T>=1.f?1.f:T*T*(3.f-2.f*T);}
static_assert(EdgeArts::Forms==2*EdgeLaw::Families&&EdgeLaw::Classic*2==Keel+1&&sizeof(Table)/sizeof(FRule)==Keel-Skip+1);
static_assert(EdgeLaw::Dawnwheel*2==Skip&&EdgeLaw::Rook*2==Line&&EdgeLaw::Lash*2==Reel);
}
