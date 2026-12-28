#pragma once
#include "AuroraBook.h"
#include <cmath>

// Camera-independent receiver animation. Solve in weapon space first.
namespace AuroraMotion
{
using namespace AuroraBook;
constexpr float Barrel[]={68.f,64.f,61.f,79.f,74.f,32.f};
constexpr float Slides[]={4.1f,4.9f,3.5f,4.98f,4.5f,3.1f};
constexpr float Caps[]={.235f,.325f,.133f,.463f,.13f,.158f};
struct FReloadPath{float Roll,Pitch,Yaw,Lift;};
constexpr FReloadPath Paths[]={
    {52,-9,-24,9},{65,-7,-14,7.6f},{65,-7,-14,7.6f},
    {68,-5,-14,7.6f},{65,-7,-14,3.2f},{68,-5,-14,9}
};
struct V
{
    float X=0,Y=0,Z=0;
};
struct FLink
{
    V Pivot,Shift;
    float Pitch=0,Yaw=0,Roll=0;
};
struct FResult
{
    FLink Motion[5];
    float Stroke=0,Cradle=0,Kick=0,Return=0;
    bool Present[5]={true,true,true,true,true};
};
inline float Clamp(float V0,float A=0,float B=1){return V0<A?A:V0>B?B:V0;}
inline float Ease(float A,float B,float X)
{
    const float T=Clamp((X-A)/(B-A));
    return T*T*(3-2*T);
}
inline FLink Trigger(float Pull)
{
    return {{2.5f,0,.5f},{},-12*Clamp(Pull)};
}
struct FDrive
{
    float Age=1,Travel=.1f,Index=0,Power=1,Bloom=0,Coil=0,Temp=0,Draw=0;
    bool Fresh=false;
    void Fire(int Model,float Interval,float Force,bool Bonus)
    {
        if(!Handles(Model))return;
        Age=0;Fresh=true;
        Travel=Clamp(.95f*Interval,.045f,Caps[Model-Fanlight]);
        Power=Clamp(Force,.28f,1.f);
        Index=std::fmod(Index+1,8.f);
        if(Bonus)Bloom=1;
    }
    void Advance(float Dt,float Charge,float Heat,float Signature)
    {
        const float Step=Clamp(Dt,0,.25f);
        if(!Fresh)Age=Clamp(Age+Step);
        Fresh=false;
        const float Alpha=1.f-std::exp(-17*Step);
        Bloom+=(Clamp(Signature)-Bloom)*Alpha;
        Temp+=(Clamp(Heat)-Temp)*Alpha;
        Draw+=(Clamp(Charge)-Draw)*Alpha;
        Coil=std::fmod(Coil+(41+408*Temp)*Step,360.f);
    }
    FResult Solve(int Model,bool Full,bool Magazine,float Reload=0)const
    {
        FResult R;
        if(!Handles(Model))return R;
        const float T=Clamp(Age/Travel);
        // A feed check closes the action on seating. It never modifies shot state.
        const float Rack=Ease(.65f,.738f,Reload)*(1-Ease(.778f,.925f,Reload));
        const float Kick=std::fmax((1-Ease(.038f,.72f,T))*Power,.74f*Rack);
        // Allow the loading glove to leave Longspur's gate before the loop sweeps.
        const float Lift=Model==Longspur?Ease(.746f,.81f,Reload)*(1-Ease(.845f,.953f,Reload)):Rack;
        const float Pump=std::fmax(Ease(.023f,.41f,T)*(1-Ease(.48f,.98f,T)),.67f*Lift);
        const float Turn=Index-1+Ease(.04f,.84f,T);
        R.Kick=Kick;
        R.Return=Pump;
        R.Stroke=-Slides[Model-Fanlight]*Kick;
        auto* P=R.Motion;
        switch(Model)
        {
        case Fanlight:
            for(int J=0;J<2;++J)
            {
                const float S=J?1.f:-1.f;
                P[J]={{50,2.95f*S,2.5f},{},0,S*(13*Draw-7*Pump)};
            }
            P[2].Shift={-8*Draw+2.9f*Pump,0,0};
            R.Present[2]=Full;
            P[4]={{57.75f,0,2.5f},{},0,0,45*Turn+24*Bloom};
            break;
        case Tapper:
            R.Cradle=-6.4f*Pump;
            P[0].Shift={R.Cradle,0,0};
            P[1].Shift={-4.2f*Pump,0,0};
            P[2]={{-17.24f,0,3},{},0,0,-207+221*Draw+13*Kick};
            break;
        case Stoker:
            P[0]={{46,0,2.5f},{},0,0,Coil};
            for(int J=0;J<2;++J)
            {
                const float S=J?1.f:-1.f;
                P[1+J]={{51.2f,2.35f*S,2.5f},{},0,S*(12*Temp+4*Pump)};
            }
            P[4]={{36,0,2.5f},{},0,0,-Coil-18*Bloom};
            break;
        case Longspur:
            P[0]={{6.04f,0,-1.6f},{},26*Pump};
            P[1]={{-9,0,4.6f},{},31*Pump};
            P[2].Shift={-1.1f*Pump,1.3f*Pump,1.16f*Pump};
            R.Present[2]=Full;
            break;
        case Cicada:
            P[0].Shift={0,0,1.37f*Pump};
            R.Present[0]=Magazine;
            P[1]={{49,0,2.5f},{},0,0,45*Turn};
            for(int J=0;J<2;++J)
            {
                const float S=J?1.f:-1.f;
                P[J?4:2]={{36,3.65f*S,3.4f},{},0,S*(26*Bloom+4*Pump)};
            }
            break;
        case Tine:
            for(int J=0;J<2;++J)
            {
                const float S=J?1.f:-1.f;
                P[J]={{20,1.6f*S,2.5f},{},0,S*(11*Pump+5*Draw)};
            }
            P[2].Shift={-2.4f*Pump,0,0};
            break;
        default:break;
        }
        return R;
    }
};
}
