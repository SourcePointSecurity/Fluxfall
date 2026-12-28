#pragma once
#include <cmath>
namespace Glasshouse
{
constexpr int Beds=3, Seeds=5;
constexpr double TriggerRadius=172., BackwashRadius=359., Velocity=1650.;
constexpr double Surge=.24, Span=.94, Warn=1.18, Purge=2.56, Done=3.36, Recharge=15.;
constexpr float Toll=18.f;

// One active plume at a time. Each bed cools independently. Events are
// edges crossed during this step so missed display frames never double charge.
struct FClock
{
    int Current=-1;
    double Since=0;
    double Rest[Beds]={};
    bool Ready(int Bed)const{return Bed>=0&&Bed<Beds&&Current<0&&Rest[Bed]<=0.;}
    bool Try(int Bed)
    {
        if(!Ready(Bed))return false;
        Current=Bed;Since=0;Rest[Bed]=Recharge;
        return true;
    }
    enum EEdge:int {Launch=1,Hiss=2,Drain=4,Finish=8,Return=16};
    int Advance(double Dt)
    {
        if(!(Dt>0.))return 0;
        int Flags=0;
        for(int I=0;I<Beds;++I)if(Rest[I]>0.)
        {
            Rest[I]-=Dt;
            if(Rest[I]<=1.e-6){Rest[I]=0.;Flags|=Return<<I;}
        }
        if(Current<0)return Flags;
        const double Prior=Since;
        Since+=Dt;
        auto Cross=[&](double T){return Prior+1.e-7<T&&Since+1.e-7>=T;};
        if(Cross(Surge))Flags|=Launch;
        if(Cross(Warn))Flags|=Hiss;
        if(Cross(Purge))Flags|=Drain;
        if(Cross(Done))Flags|=Finish;
        return Flags;
    }
    double Progress()const{return Since<=Surge?0.:Since>=Surge+Span?1.:(Since-Surge)/Span;}
    static double Height(double U){return 102.+501.*U-529.*U*U;}
    static double Yaw(int Index){return (Index-2)*13.;}
    static bool Above(double DistSquared,double FootZ,double Radius)
    {
        return DistSquared<=Radius*Radius&&std::abs(FootZ)<167.;
    }
    static float Cost(float& Shield,float& Mana)
    {
        const float ShieldPaid=Shield>Toll?Toll:Shield>0?Shield:0;
        const float Second=Mana>Toll-ShieldPaid?Toll-ShieldPaid:Mana>0?Mana:0;
        Shield-=ShieldPaid;Mana-=Second;
        return ShieldPaid+Second;
    }
};
}
