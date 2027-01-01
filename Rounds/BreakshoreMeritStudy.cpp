// Run Rounds\BreakshoreMeritStudy.cmd from a Windows source checkout.
// Includes the shipping trigger conditions and the actual Tempest transaction.
#include "BreakshoreMerit.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace B=BreakshorePosts;
using B::EMerit;
using B::ECard;
static unsigned long long Checks=0;
static int Districts=0,Clocks=0;
static void Check(bool X,const char* What)
{
    ++Checks;
    if(!X){
        std::fprintf(stderr,"Merit FAIL %s district=%d clock=%d checks=%llu\n",What,Districts,Clocks,Checks);
        std::exit(1);
    }
}

static Tempest::FDraft Open(int Wave,int Tier,int Wallet)
{
    Tempest::FDraft D{};
    D.SelectedTier=Tier;D.Sparks=Wallet;D.PaidWave=Wave-1;
    Check(Tempest::Begin(D,{300,Wave,false},24)==Tier,"begin veteran district");
    return D;
}

static B::FMerit Goal(ECard Kind,const Tempest::FDraft& D)
{
    B::FMerit G{};
    Check(G.Start(Kind,D,D.ActiveWave,300,true),"first offer");
    Check(!G.Start(Kind,D,D.ActiveWave,300,true),"no restart during the window");
    if(Kind==ECard::Stride)G.Dash();
    for(int I=0;I<G.Required();++I){
        Check(!G.Hit(Kind!=ECard::Spotter,0.f)||Kind==ECard::Stride,"guard and spotter negative");
        if(Kind!=ECard::Stride)Check(G.Hit(true,2.f),"eligible trigger");
    }
    Check(G.Banked()&&!G.Hit(true,2.f),"surplus hits ignored");
    Check(!G.Start(Kind,D,D.ActiveWave,300,true),"no second claim in next surge");
    return G;
}

static void Timing(int Rate,ECard Kind,int Seed)
{
    ++Clocks;
    const auto D=Open(7,1,0);
    B::FMerit G{};
    Check(G.Start(Kind,D,7,300,true),"clock start");
    if(Kind==ECard::Stride){
        Check(!G.Hit(true,20),"requires dash");
        G.Dash();
    }
    double Elapsed=0,Peak=0;
    unsigned Deck=unsigned(Seed);
    while(G.Active()){
        Deck=B::Mix(Deck+19u);
        const double Dt=double(float(Seed?.5+double(Deck%101u)/100.:1.)/float(Rate));
        if(Dt>Peak)Peak=Dt;
        if(Kind==ECard::Stride&&std::abs(Elapsed-3.)>.00001)
            Check(G.ValidShot(true,20)==(Elapsed<3.),"dash boundary");
        if(Kind==ECard::Guard){
            Check(!G.ValidShot(true,1.999f)&&G.ValidShot(false,2.f),"two quiet seconds");
            Check(!G.ValidShot(true,std::numeric_limits<float>::quiet_NaN()),"nonfinite combat timer");
        }
        const auto Before=G.Left;
        G.Tick(0);G.Tick(-Dt);G.Tick(std::numeric_limits<double>::quiet_NaN());
        Check(Before==G.Left,"pause and invalid dt");
        G.Tick(Dt);Elapsed+=Dt;
        Check(Elapsed<16.,"bounded window");
    }
    Check(Elapsed>=B::FMerit::Span-.00001&&Elapsed<=B::FMerit::Span+Peak+.00001,"frame-rate independent");
    Check(G.State==EMerit::Expired&&!G.Hit(true,20),"no late hit");
    Check(G.Start(Kind,D,7,300,true)&&G.Count==0&&G.AfterDash==0,"fresh surge after expiry");
}

static void Payout(int Wave,int Tier,int Space,ECard Kind,int Edge)
{
    ++Districts;
    auto D=Open(Wave,Tier,Tempest::SparkLimit-Space);
    const int Before=D.Sparks;
    if(!Tier){
        Check(!B::FMerit{}.Offer(D,Wave,300,true),"standard unchanged");
        return;
    }
    Check(!B::FMerit{}.Offer(D,Wave,300,false),"practice and special modes");
    Check(!B::FMerit{}.Offer(D,Wave,Tempest::Rules(Tier).Level-1,true),"under level");
    Check(!B::FMerit{}.Offer(D,Wave+1,300,true)&&!B::FMerit{}.Offer(D,Wave-1,300,true),"stale room");
    auto G=Goal(Kind,D);
    const auto C=Tempest::FContext{300,Wave,false};
    Tempest::FAlternate Alt{};
    if(Edge==1){
        const auto R=Tempest::Act(D,C,Tempest::EAction::LowerNow,Tier-1,{},Alt);
        Check(R.Allowed()&&D.Suspended,"lower tier");
    }
    if(Edge==2){
        G={};
        Tempest::Repair(D,C,24);
        Check(Tempest::Begin(D,C,24)==Tier,"retry reload");
    }
    if(Edge==3){
        const auto R=Tempest::Act(D,C,Tempest::EAction::Schedule,Tier-1,{},Alt);
        Check(R.Allowed()&&D.Tier==Tier&&!D.Suspended,"next sector only");
    }
    if(Edge==4)G.Cancel();
    if(Edge==5){
        G={};Check(G.Start(Kind,D,Wave,300,true),"unfinished goal");
    }
    Check(D.Sparks==Before,"no early settlement");
    const int Bounty=Tempest::Clear(D,C);
    const int After=D.Sparks;
    int Calls=0;
    auto Credit=[&](int N){++Calls;return Tempest::Grant(D,N);};
    const bool Active=Edge!=6;
    const int ClearWave=Edge==7?Wave-1:Wave;
    const int Receipt=Edge==8?0:Bounty;
    G.Settle(D,ClearWave,Receipt,Active,Credit);
    const bool Earned=(Edge==0||Edge==3)&&After<Tempest::SparkLimit;
    Check(D.Sparks==After+int(Earned)&&D.Sparks<=Tempest::SparkLimit,"actual wallet delta");
    Check(Calls==int(Earned)&&G.Added==int(Earned),"callback only on legitimate payout");
    if(!Edge||Edge==3)Check(G.State==(Earned?EMerit::Paid:EMerit::Full),"receipt matches credit");
    const int Paid=D.Sparks;
    G.Settle(D,Wave,Bounty,true,Credit);
    Check(D.Sparks==Paid&&Calls==int(Earned),"one payment across callbacks");
    Tempest::Repair(D,{300,Wave+1,false},24);
    Check(!Tempest::Clear(D,C)&&!B::FMerit{}.Offer(D,Wave,300,true)&&D.Sparks==Paid,"no reissue on load");
}

int main()
{
    constexpr ECard Cards[]={ECard::Guard,ECard::Spotter,ECard::Stride};
    constexpr int Rates[]={12,20,24,30,48,60,90,120,144,165,240};
    for(auto Kind:Cards){
        for(int Rate:Rates)for(int Seed=0;Seed<35;++Seed)Timing(Rate,Kind,Seed);
        for(int W=1;W<=450;++W)for(int T=0;T<=Tempest::TierCount;++T)
            for(int Space=0;Space<=13;++Space)for(int Edge=0;Edge<9;++Edge)Payout(W,T,Space,Kind,Edge);
    }
    std::printf("Merit PASS checks=%llu transactions=%d timers=%d rates=11 cards=3\n",Checks,Districts,Clocks);
}
