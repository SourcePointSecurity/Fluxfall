// Standalone check of the exact input, reward, and seeded order code.
#include "BreakshorePostRules.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace B=BreakshorePosts;
static unsigned long long Checks=0;
static int Runs=0;
static void Require(bool Value,const char* What)
{
    ++Checks;
    if(!Value){
        std::fprintf(stderr,"StationStudy FAIL %s run=%d check=%llu\n",What,Runs,Checks);
        std::exit(1);
    }
}
static void Motion(const B::FOrder& Deal,int Seat,int Route,int Rate,int Seed)
{
    unsigned State=B::Mix(unsigned(Seed)+193u);
    float Step=1.f/float(Rate);
    float Peak=Step;
    int Pick=Seat;
    B::FDecision Decision;
    auto Tick=[&](bool Aim,bool Grounded,int At){
        if(Seed){
            State=B::Mix(State+1u);
            Step=(.5f+float(State%101u)*.01f)/float(Rate);
            Peak=std::max(Peak,Step);
        }
        return Decision.Step(Step,At,Aim,Grounded);
    };
    auto Dwell=[&](B::EEvent Expected){
        const float Duration=Decision.Goal();
        float Elapsed=0;
        B::EEvent Last=B::EEvent::None;
        while(Last==B::EEvent::None&&Elapsed<2.f){
            Last=Tick(true,true,Pick);
            Elapsed+=Step;
            Require(Elapsed+.0001f>=Duration||Last==B::EEvent::None,"no early trigger");
        }
        Require(Last==Expected&&Elapsed<=Duration+Peak+.0001f,"timed focus");
    };
    ++Runs;
    for(int J=0;J<2*Rate;++J){
        Tick(true,false,Seat);Tick(false,true,Seat);Tick(true,true,-1);
        Require(!Decision.Entered()&&Decision.Dwell==0,"dash, partial fire, movement and outside");
    }
    Dwell(B::EEvent::Pick);
    Require(Decision.Start==Seat,"selected seat");
    if(Route==2){
        Decision.Interrupt();
        for(int J=0;J<2*Rate;++J)Tick(true,true,Seat);
        Require(Decision.State==B::EStep::Ready&&Decision.Lift&&!Decision.Entered(),"held aim on reconnect");
        Tick(false,true,-1);Dwell(B::EEvent::Pick);
    }
    if(Route==0)Dwell(B::EEvent::Single);
    else{
        Require(Tick(false,true,-1)==B::EEvent::Leave,"leave to link");
        Require(Decision.Left==B::LinkTime,"full carry budget");
        for(int J=0;J<2*Rate;++J)Tick(true,true,Seat);
        Require(Decision.State==B::EStep::Carrying&&Decision.Dwell==0,"cannot pair with self");
        if(Route==2){
            const float Left=Decision.Left;
            Decision.Interrupt();
            Require(Decision.Left==Left&&Decision.State==B::EStep::Carrying,"pause preserves link");
            for(int J=0;J<Rate;++J)Tick(true,true,1-Seat);
            Require(Decision.State==B::EStep::Carrying&&Decision.Dwell==0,"require neutral after pause");
            Tick(false,true,-1);
        }
        if(Route==3){
            for(int J=0;J<40*Rate;++J)Tick(true,true,Seat);
            Require(Decision.State==B::EStep::Ready&&Decision.Lift&&Decision.Start<0,"timeout never re-arms held aim");
            Tick(false,true,-1);
            Require(!Decision.Lift,"release permits deliberate retry");
            return;
        }
        Pick=1-Seat;Dwell(B::EEvent::Pair);
    }
    B::FGrant Reward;
    Reward.Start(Deal,Seat,Route!=0);
    Require(Reward.Time==(Route?8.f:5.f),"reward duration");
    Require(Reward.Has(Deal.Type[Seat])&&Reward.Has(Deal.Type[1-Seat])==(Route!=0),"grant mask");
    Require(Reward.Refund==(Reward.Has(B::ECard::Stride)?(Route?2:1):0),"free dashes");
    Require(Reward.Catch==(Reward.Has(B::ECard::Guard)?(Route?5:3):0),"bolt catches");
    for(int J=0;J<2*Rate;++J){
        Decision.Interrupt();
        Require(Tick(true,true,J&1)==B::EEvent::None&&Decision.State==B::EStep::Spent,"single use");
    }
    Reward.Time=0;
    Require(!Reward.Has(Deal.Type[Seat])&&!Reward.Has(Deal.Type[1-Seat]),"timed expiry");
}
int main()
{
    unsigned Orders=0,Deals=0;
    int Histogram[3][9]{};
    for(int Seed=0;Seed<160;++Seed)for(int Wave=1;Wave<=450;++Wave)for(int Mode=0;Mode<3;++Mode){
        unsigned A=0,Bits=0;
        for(int Surge=0;Surge<(Mode==2?3:1);++Surge){
            B::FOrder Deal,Copy;
            Deal.Deal(unsigned(Seed),Wave,Mode,Surge);Copy.Deal(unsigned(Seed),Wave,Mode,Surge);
            Require(Deal.Key==Copy.Key&&Deal.Type[0]==Copy.Type[0]&&Deal.Type[1]==Copy.Type[1],"stable deal");
            const int Code=3*int(Deal.Type[0])+int(Deal.Type[1]);
            Require(Code>=0&&Code<9&&Deal.Type[0]!=Deal.Type[1],"distinct and valid");
            A|=B::Bit(Deal.Type[0]);Bits|=B::Bit(Deal.Type[1]);
            ++Histogram[Mode][Code];Orders|=1u<<Code;++Deals;
        }
        if(Mode==2)Require(A==7&&Bits==7,"all three choices in consecutive surges");
    }
    Require(Orders==0xeeu&&Deals==360000u,"all six ordered pairs");
    for(int Mode=0;Mode<3;++Mode)for(int J=0;J<9;++J)if(J%4){
        const int Mean=(Mode==2?36000:12000);
        Require(std::abs(Histogram[Mode][J]-Mean)<Mean/20,"seeded deck bias");
    }
    B::FDecision Invalid;
    for(float Dt:{0.f,-1.f,1.f,.251f,std::numeric_limits<float>::quiet_NaN()})
        Require(Invalid.Step(Dt,0,true,true)==B::EEvent::None&&Invalid.Dwell==0,"bad frame input");
    for(int Rate:{12,18,24,30,48,60,75,90,100,120,144,165,240})for(int Seed=0;Seed<48;++Seed)
        for(int Seat:{0,1})for(int Route=0;Route<4;++Route){
            B::FOrder Deal;Deal.Deal(unsigned(Seed),Rate,Seed%3,0);
            Motion(Deal,Seat,Route,Rate,Seed);
        }
    std::printf("StationStudy PASS deals=%u modes=3 routes=4 rates=13 runs=%d checks=%llu\n",Deals,Runs,Checks);
    return 0;
}
