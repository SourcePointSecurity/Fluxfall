#pragma once
#include <cmath>

// Pressureworks machines are destructibles, never an inventory record or
// objective. Distances use centimetres and times use seconds.
namespace Pressureworks
{
enum class EKind:int {Jack,Bell,Reel};
constexpr int Types=3,Cap=6,Pieces=4,MaxPush=12,MaxBounces=3,MaxHits=16;

// A two-second hand-wound cycle. Pose is read from elapsed time so changing
// frame rate or returning from a cull cannot accumulate spring travel.
struct FRunningGear
{
    double Piston=0,Lock=0,Skirt=0,Clapper=0,Counter=0,Wheel=0,Hood=0,Rock=0;
    float Lamp=.53f;
};
inline FRunningGear Gear(EKind K,double Seconds,bool Still)
{
    FRunningGear J;
    if(Still)return J;
    const double Phase=std::fmod(Seconds,2.)*3.14159265358979323846;
    const double S=std::sin(Phase);
    J.Lamp+=.08f*float(S);
    switch(K)
    {
        case EKind::Jack:
            J.Piston=2.4*std::sin(Phase+.69*S);
            J.Lock=4.3*std::sin(Phase-.4+.55*S);
            break;
        case EKind::Bell:
            J.Skirt=5.2*std::sin(Phase-.17*S);
            J.Clapper=-6.64*std::sin(Phase-.51);
            J.Counter=-11.3*std::sin(Phase-.37);
            break;
        case EKind::Reel:
            J.Wheel=-Phase*57.29577951308232-9.5*S;
            J.Hood=1.82*std::sin(2*Phase+.3);
            J.Rock=1.38*std::cos(2*Phase);
            break;
    }
    return J;
}
constexpr double BellRadius=655.,SafeBubble=113.,BodyRadius=36.;
constexpr float RestLife=1.82f;
constexpr float ReelLife=1.47f;
constexpr float JackLife=.55f;
constexpr float Pace(EKind K){return K==EKind::Reel?1580.f:K==EKind::Jack?2410.f:0.f;}
constexpr float Reach(EKind K){return K==EKind::Reel?39.f:K==EKind::Jack?29.f:0.f;}
constexpr float Duration(EKind K){return K==EKind::Reel?ReelLife:K==EKind::Jack?JackLife:.22f;}
constexpr float ThrowTime(EKind K){return K==EKind::Jack?.42f:K==EKind::Bell?.39f:.33f;}
constexpr float ThrowDistance(EKind K,float Gap)
{
    if(K==EKind::Jack)return 313.f;
    if(K==EKind::Reel)return 158.f;
    // Keep a ring open around the bell to avoid piling everyone on a point.
    return Gap>369.f?268.f:Gap>101.f?Gap-101.f:0.f;
}
// A deliberate close-range swing can hit a machine only when there was
// no eligible enemy in the blade's cone. Limit the machine cone to 27 deg
// around the reticle, even on the broadest cleave.
constexpr bool InStroke(double Distance,double Dot,double ReachCM,double SwingCos)
{
    return Distance>1.&&Distance<=ReachCM+28.&&Dot>=.89100652418&&Dot>=SwingCos;
}
constexpr float LaunchSpeed(EKind K,bool Heavy)
{
    return Pace(K)*(Heavy?1.22f:1.f);
}
constexpr double TollRadius(bool Heavy){return BellRadius+(Heavy?80.:0.);}
constexpr float Toss(EKind K,float Gap,bool Heavy)
{
    if(!Heavy)return ThrowDistance(K,Gap);
    if(K==EKind::Bell)return Gap>=447.f?346.f:Gap>101.f?Gap-101.f:0.f;
    return 1.16f*ThrowDistance(K,Gap);
}
constexpr float Loss(int Wave)
{
    return 1.f+.05f*float(Wave<=1?1:Wave>10000?10000:Wave);
}
constexpr float Contact(EKind K,int Bounces)
{
    const int Banks=Bounces<=0?0:Bounces>MaxBounces?MaxBounces:Bounces;
    return K==EKind::Jack?65.f:K==EKind::Bell?39.f:62.f+Banks*14.f;
}
constexpr float WallPower(float NormalSpeed)
{
    if(!(NormalSpeed>240.f))return 0.f;
    return NormalSpeed>1410.f?142.f:25.f+.1f*(NormalSpeed-240.f);
}
constexpr bool Enabled(int Mode,int Sector,bool Siege,bool Real,bool Arena,bool Trial)
{
    return Mode>=0&&Mode<=2&&Sector>0&&Siege&&Arena&&(Real||Trial);
}
constexpr EKind Choice(unsigned Seed,int Group)
{
    // Each set of three contains one of each machine. A second set uses
    // another cyclic permutation. No profile or encounter draws.
    const unsigned Mix=Seed^(Seed>>13)^(Seed>>21);
    const unsigned Offset=Group>=Types?(Mix%3+1u+((Mix>>7)&1u))%3:Mix%3;
    return EKind((Offset+unsigned(Group%Types)*((Mix&8u)?1:2))%Types);
}
constexpr bool Site(double X,double Y)
{
    const double Dist=X*X+Y*Y;
    return Dist>=1040.*1040.&&Dist<=7350.*7350.&&!(X>-2750.&&X<2750.&&Y>-266.&&Y<266.);
}
constexpr bool CanMove(int Role,bool Boss,bool Flying,bool Named,bool Protected)
{
    return !Boss&&!Flying&&!Named&&!Protected&&
       (Role==0||Role==1||Role==2||Role==4||Role==7||Role==9||Role==10||
        Role==15||Role==16||Role==18||Role==19);
}
struct FImpulse
{
    float Span=0,Seconds=0,Time=0;
    constexpr float Covered(float T)const
    {
        if(!(T>0.f)||!(Seconds>0.f))return 0.f;
        if(T>=Seconds)return Span;
        const float X=T/Seconds;
        return Span*X*(2.f-X);
    }
    constexpr float Speed()const
    {
        if(!(Seconds>0.f)||!(Time<Seconds))return 0.f;
        return 2.f*Span*(1.f-Time/Seconds)/Seconds;
    }
    constexpr float Travel(float Dt)
    {
        if(!(Dt>0.f)||!(Time<Seconds))return 0.f;
        const float Before=Covered(Time);
        Time=Time+Dt>Seconds?Seconds:Time+Dt;
        return Covered(Time)-Before;
    }
};
constexpr bool Reflect(double Dot,int Banks)
{
    return Dot<-.045&&Banks>=0&&Banks<MaxBounces;
}
constexpr float Attenuate(float Speed){return Speed*.83f;}
static_assert(Site(1180,310)&&!Site(0,0)&&!Site(2250,0));
static_assert(ThrowDistance(EKind::Bell,68)==0&&ThrowDistance(EKind::Bell,1000)<BellRadius);
static_assert(WallPower(230)==0&&WallPower(1620)==142);
}

