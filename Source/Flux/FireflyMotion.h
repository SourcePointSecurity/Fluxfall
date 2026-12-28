#pragma once
#include <cmath>

// All dimensions in cm. Blender XYZ Euler angles in radians. The renderer
// converts pitch and roll to Unreal's handedness at the very last step.
namespace FireflyMotion
{
constexpr double Circle=6.283185307179586;
struct Point { double X=0,Y=0,Z=0; };
struct Joint
{
    Point At;
    double Rx=0,Ry=0,Rz=0,Scale=1,Light=1;
};
inline Point Socket(const Joint& J,Point Mark)
{
    const double Y=std::cos(J.Rx)*Mark.Y-std::sin(J.Rx)*Mark.Z;
    const double Z=std::sin(J.Rx)*Mark.Y+std::cos(J.Rx)*Mark.Z;
    const double X=std::cos(J.Ry)*Mark.X+std::sin(J.Ry)*Z;
    return {J.At.X+(X*std::cos(J.Rz)-Y*std::sin(J.Rz))*J.Scale,
            J.At.Y+(X*std::sin(J.Rz)+Y*std::cos(J.Rz))*J.Scale,
            J.At.Z+(Z*std::cos(J.Ry)-Mark.X*std::sin(J.Ry))*J.Scale};
}
inline double Unit(double V){return V<=0?0:V>=1?1:V;}
inline double Smooth(double V){V=Unit(V);return V*V*(3-2*V);}
inline double Squared(double V){return V*V;}
inline double Fraction(double V){return V-std::floor(V);}
constexpr int Hull=0,Mask=1,Ears=2,Tail=4,Limbs=7,FoxCount=Limbs+3*4;
constexpr int Crown=0,Cup=1,Clapper=2,Ripple=3,Chimes=4,BellCount=Chimes+6;
constexpr double Upper=22,Lower=24,StrideLength=144;
inline constexpr const char* FoxNames[FoxCount]={
    "hull","mask","earl","earr","brush1","brush2","brush3",
    "forel","forel_shin","forel_paw","forer","forer_shin","forer_paw",
    "hindl","hindl_shin","hindl_paw","hindr","hindr_shin","hindr_paw"
};
inline constexpr const char* BellNames[BellCount]={
    "crown","cup","clapper","ripple","note1","note2","note3","note4","note5","note6"
};

// Two-link sagittal solve. Fore elbows point back, hind knees point forward.
// The toe stays parallel to the ground during stance. The foot travels at
// exactly the ground speed while planted, independent of the frame rate.
inline void Limb(Joint* Leg,Point Root,bool Rear,double Phase,double Run)
{
    constexpr double Stance=.28,Reach=StrideLength*Stance;
    const bool Planted=Phase<Stance;
    const double Swing=Unit((Phase-Stance)/(1-Stance));
    const double Lift=Planted?0:Squared(std::sin(Circle*.5*Swing));
    const double Fore=Planted?.5-Phase/Stance:Smooth(Swing)-.5;
    const double Dx=(Rear?-1:2)+Reach*Fore*Run;
    const double Drop=Root.Z-(5.0+Run*Lift*(Rear?12:10.5));
    const double Length=std::sqrt(Dx*Dx+Drop*Drop);
    const double Base=std::atan2(-Dx,Drop);
    const double Bend=std::acos(Unit((Squared(Length)+Squared(Upper)-Squared(Lower))/(2*Upper*Length)));
    Leg[0]={Root,0,Base+(Rear?-Bend:Bend)};
    const Point Knee=Socket(Leg[0],{0,0,-Upper});
    Leg[1]={Knee,0,std::atan2(Knee.X-Root.X-Dx,Knee.Z-Root.Z+Drop)};
    Leg[2]={Socket(Leg[1],{0,0,-Lower}),0,Run*.30*Lift*(1-2*Swing)};
}
inline void RunFox(Joint (&Parts)[FoxCount],double Stride,double Speed,double Glow,double Seconds,bool Motion)
{
    // Distance drives the gait. No hard step when a diversion extends the idle.
    const double Beat=Fraction(Stride/StrideLength);
    const double P=Beat*Circle, Run=Motion?Smooth(Speed/205.):0;
    const double T=Motion?Seconds:0;
    const double Breath=Motion?(1-Run)*std::sin(T*3.65):0;
    Glow=Unit(Glow);
    const double Bob=-1.8*std::cos(2*P-2.5)*Run+.46*Breath;
    const double Tip=Run*.086*std::sin(P-.18);
    Joint& Body=Parts[Hull];
    Body={{0,0,42+Bob},0,Tip,0,1,.95+.7*Glow};
    Joint& Face=Parts[Mask];
    const double Perk=Motion?Glow:0;
    Face={Socket(Body,{31,0,16}),0,.065*Run-.102*Perk-.023*Breath,
          Motion?.20*(1-Run)*std::sin(T*2.4)*std::cos(T*.82):0,1,1+.52*Glow};
    for(int I=0;I<2;++I)
    {
        const double Side=I?1:-1;
        const double Flick=Motion?Squared(Smooth((std::sin(4*T+I*.58)-.79)/.21)):0;
        Parts[Ears+I]={Socket(Face,{1,Side*6.2,9.6}),-Side*(.19+.26*Flick),
                        Face.Ry-.20*Run-.05*Flick,Face.Rz+Side*.23,1,.95+.69*Glow};
    }
    Point Anchor=Socket(Body,{-26,0,4.5});
    for(int I=0;I<3;++I)
    {
        const double Wave=Motion?(1-Run)*std::sin(T*3.8-I*.74)+Run*.46*std::sin(P-I*.77):0;
        Joint& Brush=Parts[Tail+I];
        Brush={Anchor,0,(-.55+.48*I)*(1-.63*Run)+.14*Wave+.1*Run*std::sin(P-I*.65)+.22*Perk,
               .24*Wave,1,.86+(1.76-.27*I)*Glow};
        Anchor=Socket(Brush,{I?-20.:-17.,0,0});
    }
    for(int I=0;I<4;++I)
    {
        constexpr double Offsets[]={0,.14,.56,.42};
        const bool Rear=I>=2;
        const Point Hip=Socket(Body,{Rear?-18.:19.,(I%2?1:-1)*(Rear?8.0:8.6),0});
        Limb(Parts+Limbs+3*I,Hip,Rear,Fraction(Beat+Offsets[I]),Run);
    }
}
inline Point Pin(int I)
{
    const int Row=I/2;
    return {-2.4+Row*.93,(I%2?1:-1)*(5.82+1.82*Row),5.4-Row*.81};
}
inline double Ring(double Now,double Last)
{
    const double Time=Now-Last;
    return (Time<0||Time>.82)?0:std::exp(-Time*5.4)*std::sin(23.5*Time);
}
inline void StrikeBell(Joint (&Parts)[BellCount],double Phase,bool Open,int Notes,
                       double Seconds,double HitTime,bool Motion)
{
    const double R=Motion?Ring(Seconds,HitTime):0;
    const double Beat=Unit(Phase)*Circle;
    const double Ready=Open?1:0;
    const double Sway=Motion?std::sin(Beat):0;
    const double Rock=.032*Sway+.142*R;
    Parts[Crown]={{0,0,0},0,0,0,1,.8+.33*Ready};
    Parts[Cup]={{0,0,5},Rock,0,.07*Sway,1,.69+.52*Ready+.7*std::abs(R)};
    Parts[Clapper]={Socket(Parts[Cup],{0,0,-3.4}),-Rock*1.83,0,0,1,.80+.44*Ready};
    // A closed halo drops to the rim and opens in diameter during the window.
    Parts[Ripple]={Socket(Parts[Cup],{0,0,-11.12-.49*Ready}),Rock,0,
                  Motion?Seconds*1.35:0,.89+.14*Ready+.07*std::abs(R),.36+1.17*Ready};
    for(int I=0;I<6;++I)
    {
        const double Echo=Motion?Ring(Seconds,HitTime+.024*(I/2)):0;
        const bool Earned=I<Notes;
        const double Sign=I%2?1:-1;
        const double Arc=Rock*(.78-.27*(I/2))+.015*Echo*Sign;
        Parts[Chimes+I]={Pin(I),Arc,.079*Echo+.035*Sway,Sign*Sway*.085,
                         Earned?1.:.86,Earned?1.24+.6*std::abs(Echo):.25+.25*Ready};
    }
}
}
