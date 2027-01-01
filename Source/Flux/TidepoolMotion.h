#pragma once
#include "BreakshoreRules.h"
#include <cmath>

// Poses are local to the inlet. The only clock is accumulated active time.
// Feet and fin roots use the same hinge positions as Art/Tidepool.py.
namespace ChannelLife
{
constexpr int Limbs=4;
constexpr int Faces[3][Limbs]={{718,50,50,104},{1464,144,144,320},{740,296,296,160}};
constexpr int Actors(int Water,bool Sparse){return Sparse?1:Water==1?3:2;}
constexpr double D=57.29577951308232;
constexpr double Fade(double T){
    const double A=T<=0.?0.:T>=1.?1.:T;
    return A*A*(3.-2.*A);
}
struct FJoint
{
    double X=0.,Y=0.,Z=0.,Pitch=0.,Yaw=0.,Roll=0.;
};
struct FPose
{
    FJoint Body;
    FJoint Part[Limbs]{};
    double Scale=1.;
};
constexpr FJoint Hinge(int Water,int Id)
{
    if(!Id)return {};
    if(Id==3)return {Water==1?-14.:Water==2?0.:-9.,0.,0.};
    const double Side=Id==1?-1.:1.;
    return Water==1?FJoint{0.,6.*Side,.4}:Water==2?FJoint{4.,9.*Side,.4}:FJoint{1.,4.*Side,2.2};
}
struct FMotion
{
    double Clock=0.,Startled=-4.,Last=-1.,Shown=0.;
    int Seat=-1;
    bool Disturb(int I){
        if(I<0||Seat!=I||Clock<Startled+2.1)return false;
        Startled=Clock;return true;
    }
    double Alarm()const{
        const double T=Clock-Startled;
        return Fade(T/.31)*Fade((1.96-T)/1.4);
    }
    bool Update(double Time,int Slot,bool LowMotion){
        if(!(Time>=0.&&Time<1.e8&&Time>=Last))return false;
        const double Elapsed=Last<0.?0.:Time-Last;
        if(Slot!=Seat){
            Seat=Slot;Startled=-4.;Shown=0.;Clock=0.;
        }
        Last=Time;
        if(Seat<0)return false;
        Shown=LowMotion?1.:Shown+Elapsed/.42;
        if(!LowMotion)Clock+=Elapsed;
        return true;
    }
    FPose At(int Water,int District,int I,bool LowMotion)const{
        using namespace std;
        FPose P;
        const double U=(District*11+Seat*23)%103*.059;
        const double Side=I==1?-1.:1.;
        const double T=LowMotion?0.:Clock;
        const double Lift=LowMotion?0.:Alarm();
        const double Fall=LowMotion?0.:76.*(1.-Fade(Shown));
        auto& Root=P.Body;
        for(int J=0;J<Limbs;++J)P.Part[J]=Hinge(Water,J);
        auto& L=P.Part[1];auto& R=P.Part[2];auto& Tail=P.Part[3];
        if(Water==1){
            // Split the shoal on a hit, then regroup behind its leader.
            const double Turn=.74*T+U+.61*I;
            const double A=4.7*T+U-I*.58;
            const double Hop=sin(A);
            const double Distance=185.+49.*I+Lift*119.;
            Root={387.*sin(Turn)+I*44.,Distance*cos(Turn)+Side*Lift*71.,
                9.+7.1*Hop+Lift*(29.+8.3*Hop),
                cos(A)*(17.+Lift*14.),atan2(-Distance*sin(Turn),387.*cos(Turn))*D,
                7.*sin(Turn)+6.*cos(A)};
            L.Roll=27.+17.*sin(A*2.3)-Lift*36.;R.Roll=-L.Roll;
            Tail.Yaw=27.*sin(A*2.42)+Lift*7.;
            P.Scale=1.46-.13*I;
        }else if(Water==2){
            // The courier walks sideways. A rustled crab scuttles up the
            // edge without entering the buoy or the marked centerline.
            const double A=.37*T+U+I*2.9;
            const double Advance=462.*sin(A)+Side*124.*Lift;
            const double Stroke=sin(Advance*.125);
            const double Edge=Breakshore::Bank(2,Advance,Seat);
            Root={Advance,Side*(Edge-95.+Lift*88.),10.4+1.6*abs(Stroke),
                -2.26*Stroke,Side*(-90.+11.*sin(A)),3.*Stroke};
            L.Yaw=-10.+13.*Stroke+15.*Lift;R.Yaw=8.+13.*Stroke-15.*Lift;
            L.Pitch=R.Pitch=Lift*23.+5.*cos(T*2.28);
            Tail.Yaw=-8.6*Stroke;
            P.Scale=1.69-.13*I;
        }else{
            // A low, banked turn above the delta. Compress both wings
            // together on a dive so the primaries clear the surface.
            const double A=1.13*T+U+I*3.141592653589793;
            const double Pacing=13.7*T+.45*I+Lift*3.;
            const double Wave=.5+.5*sin(2.*A);
            const double Reach=218.+Lift*65.;
            Root={565.*sin(A),Reach*cos(A),38.+27.*Wave+Lift*39.,
                7.*cos(2.*A)+3.*cos(Pacing),atan2(-Reach*sin(A),565.*cos(A))*D,
                16.*sin(A)};
            L.Roll=15.+(.56+.44*Wave)*42.*sin(Pacing);R.Roll=-L.Roll;
            Tail.Pitch=-9.+9.*sin(Pacing-.61);
            P.Scale=1.12+.067*I;
        }
        Root.Z-=Fall;
        return P;
    }
};
}
