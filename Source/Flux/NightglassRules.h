#pragma once
#include <cmath>
#include <cstdint>

namespace Nightglass
{
inline constexpr int Duet=35,Hailstone=36,Shiver=37,Diadem=38;
inline constexpr int Families=4,Limit=40;
inline constexpr float Pulse=.16f,LinkTime=.64f,Second=.24f,Full=.48f,Embed=.45f;
inline constexpr double Gravity=1430.,Range=12000.,Blast=360.,Jump=625.;
inline constexpr bool Handles(int M){return M>=Duet&&M<=Diadem;}
inline constexpr bool Auto(int M){return M==Duet||M==Diadem;}
inline constexpr float Zoom(int M){return M==Duet?18.f:M==Hailstone?21.f:M==Shiver?27.f:23.f;}
inline constexpr float Bonus(int M){return M==Duet?1.24f:M==Shiver?1.19f:1.35f;}
inline constexpr double Radius(int M){return M==Duet?0.:M==Hailstone?12.:M==Shiver?5.:10.;}
inline constexpr double Speed(int M){return M==Hailstone?4010.:M==Shiver?6550.:8320.;}
inline constexpr float FanScale(int I){return I==0?.45f:.28f;}
inline constexpr float Splash(double D){return D>Blast||D<0.?0.f:float(.45-.30*D/Blast);}
inline constexpr double Bound(double X,double A,double B){return X<A?A:X>B?B:X;}
inline constexpr int BladesAt(float Age,int Available)
{
    const int Desired=Age+.00001f>=Full?3:Age+.00001f>=Second?2:1;
    return Desired>Available?Available:Desired;
}
inline double Spread(int Blade,int Count,float Aim)
{
    // Width of the fan at 14 m is about 3 m from the hip or 43 cm aimed.
    const double U=Bound(Aim/.94,0.,1.);
    const double Step=6.15-5.27*U*U*(3.-2.*U);
    return (Blade-(Count-1)*.5)*Step;
}

// A single release edge commits a complete fan. A shallow trigger that
// jitters around its engagement threshold cannot create extra release edges.
struct FLever
{
    float Draw=0;
    int HeldCount=0;
    bool Down=false,Edge=false,Locked=false,Pending=false,Loading=false;
    void Stop(bool Latch=true)
    {
        if(Latch&&Down)Locked=true;
        Edge=Pending=Loading=false;
        Draw=0;HeldCount=0;
    }
    void Sample(double Pressure,bool Blocked)
    {
        const bool New=Pressure>(Down?.132:.22);
        Edge=New&&!Down;
        Down=New;
        if(!Down)Locked=false;
        if(Blocked)Stop();
    }
    bool Ready(int Model,int Ammo,float Cooldown,float Dt)
    {
        if(!Handles(Model)||Locked||Ammo<=0){Stop();return false;}
        if(Auto(Model))return Down;
        if(Model==Hailstone)
        {
            if(Edge&&Cooldown<=.135f)Pending=true;
            return Pending&&Cooldown<=0;
        }
        // Holding through recovery starts the next draw only on the
        // first live frame. A short queued tap discharges one blade.
        if(Edge&&Cooldown<=.12f)Pending=true;
        if(Cooldown>0)return false;
        if(Loading)
        {
            Draw=float(Bound(Draw+Dt,0.,Full));
            HeldCount=BladesAt(Draw,Ammo);
            return !Down;
        }
        if(!Down&&!Pending)return false;
        Pending=false;Loading=Down;Draw=0;HeldCount=1;
        return !Down;
    }
    void Consume(){Stop(false);}
};

// A projectile can arrive after a faster shot at a nearer foe. Resolve
// streak results strictly in launch order. A charged crown is banked until
// fired. Unresolved older shots still deal damage but cannot refill a crown.
struct FSocketRun
{
    static constexpr int Capacity=64;
    uint64_t Next=0,Read=0;
    int Streak=0;
    int8_t State[Capacity]={};
    bool Charged()const{return Streak>=3;}
    void Reset(){Read=Next;Streak=0;}
    uint64_t Send(bool& Crown)
    {
        Crown=Charged();
        if(Crown||Next-Read>=Capacity)Reset();
        const uint64_t Id=Next++;
        State[Id%Capacity]=Crown?-1:0;
        if(Crown)Read=Next;
        return Id;
    }
    void Receive(uint64_t Id,bool Hit)
    {
        if(Id<Read||Id>=Next||State[Id%Capacity]!=0)return;
        State[Id%Capacity]=Hit?1:-1;
        while(Read<Next&&State[Read%Capacity])
        {
            if(!Charged())Streak=State[Read%Capacity]>0?Streak+1:0;
            ++Read;
        }
    }
};

struct FPair
{
    int Next=0,Last=0,Side=-1;
    float Remaining=0;
    int Fire(bool Busy)
    {
        Last=Busy?0:Next;
        Next=1-Last;
        return Last;
    }
    void Tick(float Dt){Remaining=Remaining>Dt?Remaining-Dt:0.f;}
    bool Connect(bool Same)
    {
        const bool Paid=Same&&Remaining>0&&Side!=Last;
        Side=Paid?-1:Last;
        Remaining=Paid?0:LinkTime;
        return Paid;
    }
    void Miss(){Remaining=0;Side=-1;}
};

// Scalar geometry is kept independent of the scene query implementation.
inline double Entry(double Mid,double DistanceSquared,double RadiusAt,double LimitAt)
{
    if(Mid+RadiusAt<0.||Mid-RadiusAt>=LimitAt)return -1.;
    const double H=RadiusAt*RadiusAt-DistanceSquared+Mid*Mid;
    if(H<0.)return -1.;
    const double Off=std::sqrt(H);
    const double D=Mid<Off?0.:Mid-Off;
    return Mid+Off>=0.&&D<LimitAt?D:-1.;
}
inline bool Skip(bool Already,bool Stuck,double NormalZ,double Incident)
{
    return !Already&&!Stuck&&NormalZ>=.80&&Incident<-18.;
}
inline double UpAfter(double Impact){return Bound(-Impact*.64,540.,752.);}
}
