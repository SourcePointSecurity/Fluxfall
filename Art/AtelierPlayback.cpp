// One full magazine through the live shot planner. No Unreal, assets or user profiles required.
// 120 Hz input, pinned contact, no falloff, no splash, affixes, refunds or training.
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <string>
#include <fstream>
#include <iostream>
#include "ArsenalCycle.h"

namespace Rehearsal
{
using namespace Arsenal;
struct FEntry
{
    const char* Name;int Model;float Hit,Period,Spread,Reload;int Capacity,Pellets,Gate;
};
#define TEXT(X) X
constexpr FEntry Guns[]={
#include "ArsenalCatalog.inl"
};
#undef TEXT
static_assert(sizeof(Guns)/sizeof(*Guns)==End-First);
struct FTurn
{
    int Procs=0,FirstShot=0,Count=0;
    std::string Sequence;
    double Seconds=0,Power=0;
    double Dps() const {return Power/Seconds;}
};
FTurn Play(int Id,bool Weave)
{
    const auto& G=Guns[Id-First];
    const auto& R=Rule(Id);
    const EPump Pump=R.Pump;
    FInput In;
    In.Ammo=In.Capacity=G.Capacity;
    FCycle Cycle;
    FTurn Turn;
    double Ready=0;
    // Sample a whole magazine, accounting for the release, travel and landing
    // windows between shots. A critical action qualifies a follow-up shot,
    // without multiplying the displayed contact by the target's headshot bonus.
    while(In.Ammo>0){
        const bool NeedsLift=Weave&&Pump==EPump::Vent&&Cycle.Count>=R.Cost&&!Cycle.Steam;
        const bool Beat=Weave&&Pump==EPump::Beat&&Turn.Count>0;
        const bool Still=Weave&&(Pump==EPump::Brace||Pump==EPump::Focus||Pump==EPump::Rest);
        const bool Running=Weave&&(Pump==EPump::Forward||Pump==EPump::Back||Pump==EPump::Run);
        const bool Jump=Weave&&Pump==EPump::Land;
        const bool Reverse=Weave&&Pump==EPump::Reverse;
        const bool ChangeAim=Weave&&(Pump==EPump::Rise||Pump==EPump::Fade);
        double Wait=Ready;
        if(NeedsLift)Wait=std::max(Wait,.155);
        if(Beat||Still)Wait=std::max(Wait,double(Time(Id))+.001);
        if(Running)Wait=std::max(Wait,R.Cost/470.+.01);
        if(Jump)Wait=std::max(Wait,.81);
        if(Reverse)Wait=std::max(Wait,.31);
        if(ChangeAim&&Turn.Count)Wait=std::max(Wait,.196);
        const bool TideTechnique=Weave&&R.House>=5;
        if(TideTechnique){
            const bool Distance=Pump==EPump::Hitch||Pump==EPump::Haul;
            const double Build=Distance?R.Cost/412.:Pump==EPump::Scull?.39:double(Time(Id));
            Wait=std::max(Wait,Build+.152);
        }
        In.Held=!(Beat||NeedsLift||Still);
        In.Aim=Weave&&(Pump==EPump::Focus||(ChangeAim&&((Turn.Count&1)==(Pump==EPump::Rise))))?1.f:0.f;
        In.Forward=Running?(Pump==EPump::Forward?470.f:Pump==EPump::Back?-470.f:0.f):0.f;
        const int Steps=std::max(1,int(std::ceil(Wait*120.)));
        In.Dt=float(Wait/Steps);
        for(int Tick=0;Tick<Steps;++Tick){
            In.Side=Running&&Pump==EPump::Run?470.f:Reverse?(Tick<Steps/2?290.f:-290.f):Still?0.f:115.f;
            In.Air=Jump&&Tick*6<Steps*5;
            if(TideTechnique){
                const bool EndStep=(Steps-Tick)*In.Dt<.119;
                In.Side=In.Forward=0;
                switch(Pump){
                case EPump::Hitch:In.Forward=EndStep?0.f:412.f;break;
                case EPump::Tack:In.Side=In.Forward=252.f;break;
                case EPump::Haul:In.Forward=EndStep?341.f:-412.f;break;
                case EPump::Reef:In.Aim=1;In.Side=193;break;
                case EPump::Glide:In.Air=true;In.Side=290;break;
                case EPump::Thaw:In.Aim=EndStep?0.f:1.f;break;
                case EPump::Scull:In.Side=(Tick*3/Steps==1)?-210.f:210.f;break;
                case EPump::Crack:In.Forward=EndStep?320.f:0.f;break;
                default:break;
                }
            }
            Cycle.Step(Id,In);
        }
        const auto Plan=Cycle.Plan(Id,In.Aim);
        const bool Crit=Weave&&Pump==EPump::Crit;
        const bool Tech=Technique(Plan,Weave?Pump==EPump::Repeat:true);
        Turn.Sequence.push_back(Tech?'1':'0');
        if(Tech&&++Turn.Procs==1)Turn.FirstShot=Turn.Count+1;
        Turn.Power+=G.Hit*Plan.Rays*Contact(Plan,0,Tech,Crit,false);
        Turn.Seconds+=Wait;
        Ready=G.Period*Plan.Delay;
        if(Tech&&Plan.Marked&&R.Gift==EGift::Quick)Ready*=.60;
        ++Turn.Count;
        Cycle.Spend(Plan);
        --In.Ammo;
        Cycle.Confirm(Plan,Plan.Rays,Crit,Tech);
    }
    Turn.Seconds+=G.Reload+Ready;
    return Turn;
}
}
int main(int argc,char** argv)
{
    using namespace Rehearsal;
    if(argc!=2)return 5;
    std::ofstream Out(argv[1]);
    Out<<std::setprecision(10)<<"id\tgate\tcapacity\tbase\twoven\tprocs\tfirst\tseconds\tpower\tprime\tcritical\tfinish\tstring\n";
    int Procs=0,Shots=0,Low=0;
    for(int Id=First;Id<End;++Id){
        const auto& G=Guns[Id-First];
        const auto Base=Play(Id,false);
        const auto Woven=Play(Id,true);
        if(G.Pellets!=Rule(Id).Rays||G.Model!=ModelFor(Id)||Woven.Procs<1||Woven.Procs>Woven.Count||Base.Count!=G.Capacity||
            Woven.Count!=G.Capacity||Woven.FirstShot<1||Woven.FirstShot>G.Capacity||!std::isfinite(Woven.Dps())||
            Woven.Dps()<1.||Base.Dps()<1.||!std::isfinite(Base.Dps())){
            std::cerr<<"Bad plan at "<<Id<<' '<<G.Name<<" procs="<<Woven.Procs<<" first="<<Woven.FirstShot<<" base="<<Base.Dps()<<"\n";
            return 1;
        }
        const auto V=FCycle{}.Plan(Id,0.f);
        const auto Hit=[&](bool Critical,bool LowHP){return G.Hit*G.Pellets*Contact(V,0,true,Critical,LowHP);};
        Shots+=Base.Count+Woven.Count;
        Procs+=Woven.Procs;
        Low+=int(Woven.Dps()<Base.Dps());
        Out<<Id<<'\t'<<G.Gate<<'\t'<<G.Capacity<<'\t'<<Base.Dps()<<'\t'<<Woven.Dps()<<'\t'<<Woven.Procs<<'\t'
           <<Woven.FirstShot<<'\t'<<Woven.Seconds<<'\t'<<Woven.Power<<'\t'<<Hit(false,false)<<'\t'<<Hit(true,false)<<'\t'<<Hit(false,true)<<'\t'<<Woven.Sequence<<'\n';
    }
    Out.flush();
    if(!Out)return 7;
    std::cout<<"Magazine PASS "<<End-First<<" new guns / "<<Shots<<" rounds / "<<Procs<<" woven rounds / "<<Low<<" trade sustained damage for utility.\n";
    return 0;
}
