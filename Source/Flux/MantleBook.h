#pragma once
#include "AttireRules.h"

// Victory Mantles leave all equipment IDs, prices and bonuses in the standard
// armor catalog. The account of previous victories is the entitlement. No new
// reward cursor, duplicated inventory, random roll or per-look timer.
namespace VictoryMantles
{
constexpr int Styles=5,Locations=14;
constexpr float Window=5.f,RestTime=10.f;
constexpr int Required=3,Advanced=6,AdvanceLevel=4;
constexpr bool Valid(int Id){return Id>0&&Id<=Styles;}
constexpr int Safe(int Id){return Valid(Id)?Id:0;}
enum class EAction:int { Evade,Load,Invoke,Defeat };
enum class EResult:int { Idle,Ready,Spend };
struct FSpec
{
    const char* Name;
    const char* Technique;
    const char* Details;
    const char* Reward;
    const char* Stronger;
    const char* Cue;
    int Wins;
    int Guardian;
    unsigned Paint;
    unsigned Light;
    EAction From,To;
    int Value,Expert;
};
constexpr FSpec Catalog[]={
    {"Original","No technique","Original cuts and free dyes.","No additional trigger.","Set bonuses still apply.","",0,0,
        0x267592,0x7adaca,EAction::Evade,EAction::Evade,0,0},
    {"Ember Crown","Ignition","Hammered vents and a furnace crown.","Recover 3% of max HP.","Recover 5% of max HP.","Finish a reload",1,0,
        0xaf4231,0xffaf5a,EAction::Evade,EAction::Load,3,5},
    {"Hartguard","Green Step","Gilded leaves frame an ivory rack.","Raise shield to 4% of max HP.","Raise shield to 6% of max HP.","Dash",3,1,
        0x167865,0x5fffda,EAction::Invoke,EAction::Evade,4,6},
    {"Tideclaw","Brinewell","Pearl inlays and hinged crab claws.","Recover 6 mana.","Recover 9 mana.","Get a takedown",6,2,
        0xc84937,0xff7057,EAction::Load,EAction::Defeat,6,9},
    {"Rainkite","Slipstream","Silver quills on hinged flight vanes.","Refill 6% of the magazine.","Refill 10% of the magazine.","Cast a spell",10,4,
        0x554db1,0x7ecffa,EAction::Evade,EAction::Invoke,6,10},
    {"Starwarden","Star Clock","Twin orbits turn on a gilded dial.","Cut operator cooldown by 1 s.","Cut operator cooldown by 1.5 s.","Dash",18,7,
        0x193850,0xffe987,EAction::Defeat,EAction::Evade,10,15}
};
static_assert(FluxAttire::Count==320&&FluxAttire::Body==Locations&&sizeof(Catalog)/sizeof(*Catalog)==Styles+1);
constexpr const FSpec& Spec(int Id){return Catalog[Safe(Id)];}
constexpr const char* Verb(EAction Act)
{
    return Act==EAction::Evade?"Dash":Act==EAction::Load?"Finish reload":Act==EAction::Invoke?"Cast spell":"Takedown";
}
constexpr int Cue(int Id,int Bank){return Valid(Id)&&Bank>=0&&Bank<3?1552+Bank*Styles+Id-1:1567;}
constexpr int Marks(int Value)
{
    int N=0;
    for(unsigned Bits=unsigned(Value)&4095u;Bits;Bits&=Bits-1u)++N;
    return N;
}
struct FHistory
{
    int Wardens=0,Guardians=0;
    bool Loan=false;
    constexpr bool Earned(int Id)const
    {
        return Id==0||(Valid(Id)&&(Loan||Wardens>=Spec(Id).Wins||
            (Spec(Id).Guardian!=0&&(Guardians&Spec(Id).Guardian)==Spec(Id).Guardian)));
    }
    constexpr int Allowed(int Id)const{return Earned(Id)?Id:0;}
    constexpr int Count()const
    {
        int N=0;
        for(int I=1;I<=Styles;++I)N+=int(Earned(I));
        return N;
    }
};
constexpr FHistory History(int Wardens,int Mode,int Settled,int Captures,int Seen,bool Loan=false)
{
    // A chart counts only after the boss room settled. Reject damaged or
    // spliced ledgers instead of treating negative values as every win.
    const bool Paid=Mode==1&&Settled>0&&Captures>0&&Captures>=Marks(Seen)&&Seen>0&&Seen<=4095;
    const int Mask=Paid?(int((Seen&15)!=0)+2*int((Seen&240)!=0)+4*int((Seen&3840)!=0)):0;
    return {Wardens>0?Wardens:0,Mask,Loan};
}
template<class P> FHistory Ledger(const P& Player)
{
    const auto& Log=Player.Isles;
    return History(Player.BossKills,Player.JourneyId,Log.PaidWave,Log.Captures,Log.Seen,Player.Bench.Loan);
}
constexpr int NewlyEarned(FHistory Before,FHistory After)
{
    if(Before.Loan||After.Loan)return 0;
    // A third guardian can complete its own entry and Starwarden together.
    int Mask=0;
    for(int I=1;I<=Styles;++I)
        if(!Before.Earned(I)&&After.Earned(I))Mask|=1<<(I-1);
    return Mask;
}
struct FPower
{
    int Worn=0,Trained=0;
    constexpr int Rank()const{return Worn<Required?0:Trained>=Advanced?2:1;}
};
template<class G> FPower WornPower(const G& Gear)
{
    FPower Power;
    for(int I=0;I<Locations;++I){
        const int Id=Gear.At(I);
        if(!FluxAttire::Fits(I,Id))continue;
        ++Power.Worn;
        if(FluxAttire::Level(Gear.Experience(Id))>=AdvanceLevel)++Power.Trained;
    }
    return Power;
}

// Resolve against the live pool instead of the one seen at the opener.
// Reload completion, a class cast or a stronger shield can arrive first.
template<class F> bool Benefit(F& Field,int Id,int Rank)
{
    if(!Valid(Id)||Rank<1||Rank>2||!Field.P||Field.HP<=0.f)return false;
    const auto& Card=Spec(Id);
    const auto& Player=*Field.P;
    const int Amount=Rank==2?Card.Expert:Card.Value;
    switch(Id){
    case 1:{
        const float Cap=Player.MaxHP();
        if(Field.HP>=Cap)return false;
        const float Sum=Field.HP+Cap*Amount*.01f;
        Field.HP=Sum<Cap?Sum:Cap;
        return true;
    }
    case 2:{
        const float Floor=Player.MaxHP()*Amount*.01f;
        if(Field.Shield>=Floor)return false;
        Field.Shield=Floor;
        return true;
    }
    case 3:{
        const float Cap=Field.Magic.MaxMana;
        if(Field.Magic.Mana>=Cap)return false;
        const float Sum=Field.Magic.Mana+float(Amount);
        Field.Magic.Mana=Sum<Cap?Sum:Cap;
        return true;
    }
    case 4:{
        const int Cap=Player.Magazine();
        if(Field.Ammo>=Cap||Field.Reload>0||Field.Swap>0||Field.Ammo<0)return false;
        // Compute the rounded percentage without multiplying a full-width
        // magazine by 100 or overflowing the final addition.
        const int Gain=Cap/100*Amount+((Cap%100)*Amount+50)/100;
        const int Room=Cap-Field.Ammo;
        Field.Ammo+=Gain<1?1:Gain>Room?Room:Gain;
        Field.Mags.Add(Player.Equipped,Field.Ammo);
        return true;
    }
    case 5:{
        if(Field.HeroCD<=0.f)return false;
        const float After=Field.HeroCD-Amount*.1f;
        Field.HeroCD=After>0.f?After:0.f;
        return true;
    }
    default:return false;
    }
}

// One chain per field, shared even when the player changes skins, techniques
// or loadouts. Repeated openers never extend the original five seconds.
struct FLink
{
    int Pending=0;
    float FinishAt=0,ReadyAt=0;
    constexpr void Cancel(){Pending=0;FinishAt=0;}
    constexpr bool Live(int Id,float Now)const
    {
        return Valid(Id)&&Id==Pending&&Now>=0.f&&Now<=FinishAt&&Now>=ReadyAt;
    }
    constexpr EResult Step(int Id,EAction Action,int Rank,float Now)
    {
        if(!(Now>=0.f&&Now<1.e8f)||!Valid(Id)||Rank<1||Rank>2||Now<ReadyAt){
            Cancel();return EResult::Idle;
        }
        if(!Live(Id,Now))Cancel();
        if(Pending){
            if(Action!=Spec(Id).To)return EResult::Idle;
            Cancel();return EResult::Spend;
        }
        if(Action!=Spec(Id).From)return EResult::Idle;
        Pending=Id;FinishAt=Now+Window;
        return EResult::Ready;
    }
    constexpr void Paid(float Now){Cancel();ReadyAt=Now+RestTime;}
};
enum class EPart:int { Crown,Starboard,Port,Dial };
constexpr int Fitting(EPart Part)
{
    return Part==EPart::Crown?0:Part==EPart::Dial?8:5;
}
constexpr const char* Mesh(EPart Part)
{
    return Part==EPart::Crown?"crown":Part==EPart::Dial?"dial":"fin";
}
constexpr bool Coated(int Id,int Slot){return Valid(Id)&&Slot>=0&&Slot<Locations;}
}
