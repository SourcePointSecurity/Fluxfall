#pragma once
#include "CoreMinimal.h"

// One state per held weapon. Mechanical time advances only while the shooter
// has control. The launcher owns a separate list, independent of these resets.
namespace KilnFire
{
constexpr int32 Cadence=30,Bellows=31,Cleaver=32,Trident=33,Pitch=34;
constexpr int32 Count=5;
inline bool Handles(int32 Model){return Model>=Cadence&&Model<=Pitch;}

inline float AimZoom(int32 Model)
{
    constexpr float Degrees[]={29,23,20,39,24};
    return Degrees[Model-Cadence];
}

struct FStroke
{
    float Beat=0,Spin=0,Choke=0,Period=0,Since=0;
    int32 Stage=0,Remaining=0;
    bool WasDown=false,Queue=false,Released=false,Chimed=false,Technique=false;
    float Early()const{return FMath::Min(.106f,Period*.33f);}
    float Late()const{return FMath::Min(.149f,Period*.46f);}
    bool Window()const{return Period>0&&Since>=Period-Early()&&Since<=Period+Late();}
    void Stop(){*this=FStroke{};}

    bool Advance(int32 Model,bool Down,float Aim,float Cooldown,float Dt)
    {
        const bool Edge=Down&&!WasDown;
        WasDown=Down;
        if(Model==Cadence)
        {
            Since=FMath::Min(Since+Dt,10.f);
            if(!Down)Released=true;
            Beat=Window()?1.f:0.f;
            // A brief tap during the lead-in can be released before cooldown
            // ends. It still fires exactly once. A continuous hold never queues.
            if(Edge&&Released&&Window())Queue=true;
            return Down||Queue;
        }
        if(Model==Bellows)
        {
            // Hip fire can sustain a locked belt but cannot prime one alone.
            if(Aim>=.62f)Spin=FMath::Min(1.f,Spin+Dt/.43f);
            else if(Down)Spin=FMath::Max(Spin,FMath::Min(.62f,Spin+Dt/.84f));
            else Spin=FMath::Max(0.f,Spin-Dt/.62f);
        }
        if(Model==Cleaver)
        {
            const float X=FMath::Clamp((Aim-.1f)/.73f,0.f,1.f);
            Choke=X*X*(3-2*X);
        }
        if(Model==Trident)
        {
            // A second burst needs a new press. Accept a short anticipatory
            // pull during recovery, never an unlimited auto-burst on hold.
            if(Edge&&!Remaining&&Cooldown<=.125f)Queue=true;
            return Remaining>0||Queue;
        }
        return Down;
    }

    float Fire(int32 Model,float Delay)
    {
        Technique=false;
        if(Model==Cadence)
        {
            Technique=Queue;
            Since=0;Period=Delay;Queue=Released=Chimed=false;Beat=0;
        }
        else if(Model==Bellows)
        {
            Technique=Spin>=.98f;
            return Delay*(1.f-.21f*Spin);
        }
        else if(Model==Cleaver)Technique=Choke>=.96f;
        else if(Model==Trident)
        {
            Queue=false;
            if(!Remaining)Remaining=3;
            Stage=4-Remaining;
            --Remaining;
            // Exactly 3x the selected shot interval for a complete cycle.
            return Delay*(Remaining?.56f:1.88f);
        }
        return Delay;
    }

    // Deterministic handed pairs. Hip fire builds two wide fans. ADS
    // draws their outer edges together and flattens vertical displacement.
    void Fan(int32 Pellet,int32 Pellets,float& Right,float& Up)const
    {
        const int32 Pair=Pellet/2;
        const float U=(Pair+.17f)/FMath::Max(1.f,float(Pellets/2)-.83f);
        const float Hand=Pellet%2?1.f:-1.f;
        Right=Hand*(.045f+.955f*U)*(1.f-.825f*Choke);
        Up=Hand*((Pair%2?.29f:-.21f)*(.34f+.66f*U))*(1.f-.81f*Choke);
    }
    float Boost(int32 Model)const
    {
        return !Technique?1.f:Model==Cadence?1.45f:Model==Cleaver?1.12f:Model==Trident?1.50f:1.f;
    }
};

// Sphere entry on a bounded segment. Exclude ties with solid cover.
inline double Contact(FVector From,FVector N,FVector Center,double Radius,double Limit)
{
    const FVector D=Center-From;
    const double Mid=D|N;
    if(Mid+Radius<0.||Mid-Radius>=Limit)return -1.;
    const double H=Radius*Radius-D.SizeSquared()+Mid*Mid;
    if(H<0.)return -1.;
    const double Off=FMath::Sqrt(H);
    const double T=FMath::Max(0.,Mid-Off);
    return Mid+Off>=0.&&T<Limit?T:-1.;
}
constexpr double BlastRadius=430.,Radius=5.5,Speed=6800.,Distance=12000.;
constexpr float Fuse=.67f;
inline float SplashScale(double D)
{
    return .65f*float(FMath::Clamp(1.-D/BlastRadius,0.,1.));
}
}
