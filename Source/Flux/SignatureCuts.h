#pragma once
#include "VocationRules.h"
#include "EdgeLaw.h"
#include <cmath>

// Direction for full-length signature demonstrations only. Relative shot
// times are measured in the edited strip. The simulation still runs forward
// at normal speed during a cut to a natural finisher.
namespace FluxSignatureCuts
{
namespace C=FluxClasses;
constexpr int Selection[]={
    C::Gunner,C::Medic,C::Arcanist,C::Paladin,C::Sorcerer,C::Fighter,
    C::Rogue,C::Berserker,C::Warlock,C::Necromancer,C::Ranger,
    C::Gunslinger,C::Druid,C::Monk,C::Bard,C::Chronomancer,
    C::Duelist,C::Stormcaller,C::Cryomancer,C::Demolitionist
};
constexpr int Count=int(sizeof(Selection)/sizeof(*Selection));
constexpr bool Finisher(int I)
{
    return I==C::Gunslinger||I==C::Monk||I==C::Bard||I==C::Chronomancer||
           I==C::Paladin||I==C::Demolitionist||I==C::Fighter;
}
constexpr bool During(float T,float Start,float End){return T>=Start&&T<End;}
constexpr float Clamp(float X){return X<0?0:X>1?1:X;}
constexpr float Ease(float X){return Clamp(X)*Clamp(X)*(3-2*Clamp(X));}
constexpr float Stamp(int I,float Age,float Life)
{
    if(!Finisher(I)||Age<=2.24f)return Age;
    const float Tail=Age-Life+3.96f;
    return Tail>2.24f?Tail:2.24f;
}
constexpr bool Hold(int I,float T,float Life){return Finisher(I)&&T>2.24f&&T<Life-1.72f;}
constexpr bool Partner(int I){return I==C::Necromancer||I==C::Engineer||I==C::Beastmaster;}
struct FMark {
    float Front,Side,Slide;
    int Focus=1;
    int Edge=-1;
    int Spell=-1,Next=-1;
};
constexpr FMark Block(int I)
{
    switch(I){
    case C::Gunner:return {105,68,-.28f,0};
    case C::Medic:return {174,-61,.26f,2};
    case C::Arcanist:return {82,65,-.12f,0,-1,0,1};
    case C::Paladin:return {242,-10,.18f,2};
    case C::Sorcerer:return {125,-53,.24f,2,-1,1,2};
    case C::Fighter:return {429,-2,.035f,1,EdgeLaw::Baton};
    case C::Rogue:return {231,159,-.43f,2};
    case C::Berserker:return {426,4,-.04f,1,EdgeLaw::Axe};
    case C::Warlock:return {92,-52,.19f,0};
    case C::Ranger:return {0,147,-.31f,2};
    case C::Gunslinger:return {18,0,-.12f,0};
    case C::Druid:return {141,-63,.13f,2};
    case C::Monk:return {458,0,-.029f,1,EdgeLaw::Fist};
    case C::Bard:return {98,-31,.21f,0};
    case C::Chronomancer:return {108,48,-.17f,2};
    case C::Duelist:return {419,6,-.041f,1,EdgeLaw::Cutlass};
    case C::Stormcaller:return {130,-80,.19f,2,-1,0};
    case C::Cryomancer:return {218,56,-.19f,0,-1,2};
    case C::Demolitionist:return {8,-21,.16f,0};
    default:return {0,0,0};
    }
}

struct FCue {
    int Target=1;
    float Height=109,Side=0,Lower=0;
    bool Zoom=false,Thrust=false,Trigger=false;
};
inline FCue Cue(int I,float Age,float Life)
{
    FCue Q;
    if(Age<.76f||Partner(I))return Q;
    const float T=Stamp(I,Age,Life);
    if(T>4.59f)return Q;
    const auto Plan=Block(I);
    const bool Cut=Hold(I,Age,Life);
    const bool Close=Plan.Edge>=0;
    Q.Target=During(T,1.45f,2.98f)?Plan.Focus:1;
    if(I==C::Gunslinger&&During(T,2.09f,3.3f))Q.Target=2;
    if(I==C::Warlock&&During(T,2.96f,3.72f))Q.Target=2;
    if(I==C::Demolitionist)Q.Target=1;
    // A single lateral sweep returns toward center instead of wandering away
    // from the firing line on successive takes.
    Q.Side=Cut?0.f:Plan.Slide*std::sin((T-.76f)*1.661f);
    Q.Height=Close?111.f:I==C::Ranger?146.f:109.f+18.f*Ease((T-2.5f)/.86f);
    if(I==C::Medic||I==C::Druid||I==C::Bard||I==C::Chronomancer)
        Q.Lower=Ease((T-.77f)/.41f)*(1-Ease((T-1.42f)/.48f));
    if(I==C::Demolitionist){
        Q.Lower=.86f*Ease((T-.77f)/.67f)*(1-Ease((T-2.33f)/.84f));
        Q.Height=T>2.5f?69.f:110.f;
    }
    Q.Zoom=(I==C::Ranger&&During(T,.96f,3.21f))||
       (I==C::Rogue&&During(T,1.48f,2.69f))||
       (I==C::Gunner&&During(T,1.41f,2.54f))||
       (I==C::Gunslinger&&During(T,1.05f,1.83f))||
       (I==C::Warlock&&During(T,1.83f,2.69f));
    if(Cut)return Q;
    if(Close){
        Q.Thrust=During(T,.96f,I==C::Berserker?3.1f:1.58f)||
            (I!=C::Berserker&&During(T,2.53f,3.04f));
        Q.Trigger=During(T,1.95f,2.16f)&&I!=C::Berserker;
        Q.Trigger|=During(T,3.52f,3.92f);
    }else if(I==C::Bard){
        // Match the performance's three-quarter second windows.
        Q.Trigger=During(T,.84f,.98f)||During(T,1.59f,1.73f)||
                  During(T,2.32f,2.45f)||During(T,3.05f,3.19f)||During(T,3.80f,3.94f);
    }else if(I==C::Gunner){
        Q.Trigger=During(T,.92f,1.47f)||During(T,1.72f,2.29f)||During(T,2.57f,3.19f);
    }else if(Plan.Spell>=0){
        Q.Trigger=During(T,1.76f,2.07f)||During(T,2.96f,3.26f)||During(T,3.57f,3.97f);
    }else if(I==C::Demolitionist){
        Q.Trigger=During(T,1.8f,2.14f)||During(T,3.28f,3.74f);
    }else{
        Q.Trigger=(Q.Lower<=.001f&&During(T,.91f,1.16f))||During(T,1.92f,2.18f)||
                  During(T,2.51f,2.75f)||During(T,3.41f,3.72f);
    }
    return Q;
}
}

