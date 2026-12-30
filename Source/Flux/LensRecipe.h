#pragma once
#include "OpticRules.h"

namespace FluxGlass
{
enum EProfile : int
{
    Factory=0,Iron,Reflex,Pinpoint,Scout,Rangefinder,Nocturne,Marksman,Sniper
};
constexpr int Safe(int Value){return Value>=0&&Value<=Sniper?Value:Factory;}

struct FGlass
{
    double Low,High;
    double Shade;
    int Ink;
    bool Range;
};
inline constexpr FGlass Lenses[]={
    {0,0,0,0,false},          // Preserve the original receiver.
    {1.05,1.45,.00,2,false}, // Iron post.
    {1.25,1.85,.02,3,false}, // Open reflex.
    {1.40,2.30,.07,1,false}, // Single point.
    {1.80,3.40,.19,4,false}, // Scout.
    {2.10,4.50,.40,2,true},  // Rangefinder.
    {1.60,3.20,.23,3,false}, // Nocturne.
    {2.60,5.50,.54,8,true},  // Marksman.
    {3.50,8.00,.72,8,true}   // Sniper.
};
static_assert(sizeof(Lenses)/sizeof(FGlass)==Sniper+1);
inline const FGlass& Objective(int Profile){return Lenses[Safe(Profile)];}

struct FView
{
    double Angle,Gain;
};
inline FView Zoom(int Profile,int Group,double Degrees,double Aim,const FluxOptics::FPower& Ring)
{
    const double Base=94.-Aim*Degrees;
    double Camera;
    if(!Safe(Profile))
        Camera=FluxOptics::Fov(Base,Ring.Ratio(Group,Aim));
    else
    {
        const auto& Lens=Objective(Profile);
        const double Low=FluxOptics::Fov(94.,Lens.Low);
        const double Ramp=FluxOptics::Ease(Ring.Mix)*FluxOptics::Ease((Aim-.24)/.76);
        Camera=FluxOptics::Fov(94.-Aim*(94.-Low),1.+Ramp*(Lens.High/Lens.Low-1.));
    }
    return {Camera,FluxOptics::AimGain(Base,Camera)};
}
// Factory displays are limited to 20 degrees. An 8x optical view is narrower.
inline double Apparent(double Degrees)
{
    return std::tan(94.*FluxOptics::HalfRad)/std::tan(FluxOptics::Limit(Degrees,10.,110.)*FluxOptics::HalfRad);
}
// Shift the readout toward the lower right as the projected bore grows.
// The eight-power tube can fill the entire height. Preserve the outer safe
// margin and leave the calibrated central grid untouched on every preset.
struct FCallout
{
    double X,Y;
};
constexpr FCallout Readout(double HalfScreen,double Aperture,double Scale,double Width)
{
    if(Scale<=0.||HalfScreen<Width+Scale*140.)return {};
    const double R=FluxOptics::Limit(Aperture/Scale,0.,226.);
    const double Side=FluxOptics::Limit(1.8*R+18.,116.,(HalfScreen-Width)/Scale-24.);
    return {Side*Scale,(106.+32.*FluxOptics::Ease((R-174.)/52.))*Scale};
}
struct FDesign
{
    int Profile,Pattern,Ink;
    bool Default;
};
inline FDesign Design(int Profile,int Pattern,int Ink)
{
    Profile=Safe(Profile);
    Pattern=Safe(Pattern);
    Ink=Safe(Ink);
    return {Profile,Pattern?Pattern:Profile,Ink?Ink:Objective(Profile).Ink,!Profile&&!Pattern&&!Ink};
}
}
