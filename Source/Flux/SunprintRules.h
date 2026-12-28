#pragma once
#include "CrewRules.h"

// Inputs are paid spells, direct trigger contacts and actual planar movement.
// All inputs and casts are transient. No equipped-item stat enters the damage curve.
namespace SunprintLaw
{
    constexpr int Schools=8;
    constexpr int MaxTargets=3;
    constexpr double Epsilon=1.e-6;
    constexpr bool Operator(int Hero){return Hero==Crew::Suri||Hero==Crew::Kest;}
    constexpr double Limit(double T,double Cap){return !(T>0.)?0.:T<Cap?T:Cap;}
    constexpr float Barrier(float Life,float Shield,float Fraction)
    {
        const float Space=.25f*Life-(Shield>0?Shield:0);
        return Space>0&&Fraction>0?float(Limit(Life*Fraction,Space)):0.f;
    }
    struct FGauge
    {
        double Elapsed=0.,Next=0.,Pressure=0.;
        float Last=-1.f;
        int Bright=0,Launched=0,Spent=0,Hits=0,Spells=0,School=-1;
        void Start(const Crew::FCast& K)
        {
            *this=FGauge{};
            if(K.Hero==Crew::Kest)Pressure=1.;
        }
        bool Live(const Crew::FCast& K)const{return Operator(K.Hero)&&Elapsed+Epsilon<K.Duration;}
        bool Ready(const Crew::FCast& K)const
        {
            return Live(K)&&Elapsed+Epsilon>=Next&&(K.Hero==Crew::Suri||Pressure+Epsilon>=1.);
        }
        bool Ray(const Crew::FCast& K,float LaunchedAt,float Now)const
        {
            // Reject stale projectiles and a second contact from any one release.
            return K.Hero==Crew::Suri&&Ready(K)&&LaunchedAt>=K.Stamp&&LaunchedAt<=Now&&LaunchedAt>Last;
        }
        int Targets(const Crew::FCast& K)const
        {
            if(!Live(K))return 0;
            const bool Split=K.Hero==Crew::Suri&&K.Mode!=1&&Bright>0;
            return Crew::Bound(K.Targets+int(Split),0,MaxTargets);
        }
        float Damage(const Crew::FCast& K,int Level)const
        {
            if(!Live(K))return 0;
            return K.Hero==Crew::Suri?K.RayDamage(Level,Bright>0):K.JetDamage(Level);
        }
        bool Feed(const Crew::FCast& K,int Id)
        {
            if(!Live(K)||Id<0||Id>=Schools)return false;
            School=Id;
            ++Spells;
            // A second spell is useful even with a full first charge. Ordinary travel
            // stops at one so a quiet corridor cannot store a barrage.
            if(K.Hero==Crew::Suri)Bright=Crew::Bound(Bright+K.Capacity,0,2*K.Capacity);
            else Pressure=Limit(Pressure+1.,2.);
            return true;
        }
        void Advance(const Crew::FCast& K,double Dt,double Travel)
        {
            if(!(Dt>0.)||!Live(K))return;
            // A teleport between galleries never counts. Allow the instantaneous
            // start of an evade and integrate real distance, independent of frame rate.
            if(K.Hero==Crew::Kest&&Pressure<1.&&K.Dash>0&&Travel>0.&&Travel<=72.+Dt*4700.)
                Pressure=Limit(Pressure+Travel/K.Dash,1.);
            Elapsed+=Dt;
        }
        bool Commit(const Crew::FCast& K,int Strikes,float LaunchedAt,float Now)
        {
            if(!Ready(K)||Strikes<=0||Strikes>Targets(K))return false;
            if(K.Hero==Crew::Suri)
            {
                if(!Ray(K,LaunchedAt,Now))return false;
                Last=LaunchedAt;
                if(Bright>0){--Bright;++Spent;}
            }
            else Pressure=Limit(Pressure-1.,1.);
            ++Launched;
            Hits+=Strikes;
            Next=Elapsed+K.Interval;
            return true;
        }
    };
}
