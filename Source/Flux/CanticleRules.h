#pragma once

// A paid school cast, a successful operator activation, then the OTHER school.
// Keep the gesture independent of hit procs, animation callbacks and save data.
namespace Canticles
{
constexpr int Schools=8;
constexpr double Window=6.;
constexpr double Epsilon=0.00001;
constexpr bool School(int Id){return Id>=0&&Id<Schools;}
constexpr bool Pair(int A,int B){return School(A)&&School(B)&&A!=B;}

struct FCard
{
    const char* Name;
    const char* Effect;
    const char* Lead;
    const char* Mastery;
    float Power;
    double First,Interval;
    int Count,Extra;
    double Linger;
};
inline constexpr FCard Cards[]={
    {"Bellstorm","Arc to 4 different foes","Stagger regular foes","Chain to 6 foes",.84f,.10,.095,4,2,.28},
    {"Iron Comet","Call a delayed meteor","18% more damage","Two side impacts",1.25f,.66,.17,1,2,.35},
    {"Winter Crown","Freeze a ring twice","Shield for 10% HP","A third freeze",1.10f,.18,.79,2,1,.34},
    {"Starling","Summon a three-shot hawk","Heal 6% HP on hit","Hawk fires 5 shots",.87f,.31,.61,3,2,.43},
    {"Twin Tide","Sweep inward from both sides","Restore 12 mana on hit","Surge at the center",.90f,.08,.055,15,1,.27},
    {"Moon Mirror","Shield and return 3 bolts","Power cooldown -2s","Return up to 5 bolts",.87f,.00,.05,71,0,.18},
    {"Briar Choir","Snare foes entering the grove","Stop 2 nearby bolts","Burst when traps close",.94f,.13,.10,29,1,.39},
    {"Noon Lance","Pierce foes along your aim","30% more vs bosses","Split into 3 rays",1.26f,.13,.085,1,2,.26}
};
static_assert(sizeof(Cards)/sizeof(FCard)==Schools);
struct FVerse
{
    int Lead=-1,Finish=-1;
    bool Bonus=false,Master=false;
    constexpr bool Live() const {return Pair(Lead,Finish);}
    constexpr int Count() const {return Live()?Cards[Finish].Count+(Master?Cards[Finish].Extra:0):0;}
    constexpr double At(int Step) const {return Live()?Cards[Finish].First+Step*Cards[Finish].Interval:0.;}
    constexpr double Life() const {return Live()?At(Count()-1)+Cards[Finish].Linger:0.;}
    constexpr int Mirrors() const {return Finish==5?(Master?5:3):0;}
    constexpr bool From(int SchoolId) const {return Bonus&&Lead==SchoolId;}
    constexpr float Scale(bool Boss) const
    {
        return (From(1)?1.18f:From(7)&&Boss?1.30f:1.f)*(Live()?Cards[Finish].Power:0.f);
    }
};

struct FClock
{
    int Lead=-1,Finish=-1,Hero=-1;
    bool Bonus=false,Ready=false;
    double Left=0.;
    constexpr bool Open() const {return Left>0.&&Pair(Lead,Finish);}
    constexpr void Reset(){*this={};}
    constexpr void Check(int A,int B,int Who)
    {
        if(Hero!=Who||!((A==Lead&&B==Finish)||(A==Finish&&B==Lead)))Reset();
    }
    constexpr void Advance(double Seconds)
    {
        if(!Open()||!(Seconds>0.))return;
        Left-=Seconds;
        if(Left<Epsilon)Reset();
    }
    constexpr bool Power(int A,int B,int Who)
    {
        Check(A,B,Who);
        if(!Open()||Ready)return false;
        Ready=true;Left=Window;
        return true;
    }
    constexpr FVerse Paid(int A,int B,int Who,int Id,int Rank)
    {
        Check(A,B,Who);
        if(!Pair(A,B)||Who<0||(Id!=A&&Id!=B)||Rank<=0)
        {
            Reset();
            return {};
        }
        if(Ready&&Open()&&Id==Finish)
        {
            const FVerse Result{Lead,Finish,Bonus,Rank>=6};
            Reset();
            return Result;
        }
        // Casting the first spell again starts a fresh sequence. The
        // original power cannot prime a second or a different sequence.
        Lead=Id;Finish=Id==A?B:A;Hero=Who;Bonus=Rank>=3;Ready=false;Left=Window;
        return {};
    }
};
}
