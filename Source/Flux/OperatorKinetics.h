#pragma once
#include <cmath>
#include <initializer_list>

// Local centimeters, quaternions in (x,y,z,w) order. Blender reads the same
// samples used in the flight deck, full figure, and combat performance.
namespace OperatorKinetics
{
constexpr int First=22,Last=59,Count=Last-First+1,Joints=18;
constexpr bool Founder(int Hero){return Hero>=0&&Hero<12;}
constexpr bool Accept(int Hero){return Founder(Hero)||(Hero>=First&&Hero<=Last);}
constexpr double Rad=.017453292519943295,Turn=360.*Rad;
struct V
{
    double X=0,Y=0,Z=0;
    V operator+(V P)const{return {X+P.X,Y+P.Y,Z+P.Z};}
    V operator-(V P)const{return {X-P.X,Y-P.Y,Z-P.Z};}
    V operator*(double R)const{return {X*R,Y*R,Z*R};}
    V Cross(V P)const{return {Y*P.Z-Z*P.Y,Z*P.X-X*P.Z,X*P.Y-Y*P.X};}
};
struct Q
{
    double X=0,Y=0,Z=0,W=1;
    Q Inv()const{return {-X,-Y,-Z,W};}
    Q operator*(Q B)const
    {
        return {W*B.X+X*B.W+Y*B.Z-Z*B.Y,W*B.Y-X*B.Z+Y*B.W+Z*B.X,
                W*B.Z+X*B.Y-Y*B.X+Z*B.W,W*B.W-X*B.X-Y*B.Y-Z*B.Z};
    }
    V Transform(V P)const
    {
        const V Axis{X,Y,Z};
        const V Twice=Axis.Cross(P)*2.;
        return P+Twice*W+Axis.Cross(Twice);
    }
};
inline Q Euler(double X,double Y,double Z)
{
    X*=Rad*.5;Y*=Rad*.5;Z*=Rad*.5;
    const Q A{std::sin(X),0,0,std::cos(X)},B{0,std::sin(Y),0,std::cos(Y)},C{0,0,std::sin(Z),std::cos(Z)};
    return C*B*A;
}
struct FJoint{int Parent=-1;V At{};Q Rot{};};
struct FShape{double Size;int Gesture,Helmet,Arms;};
inline constexpr FShape Profiles[]={
#include "OperatorRig.inl"
};
static_assert(sizeof(Profiles)/sizeof(Profiles[0])==Count);
inline constexpr FShape KeelProfiles[]={
#include "KeelMotion.inl"
};
static_assert(sizeof(KeelProfiles)/sizeof(KeelProfiles[0])==12);
struct FFrame
{
    FJoint Local[Joints]{};
    V Point(int J,V P={})const
    {
        for(;J>=0;J=Local[J].Parent)P=Local[J].At+Local[J].Rot.Transform(P);
        return P;
    }
    Q Rotation(int J)const
    {
        Q Spin{};
        for(;J>=0;J=Local[J].Parent)Spin=Local[J].Rot*Spin;
        return Spin;
    }
};
inline const FShape& Body(int Hero){return Founder(Hero)?KeelProfiles[Hero]:Profiles[Accept(Hero)?Hero-First:0];}
inline double Duration(int Hero,int Motion)
{
    const auto& P=Body(Hero);
    const double Variation=.013*(P.Arms-3)+.026*(P.Helmet-4);
    if(Motion==1)return .704+.44*(P.Size-1.)+.21*Variation;
    if(Motion==2)return 1.27+.39*(P.Size-1.)+.84*Variation;
    return 3.1+1.06*(P.Size-1.)+1.25*Variation;
}
inline double Clamp(double A,double B,double X){return X<A?A:X>B?B:X;}
inline double Ease(double X){X=Clamp(0,1,X);return X*X*(3.-2.*X);}
inline double Rise(double A,double B,double C,double T){return Ease((T-A)/(B-A))*Ease((C-T)/(C-B));}

// Exact two-link support. The inside of the knee stays behind its pad and
// the planted boot remains flat as the chest leans across the hip sockets.
inline void Support(FFrame& F,int Side,double Size,double X,double Hip,double Lift,double Toe,double Spread)
{
    const int J=Side<0?12:15;
    constexpr double Upper=39.,Lower=35.;
    const double Z=Hip-10.5-Lift;
    const double R=Clamp(4.001,Upper+Lower-.001,std::hypot(Z,X));
    const double Knee=std::acos(Clamp(-1,1,(R*R-Upper*Upper-Lower*Lower)/(2.*Upper*Lower)));
    const double Thigh=std::atan2(-X,Z)-std::atan2(Lower*std::sin(Knee),Upper+Lower*std::cos(Knee));
    const Q AtHip=Euler(0,Thigh/Rad,0);
    const Q AtKnee=Euler(0,Knee/Rad,0);
    const Q Boot=Euler(0,Toe,Spread*Side);
    F.Local[J]={11,{0,Side*12.4*Size,-9},AtHip};
    F.Local[J+1]={J,{0,0,-Upper},AtKnee};
    F.Local[J+2]={J+1,{0,0,-Lower},(AtHip*AtKnee).Inv()*Boot};
}

inline FFrame Sample(int Hero,int Motion,double Seconds)
{
    FFrame F;
    if(!Accept(Hero)||Motion<0||Motion>2||!std::isfinite(Seconds))return F;
    const auto& P=Body(Hero);
    const bool Deck=Motion==0,Run=Motion==1;
    const int Style=P.Gesture;
    const double Size=P.Size,Time=Seconds/Duration(Hero,Motion);
    const double T=Time-std::floor(Time),A=T*Turn;
    const double Wave=std::sin(A),Drift=std::cos(A);
    const double Breath=Deck?Wave:Run?std::cos(A*2):0.;
    const double Cast=Motion==2?1.:0.;
    const double Brace=Cast*Rise(.025,.22,.41,T);
    const double Launch=Cast*Rise(.22,.39,.72,T);
    const double Echo=Cast*Rise(.47,.69,.93,T);
    const double Kick=(Launch-.43*Brace-.28*Echo);
    const double Tilt=(Style==1?22:Style==5?-19:Style==8?-8:11)*Kick;
    const double TurnBody=(Style==0?39:Style==6?-42:Style==4?29:Style==7?21:14)*Kick;
    const double Hip=(Run?69.5+2.65*std::cos(A*2.):77.+.68*Breath-8*Brace-
         ((Style==1||Style==9)?10:1.5)*Launch);
    const double HipAir=Style==5?28*Launch:Style==2||Style==8?14*Launch:0.;
    const Q Root=Deck?Q{}:Euler((Run?3.7*Drift:2.9*Kick),(Run?13.+1.7*Breath:4.+Tilt),(Run?-9.1*Wave:TurnBody));
    const V Pelvis{0,0,Hip+9.+HipAir};
    F.Local[0]={-1,Deck?V{}:Pelvis-Root.Transform({0,0,-52}),Root};
    F.Local[11]={0,{0,0,-52},Root.Inv()};
    for(int Side:{-1,1})
    {
        const double U=Side<0?T:T<.5?T+.5:T-.5;
        // Constant ground speed through stance. Recover with a folded knee.
        const double Cycle=2.*U-1.;
        const double Advance=Cycle<0?-1.-2.*Cycle:-std::cos((.5*Turn)*Cycle);
        const double Swing=Cycle<0?0.:std::sin((.5*Turn)*Cycle);
        const double Lift=Run?Swing*Swing*25.:0.;
        const double Step=Run?Advance*27.5:Side*(8.3+P.Arms*.71);
        Support(F,Side,Size,Step,Hip,Lift,Run?Swing*13.:0.,Run?3.:8.3);
    }
    const double Look=(P.Helmet-4.5)*1.06;
    const double Glance=Deck?std::sin(A+Look)*4.3+std::sin(2.*A)*1.7+Look:
        Run?6.1*Wave:-TurnBody*.61;
    F.Local[1]={0,{.37,0,-.59+.52*Breath},Euler(Deck?Drift*2.5:Kick*4.,
        Deck?.93+2.12*Breath:Run?-8.+1.8*Breath:-Tilt*.48+Brace*11.,Glance)};
    for(int Side:{-1,1})
    {
        const int J=Side<0?2:5;
        const bool Left=Side<0;
        const double Stride=Run?Wave*Side:0.;
        double Shoulder=Run?-4.+Stride*43.:Left?3.-P.Arms*1.3:7.+P.Helmet*.52;
        double Out=Run?9.:Left?13.+1.05*P.Arms:10.+P.Helmet;
        double Bend=Run?-73.+Stride*16.:Left?-91.-P.Helmet*1.35:-54.-P.Arms*3.8;
        double Sweep=Run?3.:Left?-9.+P.Helmet:5.+P.Arms;
        double Twist=Left?-26.+P.Arms*4.4:9.;
        const double Lead=Left?1.:.44;
        switch(Style)
        {
          case 0: Shoulder-=44.*Kick;Bend+=34.*Launch;Out+=22.*Brace;Sweep+=46.*Kick;break;
          case 1: Shoulder+=33.*Kick-85.*Brace;Bend+=56.*Launch;Out+=13.*Launch;break;
          case 2: Shoulder-=28.*Kick;Out+=41.*Launch;Bend-=24.*Kick;Twist-=58.*Kick;break;
          case 3: Shoulder-=Lead*59.*Kick;Bend+=51.*Lead*Launch;Sweep+=22.*Echo;break;
          case 4: Shoulder-=68.*Lead*(Launch-Echo*.51);Bend+=49.*Lead*Launch;Out+=20.*Echo;break;
          case 5: Shoulder-=85.*Lead*Launch;Bend+=34.*Launch;Out+=39.*Echo;break;
          case 6: Shoulder-=51.*Kick;Bend+=29.*Launch;Out+=43.*Launch;Sweep-=52.*Kick;break;
          case 7: Shoulder-=69.*Lead*Kick;Bend+=57.*Lead*Launch;Sweep+=13.*(Left?Launch:Echo);break;
          case 8: Shoulder-=14.*Brace;Out+=44.*Kick;Bend-=31.*Kick;Sweep+=33.*Kick;break;
          default: Shoulder+=22.*Launch-17.*Brace;Bend+=48.*Launch;Twist+=79.*Kick;break;
        }
        if(Deck)
        {
            // Each class of instrument gets its own inspection gesture.
            constexpr double Lift[]={-13.,4.,-9.,9.,16.,-4.,18.,8.,-16.,20.};
            constexpr double Relax[]={-27.,22.,-33.,-3.,-19.,-11.,-13.,22.,-42.,6.};
            const double Reach=Rise(.2,.55,.93,T);
            Shoulder+=(Left?-8.:4.)*Reach;
            Out+=Left?3.+P.Arms*.47:Style==2||Style==8?15.:1.1;
            Bend+=Left?Lift[Style]-6.*Reach:Relax[Style]+8.*Reach;
            Sweep+=Left?Style==2?-4.:5.:Style==7?9.:P.Arms*.91;
        }
        const double Idle=Deck?std::sin(A+Side*.57):0.;
        F.Local[J]={0,{0,Side*28.45*Size,-13+.72*Breath},
            Euler(Side*(Out+2.1*Idle),Shoulder+2.6*Idle,Side*3.)};
        F.Local[J+1]={J,{0,0,-24},Euler(-Side*4.,Bend-3.2*Idle,-Side*Sweep)};
        F.Local[J+2]={J+1,{0,0,-23},Euler(Twist+Idle*7.,9.-Kick*6.,-Side*(5.+Idle*4.))};
        const double Hover=std::sin(A+Side*1.2);
        const double Flare=(Style==5?40:Style==2?31:Style==6?36:18)*Launch;
        F.Local[Side<0?8:9]={0,{-23.6*Size,Side*14.6*Size,-13.+1.31*Hover},
            Euler(-Side*(3.+Hover*3.+Flare),-4.+Hover*4.-Brace*12.,Side*(2.+2.*Breath+Flare*.36))};
    }
    // The instrument floats a palm above the left hand, in world attitude.
    // Axis-only rotation lets the authored face remain readable at rest.
    const int Hand=4;
    const Q Wrist=F.Rotation(Hand);
    const V Palm=F.Point(Hand,{.1,0,-9.});
    const V Orbit{3.5+2.2*Drift,-2.3+2.1*Wave,16.7+1.2*Drift+4.*Launch};
    const Q Spin=Euler((Style==2||Style==8||Style==0?1.:-1.)*(A/Rad),-5.+9.*Drift,-8.+7.*Wave);
    F.Local[10]={Hand,Wrist.Inv().Transform(Palm+Orbit-F.Point(Hand)),Wrist.Inv()*Spin};
    return F;
}

struct FPreview
{
    FFrame Rig{};
    double Act=0.;
    double Floor=-138.;
    int Motion=0;
};
inline Q Mix(Q A,Q B,double T)
{
    const double Sign=(A.X*B.X+A.Y*B.Y+A.Z*B.Z+A.W*B.W)<0.?-1.:1.;
    Q R{A.X*(1.-T)+B.X*Sign*T,A.Y*(1.-T)+B.Y*Sign*T,
        A.Z*(1.-T)+B.Z*Sign*T,A.W*(1.-T)+B.W*Sign*T};
    const double Norm=std::sqrt(R.X*R.X+R.Y*R.Y+R.Z*R.Z+R.W*R.W);
    return {R.X/Norm,R.Y/Norm,R.Z/Norm,R.W/Norm};
}
// A held inspection periodically shows the cast and stride. Blend the local
// bones before forward kinematics. Keep the base level and the insignia fixed
// during knee bends, running and the three airborne gestures.
inline FPreview Preview(int Hero,double Clock,double Inspect,double Zoom)
{
    FPreview V;
    auto& Rig=V.Rig;
    Rig=Sample(Hero,0,Clock);
    V.Floor=Rig.Point(14).Z-10.5;
    if(!Accept(Hero)||!(Inspect>2.7)||Zoom>=.72||!std::isfinite(Inspect))return V;
    const double T=std::fmod(Inspect,13.);
    const bool Sprint=T>=7.8;
    const int Motion=Sprint?1:2;
    const double Period=Duration(Hero,Motion);
    const double Local=T-(Sprint?7.8:2.7);
    const double End=Period*(Sprint?3.:1.);
    constexpr double Fade=.39;
    if(Local<=0||Local>=End+2.*Fade)return V;
    const double Alpha=Ease(Local/Fade)*Ease((End+2.*Fade-Local)/Fade)*(1.-Ease(Zoom/.72));
    V.Motion=Motion;
    V.Act=Alpha;
    V.Floor+=( -138.-V.Floor)*Alpha;
    FFrame Active=Sample(Hero,Motion,Clamp(0.,End,Local-Fade));
    Active.Local[0].At.Z-=138.;
    // Drive roll continuously while the torso changes clips.
    const Q Instrument=Rig.Rotation(10);
    for(int J=0;J<Joints;++J)
    {
        auto& A=Rig.Local[J];
        const auto& B=Active.Local[J];
        A.At=A.At+(B.At-A.At)*Alpha;
        if(J!=10)A.Rot=Mix(A.Rot,B.Rot,Alpha);
    }
    Rig.Local[10].Rot=Rig.Rotation(4).Inv()*Instrument;
    return V;
}
}
