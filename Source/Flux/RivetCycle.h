#pragma once
#include <cmath>
#include <cstdint>
#include "ReceiverMotion.h"

namespace Rivet
{
enum class EFeed : uint8_t { Short,Brass,Heavy,Hull,Belt,Double,Hold,Steam,Arc,Frost,Bloom,Fire };
enum class EDie : uint8_t { Short,Rifle,Hull,Link };
struct FPort
{
    float X,Y,Z,Rear,Lift,Delay;
    EFeed Feed;
};
inline constexpr FPort Ports[]={
#include "RivetPorts.inl"
};
inline constexpr int Families=sizeof(Ports)/sizeof(Ports[0]);
static_assert(Families==168);
inline constexpr bool Valid(int Id){return Id>=0&&Id<Families;}
inline constexpr bool Gas(int Id){return Valid(Id)&&Ports[Id].Feed>=EFeed::Steam;}
inline constexpr int PoolSize=16;
inline constexpr int Taps=3;
struct FSeat {float X,Y,Z;};
inline constexpr FSeat Seats[]={
    {1,-3.42f,5.44f},{1,-3.66f,5.23f},{2,-3.33f,4.67f},{13.48f,-5.18f,4.44f},
    {19.3f,-4.16f,4.45f},{18.9f,-7.78f,4.12f},{3,-3.88f,5.66f},{19,-4.52f,5.08f}
};
inline float Bound(float U,float Low=0,float High=1){return U<Low?Low:U>High?High:U;}
inline float Smooth(float A,float B,float T)
{
    const float U=Bound((T-A)/(B-A));return U*U*(3-2*U);
}
// Independent cosmetic stream. Never touches shot spread, loot or sector generation.
inline float Noise(uint32_t Shot,uint32_t Channel)
{
    uint32_t Salt=Shot*1664525u+1013904223u+Channel*2246822519u;
    Salt^=Salt>>16;Salt*=0x7feb352du;Salt^=Salt>>15;
    return float(Salt&65535u)/65535.f;
}
struct FImpulse
{
    float Side,Up,Fore,Pitch,Yaw,Roll;
};
inline FImpulse Launch(int Model,uint32_t Shot,bool Link)
{
    if(!Valid(Model))return {};
    const auto& P=Ports[Model];
    const float Speed=.01f*ReceiverMotion::Profile(Model).Throw;
    const float Side=(Link?109.f+36*Noise(Shot,1):155.f+72*Noise(Shot,1))*Speed;
    const float Up=Side*(P.Lift+.18f*Noise(Shot,2)),Fore=Side*(P.Rear+.13f*Noise(Shot,3));
    const bool Hull=P.Feed==EFeed::Hull||P.Feed==EFeed::Double;
    const float Tumble=Link?1.34f:Hull?.71f:P.Feed==EFeed::Heavy?.79f:P.Feed==EFeed::Short?1.15f:1.f;
    // Belt links tumble away under the arc of the brass. The wide polymer
    // shells turn end over end while a short case spins about its axis.
    return {Side,Link?-36.f-.24f*Up:Up,Link?Fore*.42f:Fore,
        (480+420*Noise(Shot,4))*Tumble,(350+210*Noise(Shot,5))*(Hull?.33f:1.f),
        (920*(Noise(Shot,6)-.5f)+(P.Feed==EFeed::Short?310.f:0.f))*Tumble};
}
struct FBody
{
    float Age=0,Span=0;
    int Impacts=0;
    bool Settled=false;
    void Start(uint32_t Shot){Age=0;Span=1.49f+.44f*Noise(Shot,17);Impacts=0;Settled=false;}
    bool Live()const{return Age<Span;}
    float Fade()const{return 1-Smooth(Span-.21f,Span,Age);}
    float Rebound(float Inward,EDie Kind)
    {
        const float Bounce=Inward*(Kind==EDie::Hull?.265f:Kind==EDie::Link?.34f:.38f);
        Settled=++Impacts>=Taps||Bounce<42.f;
        return Settled?0.f:Bounce;
    }
};
constexpr float Gravity=981.f;
inline float Drop(float Seconds){return .5f*Gravity*Seconds*Seconds;}
struct FJet {float Width,Length,Lift,Twist;};
inline FJet Vent(EFeed Medium,float Age,float Heat,float Plume)
{
    // Tight ion discharge, broad pneumatic bleed, rising hot exhaust,
    // suspended seed husks and a heavier frost plume.
    const float Reach=(.24f+Plume*.87f)*(.59f+Heat*.41f);
    const float Span=.42f+Plume*.64f;
    switch(Medium)
    {
    case EFeed::Arc:return {.68f*Span,Reach*(.95f+.15f*std::sin(96*Age)),12*Age,640*Age};
    case EFeed::Steam:return {Span,.81f*Reach,21*Age,97*Age};
    case EFeed::Frost:return {Span+.14f,.93f*Reach,-13*Age,-176*Age};
    case EFeed::Bloom:return {.81f*Span+Age*2,.74f*Reach,7*Age,-361*Age};
    default:return {.71f*Span,Reach,31*Age,280*Age};
    }
}
struct FMechanism
{
    float X=0,Y=0,Z=0,Pitch=0,Valve=0,Mist=0,Stroke=0;
};
struct FCycle
{
    float Age=9,Interval=.2f,Heat=0,Angle=0,LastAngle=0;
    int Held=0;
    bool NewShot=false,Pending=false;
    void Press(int Id,float Delay)
    {
        Age=0;
        Interval=Bound(Delay*.94f,.055f,Id==5?.52f:.31f);
        Heat=Bound(Heat+(Gas(Id)?.36f:.18f));
        NewShot=Pending=true;
        if(Id==7||Id==10)
        {
            LastAngle=Angle;
            Angle+=60.f;
            if(Angle>=360){LastAngle-=360.f;Angle-=360.f;}
        }
        if(Valid(Id)&&Ports[Id].Feed==EFeed::Hold&&Held<6)++Held;
    }
    void Step(float Dt)
    {
        if(!NewShot)Age=Bound(Age+Dt,0,9);
        NewShot=false;
        Heat=Bound(Heat-Dt*.91f);
    }
    bool Due(int Id)const{return Pending&&Age>=std::fmin(Interval*.55f,Ports[Id].Delay);}
    FMechanism Sample(int Id,float Reload)const
    {
        FMechanism Out;
        const float U=Bound(Age/Interval);
        const float Pump=Smooth(0,.28f,U)*(1-Smooth(.38f,.94f,U));
        const float Rack=Smooth(.64f,.755f,Reload)*(1-Smooth(.806f,.962f,Reload));
        const float A=std::fmax(Rack,Pump);
        const float GasAge=Age/(Id==49?.12f:.225f);
        Out.Valve=Bound(.77f*Pump+.43f*Heat);
        Out.Mist=Bound((.36f+.64f*Smooth(0,.22f,GasAge))*(1-Smooth(.22f,1,GasAge)));
        Out.Stroke=Bound((1-Smooth(.24f,.92f,U))+.09f*Smooth(.85f,.925f,U)*(1-Smooth(.925f,1,U)));
        if(Id==7||Id==10)Out.Pitch=LastAngle+(Angle-LastAngle)*Smooth(.03f,.76f,U);
        else if(Id==9||Id==12){Out.Y=-.53f*Out.Valve;Out.Pitch=4*Out.Valve;}
        else if(Id==5)
        {
            Out.X=-4.47f*std::fmax(Rack,Smooth(.19f,.45f,U)*(1-Smooth(.58f,.85f,U)));
            Out.Z=.58f*std::fmax(Rack,Smooth(.02f,.18f,U)*(1-Smooth(.86f,1,U)));
        }
        else if(Id==8)Out.X=-3.76f*A;
        else Out.X=-(Id==11?2.58f:4.12f)*std::fmax(Rack,Out.Stroke);
        return Out;
    }
};
}
