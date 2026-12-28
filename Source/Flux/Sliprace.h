#pragma once
#include "TitheRules.h"

namespace Sliprace
{
// A chapter's free public-event seat. Older saves and paid retries cannot
// cause either of the existing assignments to move.
constexpr bool Offered(int Seed,int Wave)
{
    return Wave>=5&&Wave%4&&DeadLetter::Post(Seed,Wave)!=Wave&&SkyTithe::Visit(Seed,Wave)!=Wave;
}
constexpr double Half=268.,Hole=148.,Window=103.,Lip=42.,Head=124.;
constexpr double Arm=.46,Retry=2.6,Lead=1.02,Rear=-255.,Pad=145.;
constexpr double Pace(int Beat){return Beat==0?1.62:Beat==1?1.83:1.26;}
constexpr double Unit(double X){return X<=0.?0.:X>=1.?1.:X;}
constexpr bool Side(int Seed,int Wave){return (unsigned(Seed)*0x16385361u+unsigned(Wave)*0x89abc9a5u)&0x40u;}
inline bool InGap(double Y,bool Right){return std::abs(Y-(Right?Hole:-Hole))<=Window;}
inline bool Clean(int Beat,bool Right,double Y,double Z,bool Evading)
{
    if(std::abs(Y)>Half||Z< -18.||Z>430.)return false;
    return Beat==1?InGap(Y,Right):Z>=Lip-3.||(Beat==2&&Evading);
}
enum class EStage : unsigned char {Absent, Rest, Run, Cool, Done};
enum class EEvent : unsigned char {None, Engage, Release, Clear, Crack, Abort, Bank, Fail};
struct FSiteSample
{
    double X=0,Y=0,Z=0;
    bool Focus=false,Surface=true;
};
struct FRun
{
    EStage Stage=EStage::Absent;
    FSiteSample Last;
    int Beat=0,Bits=0;
    bool Right=false,Released=false,Judged=false;
    double Length=0,Time=0,Outside=0,SinceDash=2,Response=0;

    int Count()const{return (Bits&1)+((Bits>>1)&1)+((Bits>>2)&1);}
    double Charge()const{return Unit(Time/Arm);}
    bool Running()const{return Stage==EStage::Run;}
    double Front()const{return (Length-103.)*(1.-(Time-Lead)/Pace(Beat));}
    double Ready()const{return Unit(Time/Lead);}
    void Place(double Distance,bool GapRight)
    {
        *this=FRun{};
        Stage=EStage::Rest;
        Length=Distance;Right=GapRight;
    }
    void Suspend()
    {
        if(Stage!=EStage::Run&&Stage!=EStage::Rest)return;
        Time=Outside=Response=0;SinceDash=2;
        if(Judged&&Beat<2)++Beat;
        Released=Judged=false;Stage=EStage::Rest;
    }
    void Dash(){if(Running()&&Beat==2)SinceDash=0;}
    void Stop(bool Banked=false)
    {
        Stage=Banked?EStage::Done:EStage::Cool;Time=0;
        Released=false;Response=0;
    }
    EEvent Advance(double Dt,const FSiteSample& P)
    {
        if(!(Dt>0.)||Stage==EStage::Absent||Stage==EStage::Done)return EEvent::None;
        if(Stage==EStage::Cool)
        {
            Time+=Dt;
            if(Time>=Retry)Place(Length,Right);
            return EEvent::None;
        }
        if(Stage==EStage::Rest)
        {
            Time=P.Focus&&P.Surface&&P.X*P.X+P.Y*P.Y<=Pad*Pad&&std::abs(P.Z)<26.?Time+Dt:0.;
            if(Time<Arm)return EEvent::None;
            Time=0;Stage=EStage::Run;Last=P;
            return EEvent::Engage;
        }
        // Only actual dash starts arm the last beat. Shield, invulnerability
        // and automatic resurrection do not substitute for a crossing.
        if(Dt>.2||std::abs(P.X-Last.X)>140.+Dt*2700.||std::abs(P.Y-Last.Y)>140.+Dt*2700.)
        {Stop();return EEvent::Abort;}
        const bool Inside=P.Surface&&P.X>=Rear&&P.X<=Length-115.&&std::abs(P.Y)<=Half+57.;
        Outside=Inside?0.:Outside+Dt;
        if(Outside>.48){Stop();return EEvent::Abort;}

        const double Was=Front()-Last.X;
        Time+=Dt;
        Response=Response>Dt?Response-Dt:0.;
        EEvent Cue=EEvent::None;
        if(!Released&&Time>=Lead){Released=true;Cue=EEvent::Release;}
        if(Released&&!Judged&&(Front()<=P.X||Front()<=Rear))
        {
            const double Way=Was-Front()+P.X;
            const double F=Way>0?Unit(Was/Way):0.;
            const double X=Last.X+(P.X-Last.X)*F;
            const double Y=Last.Y+(P.Y-Last.Y)*F;
            const double Z=Last.Z+(P.Z-Last.Z)*F;
            Judged=true;Response=.36;
            bool Pass=Last.Surface&&P.Surface&&X>=Rear&&X<=Length-115.&&
                Clean(Beat,Right,Y,Z,SinceDash+Dt*F<=.28);
            if(Pass)Bits|=1<<Beat;
            Cue=Pass?EEvent::Clear:EEvent::Crack;
        }
        Last=P;
        SinceDash+=Dt;
        if(Judged&&Beat==2)
        {
            Stop(Count()>=2);
            return Count()>=2?EEvent::Bank:EEvent::Fail;
        }
        if(Judged&&Front()<Rear&&Response<=0)
        {
            ++Beat;
            Released=Judged=false;Time=0;
        }
        return Cue;
    }
};
}
