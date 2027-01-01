#pragma once

#include "JourneyRules.h"

// The opening district teaches shooting on the move. All three flanks are
// optional. No damage floor, wall clock gate, health reset or per-hit cap.
namespace Broadside
{
constexpr float Travel=305.f;
constexpr float Breach=4.5f;
constexpr float AfterHit=1.9f;
constexpr int Bonus=40;
constexpr float HotAt=35.f;
constexpr float Leak=.0125f;
constexpr float RatedSeconds=210.f;
constexpr float Ceiling=106000.f;

constexpr bool Eligible(int Sector,int Mode,bool Siege,bool Keep){
    return Siege&&Sector==1&&!Keep&&FluxJourney::Valid(Mode);
}
constexpr float Hull(float Old,float Sustained){
    // Snapshot once, with a ceiling on high-tier guns. A low-output weapon
    // should never pay the full cost of a late or unusually strong loadout.
    if(!(Old>0)||!(Sustained>0))return Old;
    const float Frame=92000.f+.72f*Old;
    const float Cap=Frame>Ceiling?Ceiling:Frame;
    const float Goal=Sustained*RatedSeconds<Cap?Sustained*RatedSeconds:Cap;
    return Goal>Old?Goal:Old;
}
// The first Swarm finale brings living escorts. Use the same movement
// challenge, but shorten the duel by a fifth without weakening the base foe.
constexpr float OpeningHull(int Mode,float Old,float Sustained){
    const float Goal=Hull(Old,Sustained);
    return Mode==FluxJourney::Swarm?Old+.80f*(Goal-Old):Goal;
}
constexpr int StartingHand(unsigned Seed,int Family){
    const unsigned H=Seed^(Seed>>15)^unsigned(Family)*2654435761u;
    return ((H^(H>>16))&1u)?1:-1;
}
constexpr int Band(float Fraction){return Fraction>2.f/3.f?0:Fraction>1.f/3.f?1:2;}

// Heat only accumulates during actual exchanges. This keeps a novice's first
// district moving even with body shots, an untrained sidearm or missed flanks.
struct FDrive
{
    bool Enabled=false,Shown=false,Prompted=false;
    int First=1,Round=0,Opened=0,Mask=0;
    float Shift=0.f,Open=0.f,Recent=0.f,Contact=0.f,Stored=0.f;

    constexpr void Begin(unsigned Seed,int Family){
        *this={};
        Enabled=true;First=StartingHand(Seed,Family);
    }
    constexpr int Side()const{return Round==1?-First:First;}
    constexpr bool Spent()const{return (Mask&(1<<Round))!=0;}
    constexpr bool Hot()const{return Contact>=HotAt;}
    constexpr float Power(float Damage,float HullHP,bool PlayerAction){
        if(!Enabled||!(Damage>0.f))return Damage;
        float Result=Open>0.f?Damage*(1.f+.01f*Bonus):Damage;
        // One release per active impact, regardless of pellet count. Pets and
        // status damage can share an opening but cannot maintain it alone.
        if(PlayerAction){
            Recent=AfterHit;
            Result+=Stored*Leak*HullHP;
            Stored=0.f;
        }
        return Result;
    }
    // Displacement is measured in centimetres along camera-right. Holding the
    // stick against a wall cannot charge a flank. The bank survives cover.
    constexpr bool Advance(float Dt,float Fraction,bool Sight,float Displacement){
        if(!Enabled||!(Dt>0.f)||!(Fraction>0.f))return false;
        Shown=Sight;
        if(Open>0.f)Open=Open>Dt?Open-Dt:0.f;
        if(Recent>0.f){
            const float Before=Contact;
            Contact+=Recent<Dt?Recent:Dt;
            if(Hot()){
                Stored+=Contact-(Before>HotAt?Before:HotAt);
                if(Stored>AfterHit)Stored=AfterHit;
            }
            Recent=Recent>Dt?Recent-Dt:0.f;
        }
        const int Next=Band(Fraction);
        if(Next>Round){
            Round=Next;Shift=0.f;Prompted=false;
        }
        if(!Shown||Spent()||Open>0.f||Recent<=0.f)return false;
        const float Forward=Displacement*Side();
        if(!(Forward>0.f)||Forward>Dt*2400.f+3.f)return false;
        Shift+=Forward;
        if(Shift<Travel)return false;
        Shift=Travel;Mask|=1<<Round;Open=Breach;++Opened;
        return true;
    }
};
static_assert(Eligible(1,0,true,false)&&Eligible(1,1,true,false));
static_assert(Eligible(1,2,true,false)&&Eligible(1,FluxJourney::Lifeline,true,false)&&Eligible(1,FluxJourney::Outlands,true,false)&&!Eligible(1,FluxJourney::Count,true,false)&&!Eligible(1,0,true,true)&&!Eligible(2,0,true,false));
// Shipping can contract the frame calculation with fast floating-point math.
// At 100k HP one float ULP is 0.0078125. Check to 0.01 HP in both builds.
constexpr bool MatchesHull(float Actual,float Expected){
    return Actual-Expected>=-.01f && Actual-Expected<=.01f;
}
static_assert(MatchesHull(Hull(6000.f,140.f),29400.f));
static_assert(MatchesHull(Hull(12000.f,5000.f),100640.f));
static_assert(MatchesHull(Hull(20000.f,5000.f),Ceiling));
static_assert(MatchesHull(OpeningHull(FluxJourney::Swarm,6000.f,140.f),24720.f));
static_assert(Hull(120000.f,5000.f)==120000.f && Hull(5000.f,0.f)==5000.f);
}
