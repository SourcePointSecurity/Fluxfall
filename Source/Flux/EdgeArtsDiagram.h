#pragma once
#include "EdgeArtsRules.h"

namespace EdgeArts
{
// Top-down projection of an unobstructed strike, in a 248 x 220 viewport.
// Sample the resolver itself, with zero victim radius to show the minimum
// reach. A jump shows only its first relay rather than implying free range.
struct FSketch
{
    FShape Shape;
    double X=124.,Y=0.,Scale=1.,First=0.;
    enum ERegion:int { None,Direct,Secondary };
    static FSketch Make(const FStroke& Strike,const EdgeLaw::FStats& Stats)
    {
        FSketch V;
        V.Shape=FShape::Make(Strike,Stats);
        const auto& S=V.Shape;
        const double Reach=S.Reach;
        V.First=.60*Reach;
        // With a long handle and small impact zone, a hit near the tip
        // makes the secondary splash readable outside the direct cone.
        if(S.Jumps()&&V.First+S.Radius*.63<Reach)V.First=Reach-S.Radius*.63;
        double Front=Reach;
        double Back=S.Cosine<0.?-Reach*S.Cosine:0.;
        double Side=S.Cosine<0.?Reach:Reach*std::sqrt(1.-S.Cosine*S.Cosine);
        if(S.Pattern==EPattern::Circle)Side=Back=Reach;
        if(S.Pattern==EPattern::Fork)Side=.74*Reach;
        if(S.Pattern==EPattern::Line){Side=S.Radius;Back=0.;}
        if(S.Jumps())
        {
            if(S.Radius>Side)Side=S.Radius;
            if(V.First+S.Radius>Front)Front=V.First+S.Radius;
            if(S.Radius>V.First+Back)Back=S.Radius-V.First;
        }
        const double Horizontal=110./(Side>.01?Side:1.);
        const double Vertical=186./(Front+Back>.01?Front+Back:1.);
        V.Scale=Horizontal<Vertical?Horizontal:Vertical;
        V.Y=110.+(Front-Back)*.5*V.Scale;
        return V;
    }
    double Target()const{return Y-First*Scale;}
    ERegion Region(double U,double V)const
    {
        const double Offset=(U-X)/Scale,Along=(Y-V)/Scale;
        const double D2=Offset*Offset+Along*Along;
        if(D2<=.01)return None;
        const double Distance=std::sqrt(D2);
        if(Shape.Lead(Distance,Along/Distance,Offset/Distance,0.))return Direct;
        if(!Shape.Follow(Distance,0.))return None;
        if(Shape.Pattern==EPattern::Circle)return Secondary;
        return Shape.InJump(Offset*Offset+(Along-First)*(Along-First))?Secondary:None;
    }
    constexpr double Pulse(double Clock,bool Animated)const
    {
        if(!Animated)return .75;
        const double Phase=Clock/2.7;
        const double T=Phase-int(Phase);
        return T*(2.-T);
    }
};
}
