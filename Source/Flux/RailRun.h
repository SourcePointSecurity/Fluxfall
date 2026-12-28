#pragma once
#include <cmath>
#include <initializer_list>

namespace Railhead
{
constexpr double HalfTrack=2560.,HalfStrip=460.,PadRadius=198.,Period=16.,Warn=4.,Live=8.,ClearAt=11.;
constexpr double ReturnReach=1350.;
constexpr float Drag=.65f,Rate=.83f,Stagger=1.60f;
struct FSignal
{
    double Along=0,Across=0,Z=0,Speed=0;
    bool Sprint=false,Grounded=false,Immune=false,Occluded=false;
};
inline bool Touched(double X,double Y,double Start,double End,double HalfWidth=HalfStrip)
{
    if(std::abs(Y)>HalfWidth||std::abs(X)>HalfTrack)return false;
    return std::abs(X-End)<=81.||std::abs(X-Start)<=81.||(Start<X)!=(End<X);
}
struct FRun
{
    double Time=0,LastBar=0;
    float Slow=0;
    int Sign=1,Passes=0,Alerts=0,Switched=0,Tags=0,Escapes=0,Locked=-1;
    bool Captured=false,Resolved=false;
    double FirstCall()const{return Passes?Warn:1.25;}
    bool Warning()const{return Time>=FirstCall()&&Time<Live;}
    bool Sweeping()const{return Time>=Live&&Time<ClearAt;}
    bool Green()const{return Captured&&Time<ClearAt;}
    double Bar()const
    {
        const double T=Time<Live?Live:Time>ClearAt?ClearAt:Time;
        return Sign*HalfTrack*(T-9.5)/1.5;
    }
    // Half a cosine on a long rail. At the cycle seam both position and
    // velocity agree. Direction changes outside the combat perimeter.
    double Car()const{return Sign*14100.*std::sin((Time-9.5)*3.14159265358979323846/Period);}
    double Heading()const
    {
        const double T=Time<.84?0.:Time>2.16?1.:(Time-.84)/1.32;
        const double Turn=T*T*(3.-2.*T);
        return (Sign>0?1.-Turn:Turn)*180.;
    }
    void Tick(float Dt,const FSignal& In)
    {
        if(Dt<=0)return;
        if(Dt>.1f)Dt=.1f;
        LastBar=Bar();
        const double Start=Time;
        Time+=Dt;
        if(Time>=Period)
        {
            Time-=Period;Sign=-Sign;Captured=Resolved=false;Locked=-1;
            LastBar=Bar();
        }
        Slow=Slow>Dt?Slow-Dt:0.f;
        if(Start<FirstCall()&&Time>=FirstCall())++Alerts;
        if(Start<Live&&Time>=Live)++Passes;
        if(!Captured&&Warning()&&In.Sprint&&In.Grounded&&In.Speed>=360.&&In.Z<153.&&In.Z>46.&&!In.Occluded)
        {
            for(int S:{-1,1})
            {
                const double DX=In.Along-S*1430.,DY=In.Across-S*235.;
                if(DX*DX+DY*DY<=PadRadius*PadRadius)
                {
                    Captured=true;Locked=S>0?1:0;++Switched;
                }
            }
        }
        if(!Resolved&&!Captured&&Time>=Live&&Start<ClearAt&&Touched(In.Along,In.Across,LastBar,Bar()))
        {
            Resolved=true;
            if(In.Z<147.&&In.Z>46.&&In.Grounded&&!In.Immune&&!In.Occluded){Slow=Drag;++Tags;}
            else ++Escapes;
        }
    }
};
}
