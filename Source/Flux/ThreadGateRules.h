#pragma once
// Thread the Gate is a local challenge. No random draws or mutable save
// records are used until the district is actually cleared.
namespace ThreadGate
{
enum class ETask:int { Idle, Volley, Follow, Reverse };
enum class EStep:int { Rest, Hit, Cross, Done };
constexpr ETask Challenge(int Round)
{
    return Round==3?ETask::Volley:Round==6?ETask::Follow:Round==8?ETask::Reverse:ETask::Idle;
}
constexpr int Value(int Count){return Count>=3?12:Count==2?7:Count==1?3:0;}
constexpr int Bit(ETask Kind)
{
    return Kind==ETask::Volley?1:Kind==ETask::Follow?2:Kind==ETask::Reverse?4:0;
}
constexpr int Tally(int Bits){return (Bits&1)+((Bits>>1)&1)+((Bits>>2)&1);}
constexpr bool Offered(int Mode,bool Contract,bool Regular,bool Pending,bool Siege,bool Practice)
{
    return Mode==1&&Contract&&Regular&&Pending&&Siege&&!Practice;
}
constexpr float Interval=.16f;
constexpr double Height=244.;
constexpr double Bottom=2.;
constexpr double StepLimit=340.;
constexpr double MinWidth=90.;
constexpr double MaxWidth=225.;
constexpr double MaxRange=1760.;
struct FPoint {double X,Y,Z;};
// Segment zeroes, shots along the plane and legs above an indoor arch are
// deliberately excluded. Foot traffic gets a little more edge clearance.
constexpr bool Pass(FPoint A,FPoint B,double Width,bool OnFoot)
{
    if(!(Width>=MinWidth&&Width<=MaxWidth))return false;
    if(!((A.X<0&&B.X>=0)||(A.X>0&&B.X<=0)))return false;
    const double Dx=B.X-A.X,Dy=B.Y-A.Y,Dz=B.Z-A.Z;
    if(OnFoot){
        if(Dx*Dx+Dy*Dy+Dz*Dz>StepLimit*StepLimit)return false;
    }else if(A.X*B.X>0||Dx*Dx<18.*18.)return false;
    const double T=-A.X/Dx;
    const double Side=A.Y+Dy*T,Z=A.Z+Dz*T;
    const double Limit=Width-(OnFoot?17.:5.);
    return Side<=Limit&&Side>=-Limit&&Z>=Bottom&&Z<=Height;
}
struct FRun
{
    int Wave=0,Wins=0,Steps=0;
    float Next=0;
    bool Settled=false;
    constexpr ETask Kind()const{return Challenge(Wave);}
    constexpr int Count()const{return Tally(Wins);}
    constexpr int Bank()const{return Value(Count());}
    constexpr bool Move(int Round)
    {
        if(Settled||Round<=Wave)return false;
        Wave=Round;Steps=0;Next=0.f;return true;
    }
    constexpr EStep Need()const
    {
        if(Settled||Kind()==ETask::Idle)return EStep::Rest;
        if(Wins&Bit(Kind()))return EStep::Done;
        if(Kind()==ETask::Follow&&Steps==1)return EStep::Cross;
        if(Kind()==ETask::Reverse&&Steps==0)return EStep::Cross;
        return EStep::Hit;
    }
    constexpr bool Working()const{return Need()==EStep::Cross||Need()==EStep::Hit;}
    constexpr bool Accept(EStep Action,float Now)
    {
        if(!Working()||Need()!=Action||!(Now>=Next))return false;
        // A shotgun volley or lingering ground effect earns one step at once.
        // Crossing after a shot is immediate, including on a single frame.
        Next=Action==EStep::Hit&&Kind()!=ETask::Follow?Now+Interval:Now;
        ++Steps;
        if(Steps>=(Kind()==ETask::Reverse?3:2))Wins|=Bit(Kind());
        return true;
    }
    constexpr int Settle(bool Cleared,bool Real,int Stock,int MaxStock)
    {
        if(Settled||!Cleared)return 0;
        Settled=true;
        if(!Real||Stock<0||Stock>=MaxStock)return 0;
        const int Space=MaxStock-Stock;
        return Space<Bank()?Space:Bank();
    }
};
static_assert(Challenge(1)==ETask::Idle&&Challenge(8)==ETask::Reverse);
static_assert(Pass({-80.,2.,144.},{130.,7.,108.},155.,false));
static_assert(!Pass({-200.,4.,90.},{200.,11.,84.},130.,true));
}

