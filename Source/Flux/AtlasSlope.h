#pragma once
#include "AtlasMotion.h"

namespace AtlasSlope
{
    using AtlasMotion::V;
    inline double Dot(V A,V B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
    inline double Limit(double X,double A,double B){return X<A?A:X>B?B:X;}
    inline V Unit(V A)
    {
        const double Length=std::sqrt(Dot(A,A));
        return Length>1.e-8?A*(1./Length):V{};
    }
    struct FExposure
    {
        V Normal,Span;
        int Samples=0;
        void See(V N,V A,V B)
        {
            Normal=Normal+N;
            Span=Span+Unit(A)+Unit(B);
            Samples+=2;
        }
        // Positive where adjacent edges reach towards the facing normal.
        // The signed result separates sheltered cuts from exposed spines.
        double Recess()const
        {
            return Samples?Limit(2.61*Dot(Unit(Normal),Span)/Samples,-1.,1.):0.;
        }
    };
    struct FField
    {
        double U,Across,Height,Style,Strength,Recess;
    };
    inline double Azimuth(V Point){return std::atan2(Point.Y,Point.X)/(2.*AtlasMotion::Pi);}
    inline FField Map(V P,double Origin,bool Mountain,int Climate,double Hollow)
    {
        // Unwrap around one corner of each independent triangle. Both
        // texture samples use integer angular slopes across the back seam.
        double Turn=Azimuth(P);
        if(Turn-Origin>.5)Turn-=1.;
        else if(Turn-Origin<-.5)Turn+=1.;
        const double R=std::hypot(P.X,P.Y);
        const double X=P.X/R,Y=P.Y/R;
        const bool Near=Mountain&&R<207.;
        const double Course=Near?15.:Mountain?19.:22.;
        const double Altitude=Near?74.:Mountain?83.:99.;
        const double D=R-(Near?176.:Mountain?241.:358.);
        const double U=Turn*Course+.41*Y+.165*X*Y+.0047*D;
        const double VCoord=P.Z/Altitude+.0041*D+.203*X+(Near?.614:.0);
        const int Style=Mountain?(Near?0:1):Climate==2?2:3+Climate;
        const double Aim=Limit((X-.725)/.233,0.,1.);
        const double Strength=(Mountain?1.:.782)*(1.-.787*Aim*Aim*(3.-2.*Aim));
        return {U,VCoord,P.Z,double(Style),Strength,Hollow};
    }
}
