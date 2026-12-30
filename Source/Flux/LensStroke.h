#pragma once
#include "LensRecipe.h"

// Pixel-safe vector sights shared by the Gunsmith and the aiming HUD. Center
// always stays open except for the pin. Distances use the live aperture.
namespace FluxGlass
{
constexpr int TickMils(double Focal)
{
    return Focal>=2200?5:Focal>=1100?10:Focal>=550?20:40;
}
inline double TickPixels(double Focal,double Unit)
{
    return Focal*std::tan(TickMils(Focal/Unit)*.001);
}
template<class Segment>
void Stroke(int Pattern,double Radius,double Unit,double Focal,double Kick,Segment Line)
{
    if(!(Radius>0&&Unit>0))return;
    const double R=Radius;
    const auto Dist=[&](double X){return FluxOptics::Limit(X*Unit,0.,R);};
    const double Gap=FluxOptics::Limit(5.2*Unit,0.,.28*R);
    const double Recoil=FluxOptics::Limit(Kick,0.,1.);
    const auto RadiusArc=[&](double A,double B,double Size,double Thickness,int Pieces)
    {
        for(int I=0;I<Pieces;++I)
        {
            const double T=A+(B-A)*I/Pieces,U=A+(B-A)*(I+1)/Pieces;
            Line(Size*std::cos(T),Size*std::sin(T),Size*std::cos(U),Size*std::sin(U),Thickness);
        }
    };
    // Always leave hit confirmation on the diagonals and the aim dot clear.
    constexpr double Pi=3.141592653589793;
    switch(Pattern)
    {
    case Iron:
        for(int S:{-1,1})
        {
            const double X=S*Dist(9.)*.94;
            Line(X,-Gap*.6,X,Gap*1.15,1.65);
            Line(X,Gap*1.15,S*Dist(15.)*.86,Gap*1.15,1.65);
        }
        Line(0,Gap*.87,0,Dist(13.),1.98);
        break;
    case Reflex:
    {
        const double Size=Dist(14.+4.*Recoil);
        for(int S:{-1,1})
        {
            const double A=S>0?0.:Pi;
            RadiusArc(A-1.02,A+1.02,Size,1.6,9);
            if(R-Size>3.*Unit)Line(S*Size,0,S*Dist(20.+4.*Recoil),0,1.3);
        }
        break;
    }
    case Pinpoint:
        // One fine dot. No other geometry competes with distant targets.
        break;
    case Scout:
        for(int S:{-1,1})
        {
            const double D=Dist(19.+5.*Recoil);
            Line(0,Gap*.68,S*D*.73,D*.67,1.7);
            if(R>22*Unit)Line(S*D*.94,0,S*Dist(30.),0,1.05);
        }
        break;
    case Rangefinder:
    {
        const double Ruler=Dist(50.);
        for(int S:{-1,1})
        {
            Line(S*Gap,0,S*Ruler,0,1.05);
            for(int I=1;I<=3;++I)
            {
                const double D=I*10.*Unit;
                if(D+5.*Unit>Ruler)break;
                Line(S*D,-Unit*2.,S*D,Unit*2.,1.);
            }
        }
        for(int I=1;I<=4;++I)
        {
            const double D=I*9.*Unit,Width=(2.+I*1.65)*Unit;
            if(D+4.*Unit>Ruler)break;
            Line(-Width,D,Width,D,1.16);
        }
        break;
    }
    case Nocturne:
    {
        const double D=Dist(13.+4.*Recoil);
        for(int I=0;I<4;++I)
        {
            const double X=I==0?D:I==2?-D:0.;
            const double Y=I==1?D:I==3?-D:0.;
            for(int S:{-1,1})Line(X,Y,.71*X-S*.29*Y,.71*Y+S*.29*X,1.85);
        }
        break;
    }
    case Marksman:
    case Sniper:
    {
        const double End=R*.97;
        for(int S:{-1,1})
        {
            Line(S*Gap,0,S*End,0,1.1);
            Line(0,S*Gap,0,S*End,1.1);
            if(Pattern==Marksman)
            {
                Line(S*End*.69,0,S*End,0,2.3);
                Line(0,S*End*.69,0,S*End,2.3);
            }
            else if(Focal>0.)
            {
                const double Spacing=TickPixels(Focal,Unit);
                for(int Tick=1;Tick<=12;++Tick)
                {
                    const double At=Focal*std::tan(.001*TickMils(Focal/Unit)*Tick);
                    if(At+4.*Unit>=End)break;
                    if(At<=Gap||Spacing<2.*Unit)continue;
                    const double H=Tick%2?2.*Unit:4.*Unit;
                    Line(S*At,-H,S*At,H,1.);
                    if(S>0)Line(-H,At,H,At,1.);
                }
            }
        }
        break;
    }
    }
}
}
