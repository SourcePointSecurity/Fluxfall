// Compiler-only contact-pressure simulation. Units remain in striking distance.
// No actors, no rendering, no slots, and no runtime integration dependencies.
#include "Blindside.h"
#include "Tactics.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
namespace Blindside {int CheckPolicy();}
namespace FluxTactics {int CheckPolicies();}
namespace
{
struct FUnit
{
    int Type=0,Turns=0;
    float Wind=0,Max=0,Attack=0,Ready=0;
    bool Rear=false;
};
struct FStats
{
    int Hits=0,Attempts=0,Overlap=0,Peak=0,Starved=0;
    bool operator==(const FStats&)const=default;
};
void Check(bool OK,const char* Name)
{
    if(!OK){std::fprintf(stderr,"FAIL %s\n",Name);std::exit(1);}
}
FStats Run(int Hz,int Count,int Mix,int Stagger,bool Behind,int Journey,bool Upgrade)
{
    FUnit Enemies[18]={};
    int Order[18]={};
    const float Dt=1.f/Hz;
    const bool Watch=Upgrade&&Blindside::Eligible(Journey==1,false,false);
    FStats Out;
    float Since=10;
    for(int I=0;I<Count;++I){
        Order[I]=I;
        Enemies[I].Type=(Mix==1||(Mix==2&&I%2))?4:0;
        Enemies[I].Attack=(I%5)*Stagger*.11f;
    }
    for(int Frame=0;Frame<Hz*60;++Frame){
        Blindside::FWindow Gate;
        FluxTactics::FPressure Budget;
        Since+=Dt;
        for(int I=0;I<Count;++I){
            auto& E=Enemies[I];
            E.Attack-=Dt;
            E.Ready=E.Wind<=0&&E.Attack<=0?E.Ready+Dt:0;
            if(E.Wind>0)Budget.Reserve(FluxTactics::Profiles[E.Type].Role,E.Max-E.Wind);
            Gate.Observe(E.Rear,E.Wind,0);
        }
        std::sort(Order,Order+Count,[&](int A,int B){
            const float X=Enemies[A].Ready,Y=Enemies[B].Ready;
            return X==Y?A<B:X>Y;
        });
        int Active=0;
        for(int J=0;J<Count;++J){
            auto& E=Enemies[Order[J]];
            const auto Role=FluxTactics::Profiles[E.Type].Role;
            const bool Rear=Watch&&Blindside::Candidate(E.Type,Behind?-1.:1.,false);
            if(E.Wind>0){
                E.Wind-=Dt;
                if(E.Wind<=0){
                    ++Out.Attempts;
                    if(Since>=.26f){Since=0;++Out.Hits;}
                    E.Attack=.95f;
                }
            }else if(E.Ready>0&&Budget.Available(Role,7)&&(!Upgrade||Gate.Allows(Rear,Since))){
                E.Rear=Rear;
                const float Stock=FluxTactics::Warning(E.Type);
                E.Wind=E.Max=Rear?Gate.Start(E.Type,Stock):Stock;
                ++E.Turns;
                E.Ready=0;
                Budget.Reserve(Role,0);
            }
            Active+=E.Wind>0;
        }
        Out.Peak=std::max(Out.Peak,Active);
        Out.Overlap+=Active>1;
    }
    for(int I=0;I<Count;++I)Out.Starved+=Enemies[I].Turns==0;
    return Out;
}
}
int main()
{
    Check(Blindside::CheckPolicy()==0,"pure automation policy");
    Check(FluxTactics::CheckPolicies()==0,"existing tactics policy");
    int Trials=0,Controls=0,More=0;
    for(int Hz:{20,30,60,120,240}){
        int Original=0,Changed=0,Overlap=0;
        for(int Count:{1,2,4,18})for(int Mix=0;Mix<3;++Mix)for(int Offset=0;Offset<5;++Offset){
            const auto A=Run(Hz,Count,Mix,Offset,true,1,false);
            const auto B=Run(Hz,Count,Mix,Offset,true,1,true);
            ++Trials;Original+=A.Hits;Changed+=B.Hits;Overlap+=A.Overlap;More+=B.Hits>A.Hits;
            Check(B.Peak==1&&!B.Overlap&&!B.Starved,"single rear warning and fair rotation");
            for(int Mode:{0,1,2}){
                Check(A==Run(Hz,Count,Mix,Offset,Mode!=1,Mode,true),"unchanged Campaign, frontal Expedition and Swarm");
                ++Controls;
            }
        }
        std::printf("%3d Hz | baseline hits %d, Expedition hits %d | simultaneous rear frames %d -> 0\n",Hz,Original,Changed,Overlap);
    }
    std::printf("rear snapshots %d, controls %d, increased incoming hit count %d\n",Trials,Controls,More);
    Check(More==0,"no higher stationary rear hit count");
    std::puts("PASS");
}
