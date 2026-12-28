#pragma once
#include <cmath>
#include <initializer_list>
#include <cstdint>

// Time, station choice and reward policy are shared by host and native tests.
namespace Ironwork
{
constexpr double Radius=875.,Cell=452.,Touch=153.;
constexpr float Dwell=.48f,MaxTemp=100.f;
enum class EPhase : uint8_t { Idle, Travel, Work, Offer, Pay, Claimed, Miss };
enum class EReason : uint8_t { None, Late, Overheat, Cancel, Out, Down, Changed };
enum class EJob : uint8_t { Ram, Hook, Sapper };
constexpr int Required(int Heat){return Heat==3?2:1;}
constexpr float Target(int Heat){return 4.55f+Heat*.94f;}
constexpr float Reach(EJob Job){return Job==EJob::Ram?866.f:Job==EJob::Hook?1480.f:2120.f;}
constexpr float Telegraph(EJob Job){return Job==EJob::Ram?1.59f:Job==EJob::Hook?1.74f:1.93f;}
constexpr int Charge(EJob Job){return Job==EJob::Ram?37:Job==EJob::Hook?33:29;}
constexpr int Mastery(int Rank){return Rank==1?120:Rank==2?270:Rank==3?510:0;}
constexpr int Alloy(int Rank,bool Stoke)
{
    const int Amount=Rank==1?25:Rank==2?60:Rank==3?110:0;
    return Stoke?Amount*6/5:Amount;
}
constexpr bool Eligible(bool Regular,bool Paid,bool Courier,int Opponents)
{
    return Regular&&!Paid&&!Courier&&Opponents>=4;
}
constexpr bool Valid(int Wave,int Stamp,int Rank){return Wave>=1&&Stamp==Wave&&Rank>0&&Rank<=3;}
constexpr float Clamp(float V,float Limit){return V<0?0:V>Limit?Limit:V;}
struct FCheck
{
    bool Inside=false,Hot=false,Ground=false,Alive=true,Done=false;
    int Pad=0; // -1 bank, +1 risk
    int Remaining=0;
};
struct FHeat
{
    EPhase Phase=EPhase::Idle;
    EReason Reason=EReason::None;
    bool Stoke=false,Power=false,Released=false;
    int Round=0,Stake=0,Proof=0,Selected=0;
    float Time=0,Progress=0,Temp=0,Age=0,Hold=0;
    bool Busy()const{return Phase==EPhase::Travel||Phase==EPhase::Work||Phase==EPhase::Offer;}
    bool Work()const{return Phase==EPhase::Work;}
    float Incoming()const{return Work()&&Power?(Stoke?1.15f:.80f):1.f;}
    float Reload()const{return Work()&&Power&&Stoke?1.45f:1.f;}
    float Beat()const{return std::fmod(Age,3.66f);}
    int Side()const{return (int(Age/3.66f)+Round)%2==0?1:-1;}
    bool Warn()const{return Work()&&Beat()>=1.31f&&Beat()<2.63f;}
    bool Vent()const{return Work()&&Beat()>=2.63f&&Beat()<3.55f;}
    bool Start(bool Fast)
    {
        if(Phase!=EPhase::Idle)return false;
        *this=FHeat{};Stoke=Fast;Round=1;Time=24;Phase=EPhase::Travel;
        return true;
    }
    void Heat()
    {
        Time=15.f+Round*2.f;Age=Progress=Hold=0;Power=false;
        Temp=Clamp(Temp-16.f,MaxTemp);Proof=Selected=0;Released=false;
        Phase=EPhase::Work;
    }
    void Stop(EReason Why)
    {
        if(!Busy())return;
        Reason=Why;Power=false;
        Phase=(Why==EReason::Out&&Stake>0)?EPhase::Pay:EPhase::Miss;
    }
    void Interrupt(bool Disarm)
    {
        if(!Work()||!Power)return;
        Proof+=Proof<Required(Round);
        Temp=Clamp(Temp-(Disarm?14.f:5.f),MaxTemp);
        Progress=Clamp(Progress+(Disarm?.67f:.29f),Target(Round));
    }
    void Drain(EJob Job)
    {
        if(Work())Temp=Clamp(Temp+Charge(Job),MaxTemp);
    }
    void Step(float Dt,FCheck C)
    {
        if(!Busy()||Dt<=0)return;
        if(!C.Alive){Stop(EReason::Down);return;}
        Time=Clamp(Time-Dt,30.f);
        if(Phase==EPhase::Travel&&C.Inside&&C.Ground)Heat();
        if(Phase==EPhase::Work)
        {
            Age+=Dt;
            Power=C.Inside;
            if(Temp>=MaxTemp){Stop(EReason::Overheat);return;}
            if(C.Inside)
            {
                if(C.Hot&&Vent())Temp=Clamp(Temp+Dt*34.f,MaxTemp);
                else Progress=Clamp(Progress+Dt*(Stoke?1.2f:1.f),Target(Round));
            }
            else Temp=Clamp(Temp-Dt*6.f,MaxTemp);
            if(Temp>=MaxTemp){Stop(EReason::Overheat);return;}
            if(Proof>=Required(Round)&&Progress>=Target(Round))
            {
                Stake=Round;Time=9.f;Hold=Age=0;Power=false;
                Phase=Stake==3?EPhase::Pay:EPhase::Offer;
            }
        }
        else if(Phase==EPhase::Offer)
        {
            Age+=Dt;
            // Standing on a socket before it lights must never commit a stake.
            if(!C.Pad)Released=true;
            const int Pick=Released&&C.Ground&&Age>.33f?C.Pad:0;
            if(Selected!=Pick){Selected=Pick;Hold=0;}
            if(Pick&&Time>0)Hold+=Dt;
            if(Time<=0||(Hold>=Dwell&&Pick<0))Phase=EPhase::Pay;
            else if(Hold>=Dwell&&Pick>0)
            {
                if(C.Remaining<4||C.Done)Stop(EReason::Out);
                else {++Round;Heat();}
            }
        }
        if(C.Done||C.Remaining<=2)Stop(EReason::Out);
        else if(Time<=0)Stop(EReason::Late);
    }
    bool Claim(int Wave,int Current,bool Paid,bool Alive)
    {
        if(Phase!=EPhase::Pay)return false;
        if(Paid||!Alive||Current!=Wave||Wave<=0||Stake<1||Stake>3)
        {Phase=EPhase::Miss;Reason=EReason::Changed;return false;}
        Phase=EPhase::Claimed;
        return true;
    }
};
// Search off the main axis first. The last two sites share the guaranteed
// starting approach, far enough below the regular tether ring.
template<typename Probe>
bool Search(uint32_t Seed,Probe Accept)
{
    struct FSpot {int X,Y;bool Along;};
    constexpr FSpot List[]={{-952,1652,true},{1694,1425,false},{1985,1290,true},{-1420,1194,false},
        {1442,1984,false},{1046,1880,false},{-2054,770,true},{2057,911,false},
        {-1599,607,true},{2116,1530,false},{-520,2088,true},{1315,1779,true},{919,1064,false},{1575,971,false},{1158,1570,true},{1203,845,true},
        {1902,739,true},{960,676,false},{846,548,true},{1645,426,true},{730,366,true},{1147,290,true}};
    for(int I=0;I<22;++I)
    {
        const auto& Spot=List[(I+(Seed>>5)%12)%22];
        for(int Pass:{0,1})
        {
            const int S=((Seed>>13)&1)^Pass?1:-1;
            if(Accept(Spot.X,S*Spot.Y,Spot.Along?1:0,Spot.Along?0:S))return true;
        }
    }
    return Accept(829,0,1,0)||Accept(1140,0,1,0);
}
}
