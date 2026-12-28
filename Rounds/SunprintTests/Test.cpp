#include "SunprintRules.h"
#include "PathRules.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <algorithm>
#include <cstdlib>
#undef assert
#define assert(Expr) do{if(!(Expr)){std::fprintf(stderr,"FAILED line %d: %s\\n",__LINE__,#Expr);std::exit(1);}}while(false)

using SunprintLaw::FGauge;
using Crew::FCast;
namespace Tests
{
    constexpr int Suri=Crew::Suri,Kest=Crew::Kest;
    inline bool Near(float A,float B){return std::abs(A-B)<1.e-4f;}
    FCast Snapshot(int Hero,int Style,int Build=0)
    {
        const int Skills[][6]={{0,0,0,0,0,0},{1,1,1,1,1,1},{1,1,2,2,2,1}};
        const int Pick[3]={1,2,Style};
        auto Kit=Crew::Snapshot(Hero,Skills[Build],Pick,9);
        Kit.Stamp=4.f;
        return Kit;
    }
    void AllRanks()
    {
        int ValidTrees=0,Profiles=0;
        for(int Code=0;Code<729;++Code)
        {
            int Skills[6]={},Points=0;
            bool Valid=true;
            for(int D=Code,I=0;I<6;++I,D/=3)
            {
                Skills[I]=D%3;Points+=Skills[I];
                if(I>=2&&Skills[I]&&Skills[I-2]==0)Valid=false;
            }
            if(!Valid||Points>9)continue;
            ++ValidTrees;
            for(int H:{Suri,Kest})for(int Path=0;Path<27;++Path)
            {
                const int Picks[]={Path%3,(Path/3)%3,Path/9};
                auto K=Crew::Snapshot(H,Skills,Picks,9);
                assert(K.Hero==H&&K.Mode==Picks[2]&&K.Stance==Picks[1]&&K.Resource==Picks[0]);
                assert(K.Duration>=6&&K.Duration<=8.01f&&K.Cooldown==22-2*Skills[0]);
                assert(K.Rank(0)==Skills[0]&&K.Rank(5)==Skills[5]);
                assert(K.Targets>0&&K.Targets<=3&&K.Hit>=.65f&&K.Hit<=1.74f&&K.Range<=2901);
                assert(K.Interval>.71f&&K.Interval<=.9f);
                const auto Locked=Crew::Snapshot(H,Skills,Picks,2);
                assert(!Locked.Mode&&!Locked.Resource&&!Locked.Stance);
                const auto Partial=Crew::Snapshot(H,Skills,Picks,8);
                assert(!Partial.Mode&&Partial.Resource==Picks[0]&&Partial.Stance==Picks[1]);
                const auto U=Crew::Utility(K,0,10,100);
                assert(U.Mana==(K.Resource==1?15.f:0.f)&&U.Recovery==(K.Resource==2?1.5f:0.f));
                assert(Near(U.Shield,K.Stance==2?7.f:0.f));
                const auto V=Crew::Utility(K,400,50,100);
                assert(V.Shield==0&&V.DashReduction==(K.Stance==1?2.f:0.f));
                FGauge G;
                G.Start(K);
                assert(G.Live(K)&&G.Ready(K)&&G.Targets(K)==K.Targets);
                const float Base=G.Damage(K,1);
                for(int L:{1,12,40,100,320,10000,100000000})
                {
                    const double Damage=G.Damage(K,L);
                    const double Ratio=Damage/Base;
                    assert(Damage>0&&std::isfinite(Damage)&&std::abs(Ratio-(20.+L)/21.)<1.e-6*Ratio);
                }
                for(int I=0;I<8;++I)
                {
                    assert(G.Feed(K,I)&&G.School==I);
                    assert(G.Targets(K)<=3&&G.Spells==I+1);
                    if(H==Suri)
                    {
                        assert(Near(G.Damage(K,1),1.4f*Base));
                        assert(G.Targets(K)==(K.Mode==1?1:K.Mode==2?3:2));
                        assert(G.Bright==K.Capacity*std::min(2,I+1));
                    }
                    else assert(G.Pressure==2.&&Near(G.Damage(K,1),Base));
                }
                assert(!G.Feed(K,-1)&&!G.Feed(K,8)&&G.Spells==8);
                G.Advance(K,9,0);
                assert(!G.Live(K)&&!G.Ready(K)&&G.Damage(K,1)==0&&!G.Commit(K,1,5,6));
                ++Profiles;
            }
        }
        std::printf("PASS %d legal rank trees, %d specialization profiles, eight schools, levels 1 to 100000000\n",ValidTrees,Profiles);
    }
    void Energy()
    {
        const auto S=Snapshot(Suri,0),K=Snapshot(Kest,2);
        FGauge G;
        G.Start(S);
        assert(!G.Ray(S,3.9f,5)&&!G.Ray(S,5.1f,5));
        assert(G.Feed(S,1)&&G.Bright==2);
        assert(!G.Commit(S,0,4,4)&&!G.Commit(S,3,4,4)&&G.Bright==2);
        assert(G.Commit(S,2,4,4)&&G.Bright==1&&G.Spent==1);
        for(int I=0;I<16;++I)assert(!G.Commit(S,2,4,4));
        G.Advance(S,.5,0);
        assert(!G.Commit(S,1,4.5f,4.5f));
        G.Advance(S,.5,0);
        assert(!G.Commit(S,1,4,5)&&G.Commit(S,1,4.5f,5));
        assert(!G.Bright&&G.Hits==3&&G.Launched==2);
        G.Start(K);
        assert(G.Bright==0&&G.Hits==0&&G.Last<0&&!G.Ray(K,5,5));
        assert(!G.Commit(K,0,-1,0)&&G.Pressure==1);
        assert(G.Commit(K,3,-1,4)&&G.Pressure==0);
        G.Advance(K,.1,5000); // Warp
        G.Advance(K,0,500);
        assert(!G.Ready(K)&&G.Pressure==0);
        G.Advance(K,.5,400);
        assert(!G.Ready(K)&&G.Pressure==.5);
        G.Advance(K,.5,400);
        assert(G.Ready(K)&&G.Pressure==1);
        for(int J=0;J<13;++J)G.Advance(K,.01,20);
        assert(G.Pressure==1&&!G.Commit(K,0,-1,4));
        assert(G.Feed(K,6)&&G.Pressure==2.);
        assert(G.Commit(K,2,-1,4)&&G.Pressure==1.&&!G.Ready(K));
        G.Advance(K,.8,0);
        assert(G.Ready(K)&&G.Commit(K,1,-1,4)&&G.Pressure==0);
        assert(Near(SunprintLaw::Barrier(100,0,K.Shield),3));
        assert(Near(SunprintLaw::Barrier(100,23,K.Shield),2));
        assert(SunprintLaw::Barrier(100,42,K.Shield)==0);
        std::puts("PASS blocked release, stale and duplicate impacts, instant travel, full hold, reserve, shield cap");
    }
    void Paths()
    {
        using namespace SlipPaths;
        int Check=0;
        for(int H:{Suri,Kest})for(int Gate:{1,2})for(int Style:{0,1,2})for(int Finish:{0,1,2})
        {
            const int Code=Gate+Style*3+Finish*9;
            FWindow W;
            W.Begin(H,Code,18,7,1);
            const auto GoalNow=W.GoalNow();
            assert(GoalNow==(H==Suri?(Gate==1?EGoal::Ray:EGoal::Spell):(Gate==1?EGoal::Jet:EGoal::Dash)));
            assert(W.Signal(H,1,GoalNow,W.Serial+1)==ESignal::Idle);
            assert(W.Count==0);
            if(Gate==1)assert(W.Signal(H,2,GoalNow,W.Serial)==ESignal::Idle);
            assert(W.Signal(H,3,GoalNow,W.Serial)==ESignal::Ready);
            assert(W.Spend(H,4)&&!W.Spend(H,4));
            if(Finish)assert(W.Signal(H,5,W.GoalNow(),W.Serial)==ESignal::Reward);
            assert(W.Phase==EPhase::Off);
            ++Check;
        }
        std::printf("PASS %d complete Paths with either opening\n",Check);
    }
    struct FRun
    {
        int Shots,Hits,Bright;
        float One,Group,Shield;
    };
    FRun Run(const FCast& Kit,int FPS,int Level,int Spells,double Speed,double WeaponPeriod)
    {
        FGauge G;G.Start(Kit);
        const bool Ray=Kit.Hero==Suri;
        const double Dt=1./FPS;
        float Total=0,Group=0,Shield=0;
        int TriggerCount=0;
        while(G.Live(Kit))
        {
            if(G.Spells<Spells&&G.Elapsed>=.25+G.Spells*2.25)G.Feed(Kit,G.Spells%8);
            const bool Pulse=G.Elapsed+1.e-8>=TriggerCount*WeaponPeriod;
            if(Pulse)++TriggerCount;
            if((!Ray||Pulse)&&G.Ready(Kit))
            {
                const float Stamp=Kit.Stamp+float(G.Elapsed),Damage=G.Damage(Kit,Level);
                const int N=G.Targets(Kit);
                assert(G.Commit(Kit,N,Stamp,Stamp));
                Total+=Damage;Group+=Damage*float(N);
                Shield+=SunprintLaw::Barrier(100,Shield,Kit.Shield);
                if(Ray)
                {
                    for(int Pellet=1;Pellet<16;++Pellet)assert(!G.Commit(Kit,1,Stamp,Stamp));
                }
            }
            G.Advance(Kit,Dt,Speed*Dt);
        }
        return {G.Launched,G.Hits,G.Spent,Total,Group,Shield};
    }
    void Balance()
    {
        constexpr int Rates[]={24,30,50,60,90,120,144,240};
        int Trials=0;
        for(int H:{Suri,Kest})for(int Build:{0,1,2})for(int Style:{0,1,2})for(int Spells:{0,1,2,3})
        for(double X:{0.,.075,.15,.6,1.4})for(double Speed:{0.,345.,660.,1060.,1430.})
        {
            if((H==Suri&&Speed!=0.)||(H==Kest&&X!=0.))continue;
            const auto Kit=Snapshot(H,Style,Build);
            int Lo=99,Hi=0;
            for(int FPS:Rates)
            {
                const auto R=Run(Kit,FPS,1,Spells,Speed,X);
                Lo=std::min(Lo,R.Shots);Hi=std::max(Hi,R.Shots);
                assert(R.Shots>=1&&R.Shots<=11&&R.One>0&&R.Hits<=3*R.Shots&&R.Shield<=25.001);
                if(H==Kest&&Speed==0)assert(R.Shots==1+Spells);
                if(H==Suri&&Style==1)assert(R.Hits==R.Shots);
                ++Trials;
            }
            if(Hi-Lo>1)std::printf("drift h=%d build=%d style=%d spells=%d speed=%g period=%g min=%d max=%d\n",H,Build,Style,Spells,Speed,X,Lo,Hi);
            assert(Hi-Lo<=1);
        }
        std::printf("PASS %d casts across eight frame rates 24 to 240 Hz\n",Trials);
        std::puts("operator,build,mode,spells,launches,contacts,boosted,solo,packed,shield");
        for(int H:{Suri,Kest})for(int Build:{0,1,2})for(int M:{0,1,2})for(int S:{0,2})
        {
            const auto R=Run(Snapshot(H,M,Build),60,1,S,660,.125);
            std::printf("%s,%d,%d,%d,%d,%d,%d,%.1f,%.1f,%.1f\n",H==Suri?"Suri":"Kest",Build,M,S,R.Shots,R.Hits,R.Bright,R.One,R.Group,R.Shield);
        }
    }
}
int main()
{
    Tests::AllRanks();
    Tests::Energy();
    Tests::Paths();
    Tests::Balance();
}
