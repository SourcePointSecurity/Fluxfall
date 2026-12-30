#pragma once
#include "CausewayRules.h"

namespace Crossrail
{
constexpr int First=Causeway::First+Causeway::Total,Total=12;
constexpr double Radius=200.,PadX=1970.,PadY=707.,West=-1010.,East=3090.,Side=992.;
constexpr double Duration=24.;
constexpr int Capacity=8;
constexpr float Drag=.47f;

enum EMode : int { Waiting=0, Brake=1, Screen=2 };
enum EStep : int { Still=0, Slowing=1, Protected=2, Refilled=3, Spent=4 };
constexpr bool InField(double X,double Y,double Z)
{
    return X>=West&&X<=East&&Y>=-Side&&Y<=Side&&Z>=-80.&&Z<=460.;
}
constexpr bool Over(double XY2,double Z)
{
    return XY2>=0.&&XY2<=Radius*Radius&&Z>=-28.&&Z<=292.;
}

// A pad is a choice for one reinforcement wave. Crossing is required even
// after an early wave clear. A player camping on a pad cannot chain effects.
struct FRun
{
    int Mode=Waiting,LastWave=0,Occupied=0,Charges=0;
    double Begin=0.,Stop=-1.;
    constexpr bool Ready()const{return Mode==Waiting&&LastWave==0;}
    constexpr bool Live(int Which,double Now)const
    {
        return Which!=Waiting&&Mode==Which&&Now>=Begin&&Now<Stop;
    }
    constexpr int Advance(int Wave,double Now,int Foot)
    {
        if(Wave<1||!(Now>=0.)||Foot<Waiting||Foot>Screen)return Still;
        const bool Crossed=Foot!=Waiting&&Occupied!=Foot;
        Occupied=Foot;
        int Event=Still;
        if(Mode!=Waiting&&Now>=Stop)
        {
            Mode=Waiting;Charges=0;Event=Spent;
        }
        if(Mode==Waiting&&LastWave>0&&Wave>LastWave)
        {
            LastWave=0;Event=Refilled;
        }
        if(!Ready()||!Crossed)return Event;
        Mode=Foot;LastWave=Wave;Begin=Now;Stop=Now+Duration;
        Charges=Mode==Screen?Capacity:0;
        return Mode==Screen?Protected:Slowing;
    }
    constexpr float Pace(bool Boss,double X,double Y,double Z,double Now)const
    {
        return !Boss&&Live(Brake,Now)&&InField(X,Y,Z)?Drag:1.f;
    }
    constexpr bool Block(bool Boss,double X,double Y,double Z,double Now)
    {
        if(Boss||!Live(Screen,Now)||Charges<=0||!InField(X,Y,Z))return false;
        if(!--Charges)Mode=Waiting;
        return true;
    }
};
}
