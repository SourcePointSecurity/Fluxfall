// Reproducible pacing estimates. Models Progress.cpp Kill, GunLevel, DamageFor,
// MagazineFor, IntervalFor and ReloadFor. No profile IO. These are hypotheses,
// not measured players. Cues and HP thresholds come from the live duel headers.
#include "CustodianDuel.h"
#include "../Source/Flux/WaymarkRules.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <vector>
using namespace Custodian;
#define CHECK(C) do{if(!(C)){std::fprintf(stderr,"Pace line %d\n",__LINE__);std::exit(1);}}while(false)
struct FProfile
{
    int Wave,Level=1,Kills=0;
    explicit FProfile(int W):Wave(W)
    {
        for(int J=1;J<W;++J)Kills+=J%4?8+2*std::min(26,J):6+std::min(J,10);
        int XP=20*Kills;
        while(XP>=Threshold(Level))XP-=Threshold(Level++);
    }
    static int Threshold(int L){return FluxWaymark::Cost(L);}
    int Eligible(int Unlock)const{
        int XP=0;
        for(int J=1;J<Unlock;++J)XP+=Threshold(J);
        return std::max(0,Kills-(XP+19)/20);
    }
};
struct FWeapon
{
    float Hit,Interval,Reload;
    int Size,Unlock;
};
struct FLoadout
{
    float Harm=0,Interval=0,Reload=0,Chance=0,Uptime=0;
    int Rounds=0;
    FLoadout(const FProfile& P,int Tier){
        const FWeapon Kestrel{24,.103f,1.72f,30,1},AK{30,.115f,1.91f,30,1};
        const FWeapon Hail{20,.075f,1.80f,36,3},Stratos{26,.081f,1.45f,38,12},Firestorm{54,.099f,1.40f,46,174};
        const auto& G=Tier==0?Kestrel:Tier==1?AK:P.Level>=174?Firestorm:P.Level>=12?Stratos:Hail;
        const float Share=Tier==0?.70f:Tier==1?.43f:.30f;
        const int Trained=int(P.Eligible(G.Unlock)*Share);
        const int Rank=int((std::sqrt(49.+.4*20*Trained)-7.)/2.);
        const float Gains=1+.035f*(P.Level-1)+.04f*Rank;
        const float Gear=Tier==0?1.f:Tier==1?(1.f+.032f*2+.06f):(1.f+.032f*4+.10f)*1.12f;
        const float Item=std::pow(1.f+.06f*(P.Level-1),.065f);
        Harm=G.Hit*Gains*1.15f*Item*Gear;
        Interval=G.Interval;Reload=G.Reload*std::max(.65f,1.f-.025f*Rank);
        Rounds=G.Size+std::min(Rank/2,6)*std::max(1,G.Size/12);
        Chance=Tier==0?.44f:Tier==1?.48f:.63f;
        Uptime=Tier==0?.72f:Tier==1?.76f:.85f;
    }
};
static float Boss(int W,int Z,bool Hard,bool Stock=false)
{
    const float Start=Z==0?1880.f:Z==1?2050.f:1825.f;
    const float Boost=float(std::max(0,W-15));
    const float V=Start*(1.f+.088f*float(W-1)+.055f*Boost)*(1.f+std::min(4.f,.045f*Boost));
    return V*(Stock?(Hard?1.21f:1.f):Health(W,Hard,Z));
}
struct FPace {float Time=0,Exposed=0;int Cuts=0,Signals=0,Seen=0;};
static FPace Fight(const FProfile& P,const FLoadout& G,int Tier,int Z,bool Hard,unsigned Seed,bool Stock)
{
    FClock S;S.Start(Z,Hard?2:0);
    const auto Random=[&](){Seed=Seed*1664525U+1013904223U;return (Seed>>8)*0x1p-24f;};
    const float Max=Boss(P.Wave,Z,Hard,Stock);
    float HP=Max,Next=0;
    const float Dt=1.f/60;
    const float Offset=Random()*2;
    FPace Out;
    int Rounds=G.Rounds;
    const auto Cool=[&](float T){return std::fmod(T+Offset,2.87f)<2.87f*G.Uptime;};
    for(int I=0;I<60*500;++I){
        const float Time=I*Dt;
        const int E=Tick(S,Dt,true);
        if(E==SummitDuel::Raise)++Out.Signals;
        if(S.Open()>0)Out.Exposed+=Dt;
        Next=std::max(-Dt,Next-Dt);
        if(Time<.7f||Next>0||!Cool(Time))continue;
        Next+=G.Interval;
        if(--Rounds==0){Rounds=G.Rounds;Next+=G.Reload;}
        if(Random()>=G.Chance)continue;
        bool Critical=false;
        // The least practiced profile fires through the body. Other profiles
        // try an interrupt after a visible reaction delay. Every shot can cut
        // at most one target. No spells, special procs, weakness or active buffs.
        if(S.Lit()&&S.Length-S.Left>(Tier==2?.28f:.48f)){
            const float Try=Tier==0?0.f:Tier==1?.17f:.48f;
            if(Random()<Try)Critical=S.Cut(S.Lit()&1?1:2);
        }else if(S.Open()>0)Critical=Random()<(Tier==2?.77f:Tier==1?.38f:.17f);
        const float Damage=G.Harm*(Critical?1.8f:1.f)*(S.Open()>0?1.46f:1.f);
        HP-=SummitDuel::Damage(HP,Max,Damage);
        S.Change(HP,Max);
        if(HP<=0){
            CHECK(S.Changes==2);
            Out.Time=Time;Out.Cuts=S.Cracks;Out.Seen=S.Stops;
            return Out;
        }
    }
    CHECK(false);return Out;
}
static void monotone()
{
    for(int Z=0;Z<3;++Z)for(bool H:{false,true}){
        float Prev=0;
        for(int W=1;W<=1000000;++W){
            const float V=Boss(W,Z,H);
            CHECK(std::isfinite(V)&&V>=Prev&&V<Prev*1.23f+4200);
            Prev=V;
        }
        CHECK(std::isfinite(Boss(2147483647,Z,H)));
    }
}
int main()
{
    monotone();
    std::puts("Wave,Level,Tier,Heroic,StockMedian,Median,P10,P90,Median0,Median1,Median2,Signals,Cuts,Stops,Exposure");
    for(int W:{5,16,17,36,37,65,100,101,200,201,500,501}){
        FProfile P(W);
        for(int Tier=0;Tier<3;++Tier)for(bool Hard:{false,true}){
            FLoadout G(P,Tier);
            std::vector<float> Raw,All;
            float Per[3]{};
            int Signals=0,Cuts=0,Stops=0;
            double Exposure=0;
            for(int Z=0;Z<3;++Z){
                std::vector<float> Times;
                for(unsigned I=1;I<=32;++I){
                    const auto Seed=(I+(Z+3*Tier)*101U)*237451U;
                    const auto Run=Fight(P,G,Tier,Z,Hard,Seed,false);
                    Times.push_back(Run.Time);All.push_back(Run.Time);
                    Raw.push_back(Fight(P,G,Tier,Z,Hard,Seed,true).Time);
                    Signals+=Run.Signals;Cuts+=Run.Cuts;Stops+=Run.Seen;Exposure+=Run.Exposed;
                }
                std::sort(Times.begin(),Times.end());
                Per[Z]=(Times[15]+Times[16])*.5f;
            }
            std::sort(All.begin(),All.end());std::sort(Raw.begin(),Raw.end());
            std::printf("%d,%d,%d,%d,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.2f,%.2f,%.2f,%.2f\n",W,P.Level,Tier,int(Hard),
                (Raw[47]+Raw[48])*.5,(All[47]+All[48])*.5,All[9],All[86],Per[0],Per[1],Per[2],
                Signals/96.,Cuts/96.,Stops/96.,Exposure/96.);
        }
    }
}
