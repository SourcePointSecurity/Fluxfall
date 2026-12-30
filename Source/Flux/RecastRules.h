#pragma once

// A school earns a single follow-up for each paid cast. No save fields,
// extra input mappings or events from damage, kills or equipment procs.
namespace SpellRecast
{
constexpr int Schools=8;
constexpr int Unlock=2;
constexpr int Mastery=5;
constexpr double Gap=.45;
constexpr double Window=2.50;
constexpr double Tolerance=.00001;
constexpr bool Valid(int Id){return Id>=0&&Id<Schools;}

struct FCard
{
    const char* Name;
    const char* Effect;
    const char* Upgrade;
    const char* Model;
    int Mana;
    int Count,Extra;
    double First,Period,Fade;
    float Power,Hold;
};
inline constexpr FCard Cards[]={
    {"Live Wire","Electrify a lane twice","Third shock","recast_wire",8,2,1,.12,.31,.25,.49f,.17f},
    {"Cinder Wall","Ignite a line across the floor","Two more burns","recast_ember",12,4,2,.14,.45,.36,.20f,0.f},
    {"Cold Front","Freeze foes in a moving fan","Wider fan","recast_frost",10,13,0,.05,.05,.16,1.85f,.94f},
    {"Pounce","Leap to a foe and maul its pack","Second swipe","recast_fang",12,1,1,.44,.24,.37,1.40f,.48f},
    {"Geyser","Stagger a group with two surges","Third surge","recast_fount",10,2,1,.18,.48,.34,.54f,.37f},
    {"Eclipse","Steal shield from nearby foes","Larger orbit","recast_eclipse",8,21,0,.05,.10,.25,.64f,.22f},
    {"Needle Nest","Grow a three-shot turret","Five shots","recast_nest",14,3,2,.26,.49,.39,.42f,.08f},
    {"Sun Mirror","Hurl a piercing sun disk","Return deals damage","recast_mirror",12,24,0,.04,.04,.16,.62f,.12f}
};
static_assert(sizeof(Cards)/sizeof(FCard)==Schools);

struct FMove
{
    int School=-1;
    bool Master=false;
    float Damage=0.f;
    constexpr bool Live()const{return Valid(School)&&Damage>0;}
    constexpr int Mana()const{return Live()?Cards[School].Mana:0;}
    constexpr int Count()const{return Live()?Cards[School].Count+(Master?Cards[School].Extra:0):0;}
    constexpr double At(int Beat)const{return Live()?Cards[School].First+Beat*Cards[School].Period:0.;}
    constexpr double Life()const{return Live()?At(Count()-1)+Cards[School].Fade:0.;}
    constexpr float Amount(bool Boss)const{return Live()?Damage*Cards[School].Power*(Boss?.66f:1.f):0.f;}
    constexpr double Orbit()const{return Master?565.:395.;}
    constexpr double Width()const{return Master?680.:420.;}
};

struct FOffer
{
    FMove Move;
    int Hero=-1;
    double Remaining=0.;
    constexpr bool Open()const{return Move.Live()&&Remaining>0.;}
    constexpr bool Matches(int School,int Who)const{return Open()&&Move.School==School&&Hero==Who;}
    constexpr bool Ready()const{return Open()&&Remaining<=Window+Tolerance;}
    constexpr void Clear(){*this={};}
    constexpr void Arm(int School,int MK,int Who,float Damage)
    {
        Clear();
        if(!Valid(School)||MK<Unlock||Who<0||!(Damage>0))return;
        Move={School,MK>=Mastery,Damage};
        Hero=Who;
        Remaining=Gap+Window;
    }
    constexpr void Advance(double Dt,int Bound,int Who,float Cooldown)
    {
        if(!Matches(Bound,Who)||!(Cooldown>0)){Clear();return;}
        if(Dt>0.)Remaining-=Dt;
        if(Remaining<=Tolerance)Clear();
    }
    constexpr FMove Spend(int Bound,int Who,float& Mana)
    {
        if(!Matches(Bound,Who)||!Ready()||!(Mana>=Move.Mana()))return {};
        const auto Paid=Move;
        Mana-=Paid.Mana();
        Clear();
        return Paid;
    }
};
}
