#pragma once
#include <cmath>
#include <cstdint>

namespace Brassline
{
constexpr int Bobbin=43,Ratchet=44,Accord=45,Shrike=46;
constexpr int RatchetFirst=352,PerModel=16;
constexpr bool Handles(int M){return M>=Bobbin&&M<=Shrike;}
constexpr bool Auto(int M){return M>=Bobbin&&M<Shrike;}
constexpr float Zoom(int M){return M==Bobbin?35.f:M==Ratchet?18.f:M==Accord?23.f:26.f;}
constexpr float Arm=.18f;
constexpr double Burn=.54,Expiry=2.65,MaxRange=12000.;
constexpr double ImpactRadius=275.,BurstRadius=476.;
constexpr int Limit=8;
constexpr double Flight(double T)
{
    const double At=T<Burn?T:Burn;
    return At*(920.+2200.*At)+(T-At)*(920.+4400.*At);
}
constexpr float Falloff(double Distance,double Radius)
{
    const double T=Distance/Radius;
    return T<.38?1.f:T>=1.?0.f:float(1.-.73*(T-.38)/.62);
}
constexpr float Split(float Interval)
{
    // Leave room for recovery even with an accelerated weapon skill.
    return Interval*.5410628f>.15f?.15f:Interval*.5410628f;
}
constexpr float Delay(int M,float Interval,bool Follow,bool Pair)
{
    if(M!=Bobbin)return Interval;
    if(Follow)return Interval*2.f-Split(Interval);
    return Pair?Split(Interval):Interval;
}
constexpr bool Stitch(bool Follow,bool Positive,bool Head,float FirstAim,float Aim)
{
    return Follow&&Positive&&(Head||(FirstAim>=.72f&&Aim>=.72f));
}
constexpr int Chamber(int Id)
{
    return Id>=RatchetFirst&&Id<RatchetFirst+PerModel?(1<<(Id-RatchetFirst)):0;
}

struct FTrack
{
    bool Held=false,Edge=false,Up=false,Latched=true,Pending=false,Ended=false;
    int Chambers=0,Notes=0,Salvo=0;
    float Window=0,Spin=0,Block=0;
    void Stop()
    {
        Held=Edge=Up=Pending=Ended=false;
        Latched=true;
        Notes=Salvo=0;Window=0;
    }
    void Sample(float Pressure,bool Inhibit)
    {
        if(Inhibit){Stop();return;}
        Edge=Up=false;
        if(Pressure<=.12f){Up=Held;Held=Latched=false;return;}
        if(Latched)return;
        if(!Held&&Pressure>.22f)Edge=Held=true;
    }
    void Tick(float Dt,bool Spinning)
    {
        if(Dt<=0)return;
        Window=Window>Dt?Window-Dt:0;
        if(Window<=0){Notes=0;Ended=false;}
        Block=Block>Dt?Block-Dt:0;
        Spin+=Dt*(Spinning?5.6f:-2.85f);
        if(Spin>1)Spin=1;
        if(Spin<0)Spin=0;
    }
    bool Request(int M,int Ammo,float Fire)const
    {
        if(Ammo<=0||Fire>0||Latched)return false;
        return M==Shrike?Edge:Held||(M==Bobbin&&Pending);
    }
    bool Slug(int Id)const{return (Chambers&Chamber(Id))!=0;}
    bool Shift(int Id)
    {
        const bool Current=Slug(Id);Chambers^=Chamber(Id);
        return Current;
    }
    bool Chord(bool Same,bool Warden)const
    {
        return Window>0&&((!Same&&(Notes>=3||Ended))||(Same&&Warden&&Notes>=7));
    }
    void Hit(bool Same,bool Warden,bool Killed)
    {
        const bool New=Chord(Same,Warden);
        if(New)Salvo=2;
        else if(Salvo>0)--Salvo;
        Notes=Same&&Window>0?(New&&Warden?0:Notes<8?Notes+1:8):1;
        Ended=Killed;
        Window=1.f;
    }
    void Miss()
    {
        Window=0;Notes=0;Ended=false;
        if(Salvo>0)--Salvo;
    }
};
}
