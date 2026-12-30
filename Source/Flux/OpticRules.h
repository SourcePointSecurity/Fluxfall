#pragma once
#include <cmath>

// Work in apparent magnification. At any given zoom a stick deflection or
// mouse delta moves the same distance on the retina as it would in base ADS.
// No shot spread, ray origin, recoil, aim assist, ammo or damage is changed.
namespace FluxOptics
{
constexpr double HalfRad=.0087266462599716478846;
constexpr double Limit(double X,double A,double B){return X<A?A:X>B?B:X;}
constexpr double Ease(double X)
{
    const double U=Limit(X,0.,1.);
    return U*U*(3.-2.*U);
}
constexpr double Booster(int Group){return Group==2?1.65:Group==1?1.45:1.25;}
constexpr bool CanAdjust(bool Aiming,float Aim,bool Toggle)
{
    return Aiming&&(Toggle||Aim>=.55f);
}
inline double Power(double Horizontal)
{
    return std::tan(94.*HalfRad)/std::tan(Limit(Horizontal,20.,110.)*HalfRad);
}
inline double Fov(double Base,double Ratio)
{
    if(Ratio<=1.)return Base;
    return std::atan(std::tan(Base*HalfRad)/Ratio)/HalfRad;
}
inline double AimGain(double Base,double View)
{
    if(Base==View)return 1.;
    return std::tan(View*HalfRad)/std::tan(Base*HalfRad);
}
struct FPower
{
    int Family=-1;
    double Mix=0,Seconds=0;
    bool High=false;
    void Equip(int Id){if(Id!=Family){Family=Id;Mix=Seconds=0;High=false;}}
    bool Step(double Dt,bool Available,bool Steady,bool Toggle,bool More,bool Less)
    {
        Seconds=Seconds>Dt?Seconds-Dt:0.;
        if(!Available){High=false;Mix=0;return false;}
        const bool Before=High;
        if(Steady)
        {
            if(Toggle)High=!High;
            else if(More!=Less)High=More;
        }
        if(Before!=High)Seconds=1.45;
        const double StepTime=Limit(Dt,0.,.05)/.155;
        Mix=Limit(Mix+(High?StepTime:-StepTime),0.,1.);
        return Before!=High;
    }
    double Ratio(int Group,double Aim)const
    {
        return 1.+(Booster(Group)-1.)*Ease(Mix)*Ease((Aim-.24)/.76);
    }
};
struct FReticle
{
    double Alpha=0,Radius=0;
    bool Inside=false;
    bool HideReadout=false;
};
inline FReticle Read(double Aim,double OffX,double OffY,double ProjectedRadius,double PixelUnit)
{
    if(PixelUnit<=0||ProjectedRadius<6*PixelUnit||Aim<=.42)return {};
    const double Delta=std::sqrt(OffX*OffX+OffY*OffY);
    const double Clarity=Ease((ProjectedRadius-Delta)/(ProjectedRadius*.52));
    const double Alpha=Clarity*Ease((Aim-.42)/.47);
    return {Alpha,Limit(ProjectedRadius-Delta,0.,226.*PixelUnit),Alpha>.15};
}
}
