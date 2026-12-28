#pragma once
#include <cmath>

// Pure, frame-independent policies. Timing in seconds, world distances in cm.
namespace Rootwake
{
constexpr int Type=32,Petals=6,PodFirst=4,WhipFirst=10,Samples=18;
constexpr float Intro=1.42f,Collapse=2.12f,Open=2.84f,Lock=.69f,Reveal=.215f;
constexpr int Stage(float Ratio){return Ratio<=.31f?2:Ratio<=.63f?1:0;}
constexpr float Ease(float A){return A<=0?0:A>=1?1:A*A*(3-2*A);}
enum class EMove {Seeds,Roots,Shears,Quake};
struct FPattern
{
    EMove Move=EMove::Seeds;
    int Phase=0,Hand=1;
    static FPattern Pick(int Step,int Phase)
    {
        // The opening teaches strafing and retreat before the rarer jump
        // and hold pitches. Reverse the gesture every other circuit.
        static constexpr EMove Cycle[]={EMove::Seeds,EMove::Roots,EMove::Shears,EMove::Quake,
                                        EMove::Roots,EMove::Seeds,EMove::Quake,EMove::Shears};
        return {Cycle[Step%8],Phase,(Step/2)%2?-1:1};
    }
    constexpr float Tell()const{return 2.24f-.16f*Phase+(Move==EMove::Quake?.16f:0.f);}
    constexpr float Recover()const{return Move==EMove::Quake?2.92f-.10f*Phase:1.72f-.19f*Phase;}
    constexpr int Count()const
    {
        return Move==EMove::Quake?1:Move==EMove::Seeds?3:Move==EMove::Roots?3+Phase:4+Phase;
    }
    constexpr int Side(int I)const{return (I%2?-1:1)*Hand;}
    constexpr double Lateral(int I)const
    {
        if(Move==EMove::Seeds)return I?Side(I)*(69.+Phase*12.):0.;
        if(Move==EMove::Roots)return I?Side(I)*((I+1)/2)*292.:0.;
        return Side(I)*(288.+(I/2)*147.);
    }
    constexpr float Speed(int I)const{return 1120.f+Phase*135.f-I*29.f;}
    constexpr float Delay(int I)const{return 1.08f+I*.106f;}
    constexpr float Radius(int I)const{return I?149.f:172.f;}
    constexpr float Power()const{return Move==EMove::Quake?21.f:Move==EMove::Roots?15.f:Move==EMove::Seeds?11.f:12.f;}
    constexpr float Impact(bool Severed)const{return Power()*(Severed?.7f:1.f);}
    constexpr bool Pruned(int I,bool Severed)const
    {
        // Even an incomplete break removes one outer lane, so a slower
        // weapon still has a meaningful single-shot response.
        return Severed&&Move!=EMove::Quake&&I==Count()-1;
    }
};
// Distinct adjacent seeds, or wide flanking marks. Prefer upper rows in
// street fights, and fall back to any pair with good lines from the pawn.
constexpr int Pair(int Key,int N)
{
    constexpr int Left[]={0,5,1,5,4,0,1,4},Right[]={1,0,4,4,5,5,2,3};
    return N?Right[Key%8]:Left[Key%8];
}
struct FBuds
{
    unsigned Marks=0,Spent=0;
    static constexpr unsigned Bit(int I){return I>=0&&I<Petals?1u<<I:0u;}
    bool Begin(int A,int B)
    {
        Spent=Marks=0;
        if(A==B||!Bit(A)||!Bit(B))return false;
        Marks=Bit(A)|Bit(B);
        return true;
    }
    bool Target(int I)const{return ((Marks&~Spent)&Bit(I))!=0;}
    bool Break(int I,bool Window)
    {
        if(!Window||!Target(I))return false;
        Spent|=Bit(I);
        return true;
    }
    bool Complete()const{return Marks&&Spent==Marks;}
    int Remaining()const{return !Marks||Complete()?0:Spent?1:2;}
};
constexpr bool Window(float Time,float Duration){return Time>0&&Duration-Time>=Reveal;}
constexpr bool GuideRange(double Squared){return Squared>=96.*96.&&Squared<=3600.*3600.;}
constexpr float Extend(float Time){return Time>0&&Time<.98f?.98f-Time:0.f;}
inline double Pitch(double Lift,double Heave)
{
    return (std::atan2(35.,84.)-std::asin((35.+Heave-Lift)/91.))*57.29577951308232;
}
// Distance from aimed centre to a forward ray. Cancel marginal shears if
// the player has stepped underneath the arms rather than lying about a gap.
inline bool Gap(double X,double Y,double DX,double DY)
{
    const double Sq=DX*DX+DY*DY;
    if(Sq<1)return false;
    const double P=(X*DX+Y*DY)/Sq;
    if(P>0.){X-=P*DX;Y-=P*DY;}
    return X*X+Y*Y>155.*155.;
}
}
