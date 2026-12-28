#pragma once
#include "RailRun.h"
#include "SightlineRules.h"
namespace Railhead
{
// Deterministic probes are shared by the portable suite and UE automation.
inline int Validate()
{
    for(int Hz:{20,30,60,72,90,120,144,240})
    {
        for(int Test=0;Test<8;++Test)
        {
            FRun R;
            int SlowFrames=0;
            for(int Frame=0;Frame<Hz*32+2;++Frame)
            {
                const int Sign=R.Sign;
                const double Previous=R.Car();
                FSignal Q;
                Q.Z=98.;Q.Grounded=true;Q.Along=0.;
                if(Test==1||Test==2||Test==5||Test==6)
                {
                    Q.Sprint=Test!=5;Q.Speed=999.;
                    Q.Along=Sign*1430.;Q.Across=Sign*235.;
                    Q.Occluded=Test==6;
                    if(Test==2)Q.Grounded=false;
                }
                if(Test==3)Q.Immune=true;
                if(Test==4)Q.Across=461.;
                if(Test==7){Q.Grounded=false;Q.Z=219.;}
                R.Tick(1.f/Hz,Q);
                if(std::abs(Previous-R.Car())>2770./Hz)return 1;
                if(R.Slow>0)++SlowFrames;
                if(R.Green()&&R.Slow>0)return 2;
            }
            if(R.Passes!=2||R.Alerts!=2||R.Sign!=1)return 3;
            if(R.Switched!=(Test==1?2:0))return 4;
            if(R.Tags!=(Test==0||Test==5?2:0))return 5;
            if(R.Escapes!=(Test==2||Test==3||Test==6||Test==7?2:0))return 6;
            if(std::abs(SlowFrames-Drag*Hz*R.Tags)>2.1)return 7;
        }
    }
    if(!Touched(0.,460.,-177.,132.)||Touched(2561.,0.,2400.,2560.)||
        Touched(0.,-461.,-33.,31.)||!Touched(-710.,1349.,-570.,-711.,ReturnReach))return 8;
    // Input through the same sprint latch and radial/clamped movement as
    // the pawn. Blend speed up from zero under its standard acceleration;
    // allow 650 ms on top of the alert to notice and 320 ms to turn.
    for(int Hz:{20,30,60,120,240})for(double Range:{2000.,4000.})
    for(int Sign:{-1,1})for(int Mode:{0,1})for(int Toggle:{0,1})for(int Block:{0,1,2})
    {
        FRun R;
        const float Dt=1.f/Hz;
        FluxPad::FConfig Pad;Pad.V[FluxPad::Mode]=float(Mode);
        bool Click=false,State=false;
        double Speed=0,Travel=0;
        for(int F=0;F<Hz*8;++F)
        {
            const bool Drive=R.Time>=1.9;
            const bool Active=FluxPad::Sprint(State,Toggle!=0,Drive&&!Click,Drive,Block==1,Block==2,false);
            Click|=Drive;
            const double Stick=FluxPad::Map(Pad,false,{0,1},{0,1}).Radius();
            const double Limit=Stick*(Active?1060.:660.);
            if(Drive)Speed=Speed+2048.*Dt<Limit?Speed+2048.*Dt:Limit;
            Travel+=Speed*Dt;
            FSignal P;
            P.Sprint=Active;P.Grounded=true;P.Speed=Speed;P.Z=98.;
            const double Walk=Travel-Range-.32*Limit;
            const double Len=std::sqrt(1430.*1430.+235.*235.);
            P.Along=Sign*1430.*Walk/Len;
            P.Across=Sign*235.*Walk/Len;
            if(Walk<0)P.Across=-6000.;
            R.Tick(Dt,P);
        }
        if(R.Switched!=(Block==0?1:0))return 9;
    }
    return 0;
}
}
