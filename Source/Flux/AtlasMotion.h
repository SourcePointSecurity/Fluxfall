#pragma once
#include <cmath>

// All anchors and local pivots below use metres. Exported RailArt meshes
// use four units per metre and are mounted with a 25 cm component scale.
namespace AtlasMotion
{
    constexpr double Pi=3.141592653589793,Rad=Pi/180.,Scale=25.;
    constexpr int Hearthrift=1,Frostharp=2,Rainwright=3,MaxParts=5;
    constexpr bool Eligible(int Zone,int Plan,int Mood)
    {
        return Zone>=Hearthrift&&Zone<=Rainwright&&Plan>=0&&Mood>=0&&Mood<=2;
    }
    // Keep the rock formations behind the existing 426 m terraces. A uniform
    // scale preserves the intended opening angle while retaining parallax.
    constexpr double Size(int Zone){return Zone==Hearthrift?1.48:Zone==Frostharp?1.58:1.;}
    constexpr int Pieces(int Zone){return Zone==Hearthrift?1:Zone==Frostharp?5:Zone==Rainwright?3:0;}
    struct V
    {
        double X=0,Y=0,Z=0;
        V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
        V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
        V operator*(double T)const{return {X*T,Y*T,Z*T};}
    };
    struct FJoint
    {
        V P;
        double Yaw=0,Roll=0,Pitch=0;
        V At(V Q)const
        {
            const double A=Yaw*Rad,R=Roll*Rad,B=Pitch*Rad;
            const double Y=Q.Y*std::cos(R)+Q.Z*std::sin(R);
            const double K=Q.Z*std::cos(R)-Q.Y*std::sin(R);
            const double X=Q.X*std::cos(B)-K*std::sin(B);
            return P+V{X*std::cos(A)-Y*std::sin(A),Y*std::cos(A)+X*std::sin(A),
                       Q.X*std::sin(B)+K*std::cos(B)};
        }
    };
    struct FFrame
    {
        FJoint Base;
        FJoint Part[MaxParts];
        double Power=0,Extent=1.;
        V Glow;
        V At(int I,V Q={})const{return Base.At(Part[I].At(Q)*Extent);}
    };
    inline double Bearing(int Zone,int Plan,int Mood,bool Split)
    {
        // Leave both the eclipse and ship berths in their original windows.
        // Negative is the quieter side of an unshifted Nightglass district.
        const double Side=Split&&(Plan+Mood+Zone)%2?1.:-1.;
        if(Zone==Frostharp)return Side>0.?100.:-96.;
        if(Zone==Hearthrift)return Side*(87.+(Plan%5));
        return Side*(88.+(Plan%4));
    }
    inline V Cable(double T)
    {
        return {79.-11.*T,-98.+199.*T,144.+8.*T-88.*T*(1.-T)};
    }
    inline double SeaPhase(int Plan,int Mood){return ((Plan*5+Mood*7)%13-6)*.068;}
    constexpr double Voyage=108.;
    inline FFrame Pose(int Zone,int Plan,int Mood,bool Split,double Time)
    {
        FFrame F{};
        if(!Eligible(Zone,Plan,Mood))return F;
        F.Extent=Size(Zone);
        const double BearingDeg=Bearing(Zone,Plan,Mood,Split);
        const double Az=BearingDeg*Rad;
        const V Out{std::cos(Az),std::sin(Az),0.},Along{-std::sin(Az),std::cos(Az),0.};
        const double Offset=.71*Plan+.371*Mood;
        if(Zone==Rainwright)
        {
            // The carrier follows the tangent of an offshore service loop.
            // The bank follows centripetal acceleration at the current speed.
            const double W=2.*Pi/Voyage;
            const double A=SeaPhase(Plan,Mood)+W*Time;
            const double U=std::cos(A),S=std::sin(A);
            const double VX=61.*S,VY=114.*U;
            const double Speed=std::hypot(VX,VY);
            const double Bank=-std::atan2(61.*114.*W*W/Speed,9.81)/Rad;
            const double Heave=155.+7.6*std::sin(A-.4)+2.65*std::sin(3.*A+.6);
            const double Slope=7.6*std::cos(A-.4)+7.95*std::cos(3.*A+.6);
            F.Base={Out*(341.-61.*U)+Along*(114.*S)+V{0,0,Heave},
                    BearingDeg+std::atan2(VY,VX)/Rad,Bank,std::atan2(Slope,Speed)/Rad};
            const double Pump=.5+.5*std::sin(2.*Pi*Time/18.+Offset);
            F.Power=.14+.86*Pump*Pump;
            for(int I=0;I<2;++I)
            {
                const double Sign=I==0?-1.:1.;
                const double Reef=9.+39.*F.Power+2.*std::sin(A*4.+Sign*.76);
                F.Part[I+1]={{-9.,Sign*12.8,5.6},0.,-Sign*Reef};
            }
            F.Glow=V{.235,.748,.816}*(.89+.48*F.Power);
        }
        else if(Zone==Hearthrift)
        {
            // The sculpt is centred on a local datum 55 m above its foot.
            F.Base={(Out*426.+V{0,0,55.})*F.Extent,180.+BearingDeg};
            const double T=Offset+Time*.349;
            const double Tide=.5+.5*std::sin(T+.31*std::sin(.67*T));
            F.Power=.11+.89*Tide*Tide;
            F.Glow={1.21+.83*F.Power,.174+.393*F.Power,.028+.045*F.Power};
        }
        else
        {
            F.Base={Out*(381.*F.Extent),180.+BearingDeg};
            const double T=Time*.197+Offset;
            const double Turn=Time*6.83-8.42*std::cos(T);
            F.Power=.54+.27*std::sin(T)+.14*std::sin(.42*T);
            F.Part[1]={{33,-77,144},Turn+37.};
            F.Part[2]={{44,0,162},-Turn*.81+98.};
            F.Part[3]={{25,87,145},Turn*1.065-18.};
            const double Travel=.5+.43*std::sin(Time*.071+Offset);
            const double Roll=-2.5*std::sin(.307*Time+Offset);
            F.Part[4]={Cable(Travel),3.16,Roll};
            F.Glow=V{.327,.871,.856}*(.73+.34*F.Power);
        }
        return F;
    }

    // The visual clock advances only on an ordinary frame. Reduced motion
    // pauses in place. Returning from a menu or hitch cannot skip a pass.
    struct FClock
    {
        double Last=0,Time=0,DrawAt=0;
        bool Step(double Now,bool Still)
        {
            if(!std::isfinite(Now)||Now<=Last)return false;
            const double Elapsed=Now-Last;
            Last=Now;
            if(Still||Elapsed>.25)return false;
            Time+=Elapsed;
            if(Time+1.e-7<DrawAt)return false;
            constexpr double Hz=24.;
            DrawAt=(std::floor(Time*Hz+.000001)+1.)/Hz;
            return true;
        }
    };
}
