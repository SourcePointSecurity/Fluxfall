#pragma once
#include "SummitDuel.h"

// One spatial definition drives the combat query and the warning strips.
// Coordinates are centimetres in the locked heading frame. X runs from the
// machine to the marked floor point. Positive Y is starboard.
namespace TideGarden
{
using SummitDuel::FClock;
using SummitDuel::EPlay;
constexpr float ToRadians=.0174532925199433f;
constexpr float Range=6500.f;
struct FPlace
{
    float X=0,Y=0;
    FPlace operator+(FPlace P)const{return {X+P.X,Y+P.Y};}
    FPlace operator-(FPlace P)const{return {X-P.X,Y-P.Y};}
    FPlace operator*(float S)const{return {X*S,Y*S};}
    float Dot(FPlace P)const{return X*P.X+Y*P.Y;}
    FPlace Side()const{return {-Y,X};}
};
enum class EShape : unsigned char {Wake,Pool,HalfBloom,Line};
struct FArea
{
    EShape Shape=EShape::Wake;
    int Socket=0;
    FPlace P{},Axis{1,0};
    float Along=0,Width=0,Floor=0,Height=0;
    float Travel=0;
    bool Active=false;
    bool Covers(FPlace Target,float FootZ)const
    {
        if(FootZ<Floor-78||FootZ>Floor+Height)return false;
        const auto Rel=Target-P;
        switch(Shape)
        {
        case EShape::Pool:return Rel.Dot(Rel)<=Width*Width;
        case EShape::HalfBloom:
            return (Socket==1?Rel.Y<=0:Rel.Y>=0)&&Rel.Dot(Rel)>=Along*Along&&Rel.Dot(Rel)<=Width*Width;
        default:return std::abs(Rel.Dot(Axis))<=Along&&std::abs(Rel.Dot(Axis.Side()))<=Width;
        }
    }
};
struct FTrace
{
    FArea Cells[4];
    int Num=0;
    const FArea* Contact(FPlace Q,float Z)const
    {
        for(int I=0;I<Num;++I)if(Cells[I].Active&&Cells[I].Covers(Q,Z))return &Cells[I];
        return nullptr;
    }
};
inline float WakeLength(float Distance)
{
    return SummitDuel::Limit(Distance+810.f,1440.f,Range+440.f);
}
inline float TideSpeed(const FClock& S,float Distance)
{
    return std::fmax(1630.f+86.f*S.Stage+62.f*S.Level,WakeLength(Distance)/3.4f);
}
inline float Duration(const FClock& S,float Distance)
{
    if(S.Zone==0)return WakeLength(Distance)/TideSpeed(S,Distance)+(S.Move==4?.68f:0.f)+.07f;
    if(S.Zone==1)return S.Move==4?1.62f:S.Move==3?1.45f:1.13f;
    return S.Move>=3?1.12f:.76f;
}
// Never narrow the controller window below 1.35s solo, 1.91s paired.
// A successful cut retains the existing FClock exposure duration.
inline float ChargeTime(const FClock& S)
{
    const float Base=S.Move==4?2.54f:S.Move==3?2.22f:1.68f;
    return Base-.084f*S.Stage-.067f*S.Level;
}
inline float Power(const FClock& S)
{
    return (S.Move==4?20.f:S.Move==3?16.f:13.f)+1.35f*S.Stage;
}
inline FTrace Shapes(const FClock& S,float Distance,float Level,float Before,float After)
{
    FTrace Out;
    const bool Cast=S.Play==EPlay::Cast;
    const int Live=Cast?S.Live():S.Lit();
    if(!Live||Distance<0||Distance>Range||!std::isfinite(Distance)||!std::isfinite(Level))return Out;
    const bool Twin=S.Move>=3,Major=S.Move==4;
    const float Length=Duration(S,Distance);
    const float Prev=Length*SummitDuel::Limit(Before,0,1);
    const float Time=Length*SummitDuel::Limit(After,0,1);
    for(int K=1;K<=2;++K)
    {
        if(!(Live&K))continue;
        const float SideSign=K==1?-1.f:1.f;
        if(S.Zone==0)
        {
            // Each pressure drum owns one lane. Show the entire runway
            // before launch, then sweep the moving front over this timestep.
            const float W=Major?197.f:Twin?149.f:160.f;
            const float Y=Twin?SideSign*(W-3):0;
            const float Last=WakeLength(Distance),Speed=TideSpeed(S,Distance);
            for(int Echo=0;Echo<(Cast&&Major?2:1);++Echo)
            {
                const float Start=.68f*Echo;
                if(Cast&&(Time<Start||(Prev-Start)*Speed>Last))continue;
                const float A=Cast?SummitDuel::Limit((Prev-Start)*Speed,0,Last):0;
                const float B=Cast?SummitDuel::Limit((Time-Start)*Speed,0,Last):Last;
                Out.Cells[Out.Num++]={EShape::Wake,K,{(A+B)*.5f,Y},{1,0},(B-A)*.5f+49,W,0,66,
                                      B/Last,Cast};
            }
        }
        else if(S.Zone==1)
        {
            // A hollow flower has a safe centre. The two semi-annuli
            // disappear independently. Ordinary seeds leave filled pools.
            const float Drop=Major?.80f:Twin&&K==2?.87f:.57f;
            if(Cast&&Prev>Drop+(Major?.69f:.48f))continue;
            const float Travel=SummitDuel::Limit(Time/Drop,0,1);
            const FPlace Seed={Distance,Major?(S.Turn==4?216.f:-216.f):Twin?SideSign*132.f:0.f};
            Out.Cells[Out.Num++]={Major?EShape::HalfBloom:EShape::Pool,K,Seed,{1,0},Major?146.f:0.f,
                                  Major?440.f:Twin?185.f:192.f,Level,146,Travel,Cast&&Time>=Drop};
        }
        else
        {
            // Two oblique bolts demand diagonal movement. In the rake,
            // both channels run parallel and leave a 202 cm central path.
            const float Angle=Major?0.f:(Twin?45.f:35.f)*SideSign*ToRadians;
            const FPlace D={std::cos(Angle),std::sin(Angle)};
            const float Reach=Major?1150.f:865.f;
            const float Strike=Twin&&K==2?.59f:.24f;
            if(Cast&&Prev>Strike+.31f)continue;
            const float Bias=Major?(S.Turn==4?199.f:-199.f)+SideSign*199.f:0.f;
            Out.Cells[Out.Num++]={EShape::Line,K,{Distance,Bias},D,Reach,Major?98.f:114.f,
                                  Level,298,SummitDuel::Limit(Time/Strike,0,1),Cast&&Time>=Strike};
        }
    }
    return Out;
}
}

namespace TideGarden
{
inline int Tick(FClock& S,float Seconds,bool CanBegin,float Distance)
{
    const int Event=S.Step(Seconds,CanBegin);
    const float Carry=S.Length-S.Left;
    if(Event==SummitDuel::Raise)S.Set(EPlay::Tell,ChargeTime(S),Carry);
    if(Event==SummitDuel::Release)S.Set(EPlay::Cast,Duration(S,Distance),Carry);
    return Event;
}
}
