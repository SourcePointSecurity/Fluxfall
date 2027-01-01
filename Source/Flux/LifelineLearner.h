#pragma once
// Test-only policy. Drives the same raw thumb axes as the player.
// No direct writes to the view, actors, or mission state.
#include "LastStandPolicy.h"

namespace LifelineHarbor
{
// A separate test policy may act on the lift hint exactly once. Require
// time to read it and an ordinary controller aim on a real intruder.
struct FLanceLesson
{
    bool Enabled=false;
    int Frames=0,Attempts=0,Before=0,Selected=0,Inside=0,Impacts=0;
    float Reading=0,Exposed=0;
    void Observe(float Dt,bool Visible)
    {
        Reading=Visible?Reading+Dt:0;
        if(Visible){Exposed+=Dt;++Frames;}
    }
    bool TryCall(bool RingAim,bool Live,int Calls)
    {
        if(!Enabled||Attempts||Reading<.4f||!RingAim||!Live)return false;
        Attempts=1;Before=Calls;
        return true;
    }
};
struct FTrainingStick
{
    LastStand::FServo Horizontal,Vertical;
    FTrainingStick(){Center();}
    void Center()
    {
        // Sightline samples raw input and applies the configured dead zone.
        // Do not add the engine axis dead zone a second time.
        Horizontal.Dead=Vertical.Dead=Horizontal.Last=Vertical.Last=0.;
    }
    FluxPad::FPair Move(double Yaw,double Pitch,double PrevX,double PrevY,double XRate,double YRate,double Dt,double Zone)
    {
        if(Dt<=0.||XRate<=0.||YRate<=0.){Center();return {};}
        // Only the present bearing. No velocity lead. Remain inside a
        // real circular stick gate, including on diagonal turns.
        Horizontal.Input(Yaw,Horizontal.Last,PrevX,XRate,Dt,Zone);
        Vertical.Input(Pitch,Vertical.Last,PrevY,YRate,Dt,Zone);
        const double Length=std::sqrt(Horizontal.Last*Horizontal.Last+Vertical.Last*Vertical.Last);
        if(Length>.84)
        {
            Horizontal.Last*=.84/Length;Vertical.Last*=.84/Length;
        }
        return {Horizontal.Last,Vertical.Last};
    }
};
// The comparison pilot may help nearby casualties during the return
// trip. Once the player enters the lift, both policies protect the ring.
constexpr bool StayAtPad(bool Lift,bool Boarded,bool RescuePilot)
{
    return Lift&&(!RescuePilot||Boarded);
}
constexpr bool InReach(double Distance,double Facing,bool Priority,bool Kept)
{
    if(Priority)return Distance<=5300.;
    return Distance<=3900.&&(Distance<=1050.||Kept||Facing>=.17);
}
constexpr bool PatientTrigger(double Seconds,double Error,double Range)
{
    // Slightly wider close quarters trigger window, with time to settle
    // when transferring to another body in a crowd.
    return Seconds>=.32&&Error<(Range<=650.?5.:Range<=1500.?3.15:1.85);
}
}
