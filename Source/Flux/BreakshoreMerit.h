#pragma once
#include "BreakshorePostRules.h"
#include "TempestRules.h"

// A station's veteran objective is local to this attempt. Only the ordinary
// sector settlement writes the profile. A retry can never cash an old goal.
namespace BreakshorePosts
{
enum class EMerit : int {Idle,Live,Expired,Won,Forfeit,Full,Paid};

struct FMerit
{
    static constexpr double Span=15.,Run=3.;
    EMerit State=EMerit::Idle;
    ECard Kind=ECard::Guard;
    int Count=0,District=0,Tier=0,Added=0;
    double Left=0,AfterDash=0;
    bool Active()const{return State==EMerit::Live;}
    bool Attempted()const{return State!=EMerit::Idle;}
    bool Banked()const{return State==EMerit::Won;}
    bool Settled()const{return State==EMerit::Paid||State==EMerit::Full||State==EMerit::Forfeit;}
    int Required()const{return Kind==ECard::Spotter?2:3;}

    static bool Eligible(const Tempest::FDraft& D,int Wave,int Level,bool Regular)
    {
        return Regular&&Wave>0&&D.ActiveWave==Wave&&D.PaidWave<Wave&&
            D.Tier>0&&D.Tier<=Tempest::Highest(Level)&&!D.Suspended;
    }
    bool Offer(const Tempest::FDraft& D,int Wave,int Level,bool Regular)const
    {
        return (State==EMerit::Idle||State==EMerit::Expired)&&Eligible(D,Wave,Level,Regular);
    }
    bool Start(ECard Card,const Tempest::FDraft& D,int Wave,int Level,bool Regular)
    {
        if(!Offer(D,Wave,Level,Regular))return false;
        *this=FMerit{};
        State=EMerit::Live;Kind=Card;Left=Span;District=Wave;Tier=D.Tier;
        return true;
    }
    void Cancel(){if(Active()||Banked())State=EMerit::Forfeit;}
    void Dash(){if(Active()&&Kind==ECard::Stride)AfterDash=Run;}
    void Tick(double Dt)
    {
        if(!Active()||!(Dt>0))return;
        AfterDash=AfterDash>Dt?AfterDash-Dt:0.;
        Left=Left>Dt?Left-Dt:0.;
        if(Left<.00001){Left=0;State=EMerit::Expired;}
    }
    bool ValidShot(bool Critical,float SinceHit)const
    {
        return Active()&&Left>0&&(Kind==ECard::Guard?SinceHit>=2.f:
            Kind==ECard::Spotter?Critical:AfterDash>.00001);
    }
    bool Hit(bool Critical,float SinceHit)
    {
        if(!ValidShot(Critical,SinceHit))return false;
        if(++Count==Required())State=EMerit::Won;
        return true;
    }

    // Run only *after* the normal CloseTempest. Its nonzero return proves
    // this was a first eligible clear. The counter is already persisted in
    // the same draft as the wallet. Even a second callback with the original
    // receipt cannot use this object to mint another Spark.
    template<class TCredit>
    void Settle(const Tempest::FDraft& D,int Cleared,int Bounty,bool Regular,TCredit Credit)
    {
        if(Active()){State=EMerit::Expired;return;}
        if(!Banked())return;
        State=EMerit::Forfeit;
        if(!Regular||District!=Cleared||D.ActiveWave!=District||D.PaidWave!=District||
           D.Suspended||D.Tier!=Tier||Tier<=0||!Tempest::ValidTier(Tier))return;
        if(D.Sparks>=Tempest::SparkLimit){State=EMerit::Full;return;}
        if(Bounty<=0||Bounty>Tempest::Rules(Tier).Bounty)return;
        Added=Credit(1);
        State=Added>0?EMerit::Paid:EMerit::Full;
    }
};
}
