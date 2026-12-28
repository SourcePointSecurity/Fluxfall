#pragma once
#include "TandemRun.h"
#include <cmath>

// Pure presentation. No mutation of puzzle state and no simulation random stream.
namespace Tandem::Court
{
inline double Clip(double X){return X<0.?0.:X>1.?1.:X;}
inline double Smooth(double X){X=Clip(X);return X*X*(3.-2.*X);}
inline double Fraction(double X){return X-std::floor(X);}
inline double EaseNear(double X,double Target,double Delta)
{
    return X+(Target-X)*(1.-std::exp(-9.*Delta));
}
inline double SeatY(int I){return 611.*(I-1);}
inline int Budget(int Tier){return Tier==1?15:Tier==2?36:0;}

// A 12 degree protected cone around both flyers and 5.7 around
// crosshair. Boss danger takes absolute priority over all card uploads.
inline double Visibility(double Look,double Ally0,double Ally1)
{
    if(Look<.24||Look>.995||Ally0>.977||Ally1>.977)return 0.;
    return Smooth((.995-Look)/.014)*Smooth((Look-.24)/.23);
}
inline double Power(double Flash,bool Gentle,double Aim,double Damp,bool Warning)
{
    return Warning?0.:Clip(Flash)*Clip(Damp)*(Gentle?.23:1.)*(1.-.95*Clip(Aim));
}

// Distinct mechanical responses without bounce or overtravel. The
// pneumatic stroke pauses at the intermediate collar before locking.
inline double Raise(int Z,double Age,bool Gentle)
{
    if(Gentle)return 104.*Smooth(Age/1.03);
    if(Z==0)return 104.*Smooth(Age/.84);
    if(Z==1)return 60.*Smooth(Age/.49)+44.*Smooth((Age-.58)/.38);
    return 52.*(1.-std::cos(3.141592653589793*Clip(Age/.97)));
}

struct FPigment
{
    double Lift=0.,Power=.08,Floor=.055;
};
struct FDrop
{
    double X,Y,Z,DX,DY,DZ,W,H,Gain,Heat;
};
struct FDrive
{
    int Last=-1,Stage=0;
    double At=0.,Puff=8.,Pulse=0.,Damp=1.;
    double Rest[3]{},Work[3]{};
    bool Gilded[3]{};
    FPigment Ink[3]{};

    void Step(const TandemRun::FRelay& R,TandemRun::EEvent Event,
              double Dt,bool Warning,bool Gentle,double Flash)
    {
        if(!R.Active()||Dt<=0.||!std::isfinite(Dt))return;
        At+=Dt;
        Damp=EaseNear(Damp,Warning?.26:1.,Dt);
        Puff+=Dt;
        using namespace TandemRun;
        if(Event==EEvent::Pickup||Event==EEvent::Answer)Puff=0.;
        if(Event==EEvent::Joined||Event==EEvent::Gold){
            Last=R.Goal();
            Stage=R.Links;
            Gilded[Last]=Event==EEvent::Gold;
        }
        const ETask Job=R.Task();
        const bool Working=Job!=ETask::Done&&Job!=ETask::Strike&&Job!=ETask::Transit;
        // The small current over the seat anticipates a playable chime, the
        // pressure handoff or the change of star. It never flashes on a timer.
        const double Note=Job==ETask::Chime?Smooth((R.Pulse()-.49)/.17)*
            Smooth((1.-R.Pulse())/.1):0.;
        const double Fill=Job==ETask::Chime?Note:Smooth(Puff/.26)*Smooth((1.6-Puff)/1.);
        Pulse=EaseNear(Pulse,Working?Fill:0.,Dt);
        const double Comfort=(.24+.76*Clip(Flash))*(Gentle?.72:1.);
        const int Lit=R.Mask();
        for(int I=0;I<3;++I)
        {
            const bool Fixed=(Lit&(1<<I))!=0;
            const bool Focus=Working&&R.Target()==I;
            const bool Next=Working&&R.Goal()==I;
            if(Fixed)Rest[I]+=Dt;
            Work[I]=EaseNear(Work[I],Focus?1.:0.,Dt);
            auto& P=Ink[I];
            P.Lift=Raise(R.Z,Rest[I],Gentle);
            const double Light=Smooth(Rest[I]/(Gentle?.92:.67));
            const double Power=.08+Comfort*((Gilded[I]?1.68:1.24)*Light+
                (Next?.36*Pulse*Damp:0.));
            // Soft floor accents. The team's existing central lamps,
            // pointers and timing indicators stay brighter and unobstructed.
            P.Power=EaseNear(P.Power,Power,Dt);
            const double Beat=(R.Z==0?.09*Pulse:0.)*Clip(Flash);
            const double Fired=Smooth(Rest[I]/.45)*Smooth((1.46-Rest[I])/.93);
            const double Ripple=Gentle?0.:.25*Fired*Clip(Flash);
            P.Floor=.055+Comfort*(.35*Light+Damp*((.27+Beat)*Work[I]+Ripple));
        }
    }

    // One-shot above the newly seated crest, or quiet pre-charge above
    // the future socket. Coherent stream ids prevent directional jitter.
    FDrop Sample(int Z,int I,double Age,bool Gold,bool Echo)const
    {
        const double A=Fraction(I*.754877666+.11),B=Fraction(I*.569840291+.37);
        const double S=I%2?-1.:1.;
        const double U=Clip((Age-.284*A)/(Echo?.88:1.64));
        const double Envelope=Smooth(U/.23)*Smooth((1.-U)/.51);
        const double Gain=Envelope*(Echo?.31:Gold?.65:.48);
        const double T=U*(Echo?.52:1.);
        if(Z==0)
        {
            // Follow the scalloped ribs then disperse at the extremities.
            const double Arc=(A-.5)*2.23+.088*std::sin(6.*U+I);
            const double R=170.+T*(472.+206.*B);
            const double Y=std::sin(Arc),H=std::cos(Arc);
            return {-85.-33.*A,R*Y,212.+R*H,0.,Y,H,
                13.+15.*B,24.+54.*A,Gain,B};
        }
        if(Z==1)
        {
            // A plenum emits five columns, increasing in width as they cool.
            const int V=(I%5)-2;
            const double Lift=T*(517.+228.*A);
            const double Curl=std::sin(U*8.+19.*A);
            const double Breadth=T*T*(112.+B*90.);
            return {-26.-51.*T,74.*V+S*(A*18.+Breadth)+Curl*T*51.,
                476.-std::abs(V)*47.+Lift,-.04,S*.58*T+.2*Curl,1.,
                19.+T*43.,61.+T*109.,Gain*(1.-.26*U),.29+.56*B};
        }
        // Swept, opposing arcs. Each trio follows the same trail.
        const int Strand=I/3;
        const double Arm=Strand%2?-1.:1.;
        const double Angle=Strand*2.39996+Arm*(U*2.31-.072*(I%3));
        const double W=std::sin(Angle),H=std::cos(Angle),R=165.+T*338.;
        const double F=1.-.24*(I%3);
        return {-113.-24.*A,R*W,346.+R*.55*H+T*189.,0.,
            338.*W+Arm*R*H*2.31,189.+185.9*H-Arm*.55*R*W*2.31,
            19.*F,65.*F,Gain*F,.25+.5*B};
    }
};
}
