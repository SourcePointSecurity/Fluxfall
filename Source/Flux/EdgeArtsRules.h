#pragma once
#include "EdgeLaw.h"
#include <cmath>

// The profile stores one fork bit per row and one opt-out bit. Credits,
// open counter windows and ready timers belong only to the live session.
namespace EdgeArts
{
inline constexpr int Rows=7,Forms=EdgeLaw::Families*2,Full=3;
inline constexpr int Silent=1<<Rows,Mask=Silent-1;
enum ERow:int { Art,Guard,Finish,Tempo,Link,Signature,Apex };
enum class EUse:int { Ordinary,Technique,Counter };
enum class EPattern:int { Fan,Focus,Quake,Chain,Circle,Line,Fork };
inline constexpr int Opens[Rows]={1,2,3,5,7,10,15};
inline constexpr float GuardRecovery=6.f;
inline constexpr int Root(int Row){return Row>=0&&Row<Rows?EdgeLaw::Ranks[Opens[Row]-1]:EdgeLaw::MaxXP+1;}
inline constexpr bool Known(int Row,int XP){return Row>=0&&Row<Rows&&XP>=Root(Row);}
inline constexpr bool Valid(int Code){return Code>=0&&Code<=Mask+Silent;}
inline constexpr int Available(int XP)
{
    int Bits=0;
    for(int I=0;I<Rows;++I)if(Known(I,XP))Bits|=1<<I;
    return Bits;
}
inline constexpr int Repair(int Code,int XP)
{
    return Valid(Code)?Code&(Available(XP)|Silent):0;
}
inline constexpr bool CanUse(int Code,int XP)
{
    return Valid(Code)&&Repair(Code,XP)==Code&&XP>=0&&XP<=EdgeLaw::MaxXP;
}
inline constexpr int Select(int Code,int Row,int Branch,int XP)
{
    if(!Known(Row,XP)||Branch<0||Branch>1||!CanUse(Code,XP))return Code;
    return (Code&~(1<<Row))|(Branch<<Row);
}
inline constexpr bool Enabled(int Code){return Valid(Code)&&(Code&Silent)==0;}
inline constexpr bool Right(int Code,int Row){return Valid(Code)&&Row>=0&&Row<Rows&&(Code&(1<<Row))!=0;}
inline constexpr int Style(int Family,int Code)
{
    return Family>=0&&Family<EdgeLaw::Families&&Valid(Code)?Family*2+int(Right(Code,Art)):-1;
}
inline constexpr bool Form(int Id){return Id>=0&&Id<Forms;}

struct FDesign
{
    const char *Name,*Shape,*Benefit;
    EPattern Pattern;
    int Reach,Degrees,Extra,Targets;
    float Power,Wind,Recovery;
};
// Reach is the extra length of the leading attack. Extra is a jump or
// splash radius, or the width on either side of a projected line.
inline constexpr FDesign Tracks[Forms]={
    {"Wake weave","Sweep a broad fan through the front line.","Each extra target cuts dodge recovery by 0.6 s.",EPattern::Fan,68,92,0,5,1.09f,.88f,4.8f},
    {"Duel point","Thrust at an opponent in a narrow arc.","Gain 32 extra crit points on this strike.",EPattern::Focus,136,28,0,1,1.42f,.76f,4.2f},
    {"Dock quake","Hit the ground to shock foes around your target.","Stagger ordinary enemies for at least 0.95 s.",EPattern::Quake,34,52,310,5,1.21f,1.05f,6.3f},
    {"Rivet press","Bring the maul down on a guarded target.","Deal 30% extra to armor or bosses. Shield 10%.",EPattern::Focus,77,36,0,1,1.44f,.92f,5.7f},
    {"Kite arc","Chain lightning between nearby enemies.","Each jump loses 12% power. No repeated targets.",EPattern::Chain,86,45,360,4,1.21f,.84f,5.8f},
    {"Closed loop","Sweep your baton in a short forward arc.","Recover 16 more mana. Spell timers lose 1.2 s.",EPattern::Fan,72,67,0,2,1.28f,.81f,5.1f},
    {"Turning tide","Hit the front, then sweep all around you.","Heal 2% of max health per extra contact.",EPattern::Circle,62,93,0,6,1.08f,1.01f,6.2f},
    {"Falling blade","Cleave nearby foes in a short, tight arc.","Deal 35% extra below 45% health. Bosses take 9%.",EPattern::Fan,62,40,0,2,1.35f,.96f,5.3f},
    {"Sounding line","Send a narrow thrust through a long lane.","At 3 m or farther, gain 2.2 s of Haste.",EPattern::Line,361,0,82,4,1.22f,.92f,5.4f},
    {"Split horizon","Strike on two prongs, 21 degrees left and right.","Hit both sides to gain a 14% shield.",EPattern::Fork,182,16,0,4,1.24f,.83f,4.6f},
    {"Net cast","Hook foes in a long, wide sweep.","Pin ordinary enemies for at least 1.2 s.",EPattern::Fan,167,78,0,4,1.06f,1.f,6.2f},
    {"Life toll","Slice enemies at close range.","Heal 9%. Overflow becomes a shield.",EPattern::Fan,46,39,0,2,1.26f,.84f,6.f},
    {"Piston break","Punch an enemy at very close range.","Inside 1.7 m, gain 26% damage and ready dodge.",EPattern::Focus,37,41,0,1,1.39f,.76f,4.5f},
    {"Anvil fan","Release a widening blast from your fist.","Gain Haste for 2.6 s. Dodge recovers 1 s sooner.",EPattern::Fan,157,63,0,3,1.19f,.85f,4.8f},
    {"Sun seam","Split a lane through a tight formation.","Stagger ordinary foes. Prime shots +25% for 4 s.",EPattern::Line,347,0,104,4,1.18f,.97f,6.1f},
    {"Daybreak","Carve a close arc through nearby foes.","Prime shots +38% for 5 s and cut reload by 1 s.",EPattern::Fan,75,74,0,3,1.25f,.92f,6.4f},
    {"Sun skip","Send the wheel through a line of enemies.","Strafe to sweep the returning blade through foes.",EPattern::Line,552,0,90,3,1.04f,.86f,5.7f},
    {"High orbit","Cut a circle around your first contact.","Carry the wheel into a group. It pulses at 0.9 s.",EPattern::Circle,142,85,0,5,1.02f,.96f,6.1f},
    {"Cloudcall","Arc to foes within 2.6 m of the last hit.","A bolt strikes the original site after 0.65 s.",EPattern::Chain,165,45,260,4,1.08f,.86f,5.8f},
    {"Storm lamp","Plant a lamp at the first foe and chill a group.","Stay within 3 m for 1.2 s to heal 8% and gain 15 mana.",EPattern::Quake,125,52,245,4,1.04f,1.04f,6.5f},
    {"Shield line","Charge your shield with a broad sweep.","For 2 s, block 60% of one hit. Bosses lose 24%.",EPattern::Fan,108,56,0,3,1.17f,.87f,5.7f},
    {"Belfry","Brace after a focused hit. Gain a 9% shield.","Block 35% of one hit in 2 s to ring a shockwave.",EPattern::Focus,99,32,0,1,1.24f,.94f,6.3f},
    {"Leeward","Crack the lash across the front rank.","Reel ordinary foes up to 1.8 m toward you.",EPattern::Fan,201,52,0,4,1.12f,.91f,5.2f},
    {"Keel arc","Snare a group around the first impact.","A second shock hits the snare after 0.78 s.",EPattern::Quake,142,48,206,4,1.03f,.97f,6.2f},
    {"Wind wall","Throw the fan open through a very broad arc.","Each extra contact cuts hero recovery by 0.45 s.",EPattern::Fan,92,103,0,6,1.06f,.87f,5.4f},
    {"Squall gate","Fan out into two narrow cutting fronts.","Two gusts spread from the first hit and chill foes.",EPattern::Fork,149,16,0,3,1.03f,.84f,5.9f},
    {"Hem strike","Shut both blades on one foe.","Below half health deal +32%, or +8% to a boss.",EPattern::Focus,101,27,0,1,1.44f,.85f,4.8f},
    {"Sail tear","Open a long slit through three opponents.","A pair of blades cross the impact point after 0.4 s.",EPattern::Line,311,0,74,3,1.07f,.91f,5.7f},
    {"Core sample","Pin the drill to a single target.","Armor and bosses take 34% more damage.",EPattern::Focus,178,22,0,1,1.36f,.89f,5.1f},
    {"Keel chase","Drill into a narrow group.","A screw travels 3.7 m beyond the first hit.",EPattern::Fan,98,39,0,3,1.02f,.93f,6.3f},
    {"Dragged moon","Sling the weight behind you after a hit.","Stagger ordinary foes for at least 1.12 s.",EPattern::Circle,49,83,0,5,1.13f,1.02f,6.1f},
    {"Deep mooring","Drive the ball down on a group.","The weight arcs onward and bursts on landing.",EPattern::Quake,86,51,288,4,1.01f,1.06f,6.5f},
    {"Turnstile","Swing a cross guard in a tight arc.","Hit two or more opponents to ready your dodge.",EPattern::Fan,93,81,0,4,1.16f,.83f,4.9f},
    {"Slip lock","Hammer a single target with the side handle.","A baton sweeps one orbit around the impact.",EPattern::Focus,69,37,0,1,1.18f,.82f,5.3f},
    {"Reef run","Skip the saw from one opponent to the next.","Each extra hit shortens Heal recovery by 0.75 s.",EPattern::Chain,137,55,244,5,1.15f,.91f,5.4f},
    {"Rasp tide","Bite into a tight forward wedge.","Two saws bow out and return along curved lanes.",EPattern::Fan,78,47,0,3,1.03f,.87f,6.1f},
    {"Three towers","Cast two prongs out beside the central point.","Hit both sides to prime gunfire +27% for 4 s.",EPattern::Fork,303,15,0,5,1.14f,.95f,5.3f},
    {"Breaker crown","Lock the tines on a close group.","Three more tines diverge from the first foe.",EPattern::Fan,121,40,0,3,1.04f,.93f,6.3f},
    {"Black hook","Drive the claw into a single target.","Within 1.7 m, gain 28% damage and 2.2 s of Haste.",EPattern::Focus,58,34,0,1,1.33f,.78f,5.1f},
    {"Shadow pounce","Rake four targets with the open gauntlet.","Mark the first. Keep it in sight for a second bite.",EPattern::Fan,132,62,0,4,1.06f,.85f,5.8f},
    {"Great peal","Ring the bell against a group.","Hit three foes for 15% shield and 2 s off Nova.",EPattern::Quake,111,46,348,5,1.13f,.98f,5.7f},
    {"Echo draught","Pass a spark between nearby targets.","A growing ring shocks each foe it crosses once.",EPattern::Chain,139,43,286,4,1.03f,1.01f,6.5f},
    {"Star fault","Send a spark through a straight fault line.","The leading strike gains 27 crit points.",EPattern::Line,374,0,94,4,1.19f,.97f,5.6f},
    {"Furnace fall","Drive the pick into one armored point.","A falling weight hits the site and staggers foes.",EPattern::Focus,124,35,0,1,1.26f,.99f,6.2f},
    {"Clampdown","Hold a single foe in the jaws.","Pin ordinary foes for 1.42 s. Cut reload by 1.3 s.",EPattern::Focus,103,32,0,1,1.36f,.91f,4.9f},
    {"Pressure vault","Bite a group around a single point.","After 0.72 s the jaws crush anyone still inside.",EPattern::Quake,87,42,207,3,1.02f,.93f,6.1f},
    {"Compass needle","Run a very narrow lane through the front rank.","At 3 m or beyond, prime gunfire +31% for 5 s.",EPattern::Line,404,0,63,3,1.29f,.82f,5.5f},
    {"Cardinal cut","Flick the point through a short formation.","Two timed cuts cross at right angles at the hit.",EPattern::Fan,76,41,0,3,1.05f,.85f,5.9f},
    {"Compression","Drive the piston straight into a single target.","Pin for 1.25 s. A close hit shields 14%.",EPattern::Focus,47,33,0,1,1.33f,.88f,5.3f},
    {"Pile line","Send a shock down a narrow line.","Another wave stuns up to three ordinary foes.",EPattern::Line,237,0,78,3,1.09f,.96f,6.f},
    {"Wide furrow","Scour the entire front rank.","Hit both sides to cut hero recovery by 2.6 s.",EPattern::Fan,94,88,0,5,1.17f,.95f,5.7f},
    {"Drag net","Aim two forks into the far rank.","Three returning lines soak enemies in their wake.",EPattern::Fork,221,23,0,4,1.08f,.98f,6.4f},
    {"Cliff catch","Snag an enemy in the distance.","At 3 m or more, gain 26% damage and ready dodge.",EPattern::Focus,187,21,0,1,1.38f,.79f,5.2f},
    {"Snag line","Slash outward through the lead group.","A second arc swerves back, staggering on contact.",EPattern::Fan,133,55,0,3,1.13f,.89f,5.8f},
    {"High tide","Circle the pack with a rising strike.","Each extra foe cut restores 3 mana.",EPattern::Circle,82,93,0,5,1.12f,.96f,5.6f},
    {"Eclipse","Jump between nearby enemies.","Two moons orbit the first hit and charge foes.",EPattern::Chain,137,45,259,4,1.04f,1.f,6.6f},
    {"Skate cut","Fan blades across the forward arc.","Gain 19 crit points and 1.6 s of Haste.",EPattern::Fan,102,73,0,4,1.23f,.92f,5.f},
    {"Skipping teeth","Rake twin paths from a crouched wind-up.","Three more blades skip ahead in a spreading fan.",EPattern::Fork,109,19,0,3,1.12f,.94f,5.9f},
    {"Reed bed","Cut a broad crescent through the front rank.","Gain 21% damage above 75% health. Heal 6% on a kill.",EPattern::Fan,89,81,0,5,1.14f,.96f,5.9f},
    {"Red moon","Split the ground beneath your target.","Two crescents sweep back, chilling on the return.",EPattern::Quake,125,45,234,4,1.08f,.99f,6.4f}
};
inline constexpr const FDesign& Design(int Id){return Tracks[Form(Id)?Id:0];}

struct FStroke
{
    EUse Use=EUse::Ordinary;
    int Item=-1,Code=0,XP=0;
    bool Paid=false;
    constexpr int Family()const{return EdgeLaw::Family(Item);}
    constexpr int Mode()const{return Style(Family(),Code);}
    constexpr const FDesign& Move()const{return Design(Mode());}
    constexpr bool Live()const{return Use!=EUse::Ordinary&&EdgeLaw::Valid(Item)&&Enabled(Code);}
    constexpr bool Counter()const{return Use==EUse::Counter;}
    constexpr bool Option(int Row,int Side)const{return Known(Row,XP)&&int(Right(Code,Row))==Side;}
    constexpr bool Path(int Side)const{return Option(Signature,Side);}
    constexpr int Price()const{return !Live()?0:Counter()?1:Full;}
    constexpr float Length()const
    {
        if(!Live())return 1.f;
        const float Pace=!Path(0)?1.f:Family()==EdgeLaw::Fist?.84f:Family()==EdgeLaw::Tonfa?.86f:Family()==EdgeLaw::Rotor?.88f:1.f;
        return Move().Wind*Pace*(Counter()?.84f:1.f);
    }
    constexpr float Lockout()const
    {
        if(!Live())return 0.f;
        return Counter()?2.6f:Move().Recovery-(Option(Tempo,1)?1.1f:0.f);
    }
    constexpr int Cap()const
    {
        int N=Move().Targets;
        if(Path(0)&&(Family()==EdgeLaw::Baton||Family()==EdgeLaw::Lash||
                      Family()==EdgeLaw::Auger||Family()==EdgeLaw::Coral||Family()==EdgeLaw::Chime||Family()==EdgeLaw::Harrow))++N;
        if(Path(1)&&Family()==EdgeLaw::Fist)++N;
        if(Option(Apex,0))++N;
        return N<7?N:7;
    }
    constexpr int AddReach()const
    {
        if(!Path(0))return Move().Reach;
        return Move().Reach+(Family()==EdgeLaw::Spear?145:Family()==EdgeLaw::Axe?75:Family()==EdgeLaw::Dawnwheel?105:
                             Family()==EdgeLaw::Gale?85:Family()==EdgeLaw::Trident?112:Family()==EdgeLaw::Vise?67:
                             Family()==EdgeLaw::Gaff?128:Family()==EdgeLaw::Orrery?79:0);
    }
    constexpr int CritBonus()const
    {
        const int Shared=Mode()==1?32:Mode()==42?27:Mode()==56?19:0;
        const int Pick=Path(0)?(Family()==EdgeLaw::Cutlass?19:Family()==EdgeLaw::Shears?16:
                               Family()==EdgeLaw::Starpick?15:Family()==EdgeLaw::Shunt?18:0):Path(1)&&Family()==EdgeLaw::Claw?14:0;
        return Shared+Pick;
    }
    constexpr float FloorStagger()const
    {
        if(!Live())return 0.f;
        if(Family()==EdgeLaw::Hammer&&Path(0))return 1.31f;
        if(Mode()==2)return .95f;
        if(Mode()==10)return 1.2f;
        if(Mode()==14)return .84f;
        if(Mode()==19)return 1.08f;
        if(Mode()==23)return 1.17f;
        if(Mode()==30)return 1.12f;
        if(Mode()==44)return 1.42f;
        if(Mode()==48)return 1.25f;
        if(Family()==EdgeLaw::Claw&&Path(0))return .96f;
        return Counter()?.57f:0.f;
    }
    constexpr bool Wounded(float HP,float Maximum,bool Boss)const
    {
        return Live()&&Known(Finish,XP)&&Maximum>0&&HP>0&&HP<=Maximum*(Boss?.15f:.28f);
    }
    constexpr float Force(int Count,float HP,float Maximum,double Range,bool Protected,bool Boss)const
    {
        if(!Live())return 1.f;
        float K=Move().Power*(Counter()?.91f:1.f);
        if(Move().Pattern==EPattern::Chain)for(int I=0;I<Count;++I)K*=.88f;
        if(Move().Pattern==EPattern::Quake&&Count)K*=.77f;
        if(Mode()==3&&Protected)K*=1.3f;
        if(Mode()==7&&HP<Maximum*.45f)K*=Boss?1.09f:1.35f;
        if(Mode()==12&&Range<170.)K*=1.26f;
        if(Mode()==26&&HP<Maximum*.5f)K*=Boss?1.08f:1.32f;
        if(Mode()==28&&Protected)K*=1.34f;
        if(Mode()==38&&Range<170.)K*=1.28f;
        if(Mode()==52&&Range>=300.)K*=1.26f;
        if(Mode()==58&&HP>Maximum*.75f)K*=1.21f;
        if(Family()==EdgeLaw::Reaper&&Path(0)&&Count>=2)K*=1.24f;
        if(Family()==EdgeLaw::Flail&&Path(0)&&Count>0)K*=1.17f;
        if(Family()==EdgeLaw::Foil&&Path(0)&&Range>=300.)K*=1.2f;
        if(Family()==EdgeLaw::Spear&&Path(1)&&Range>=300.)K*=1.2f;
        if(Count==0&&Option(Apex,1))K*=1.23f;
        if(Wounded(HP,Maximum,Boss))
            K*=Option(Finish,0)?(Boss?1.08f:1.38f):(Boss?1.04f:1.12f);
        // All boss shields, phase floors and encounter logic run downstream.
        return K>(Boss?1.88f:2.35f)?(Boss?1.88f:2.35f):K;
    }
};

struct FShape
{
    EPattern Pattern=EPattern::Fan;
    double Reach=0.,Radius=0.,Cosine=0.,Left=0.,RightEdge=0.;
    int Maximum=1;
    bool Ability=false;
    static FShape Make(const FStroke& Attack,const EdgeLaw::FStats& Stats)
    {
        FShape S;
        S.Ability=Attack.Live();
        S.Reach=Stats.Reach+(S.Ability?Attack.AddReach():0);
        S.Maximum=S.Ability?Attack.Cap():Stats.Targets;
        const auto& D=Attack.Move();
        S.Pattern=S.Ability?D.Pattern:EPattern::Fan;
        const double Extra=S.Ability&&Attack.Option(Apex,0)?9.:0.;
        const double Radians=.017453292519943295;
        S.Cosine=std::cos((S.Ability?D.Degrees+Extra:Stats.Degrees)*Radians);
        S.Left=std::cos(21.*Radians);
        S.RightEdge=std::sin(21.*Radians);
        S.Radius=S.Ability?D.Extra+Extra*(S.Pattern==EPattern::Line?3.:7.):0.;
        return S;
    }
    bool Lead(double Distance,double Dot,double Across,double Size)const
    {
        if(!(Distance>=.01&&Distance<=Reach+Size)||!(Dot>=-1.001&&Dot<=1.001))return false;
        if(Pattern==EPattern::Fork)
            return Dot>=.99026||Dot*Left+std::abs(Across)*RightEdge>=Cosine;
        if(Pattern==EPattern::Line)
            return Dot>0.&&Distance*Distance*(1.-Dot*Dot)<=(Radius+Size*.5)*(Radius+Size*.5);
        return Dot>=Cosine;
    }
    constexpr bool Jumps()const{return Pattern==EPattern::Quake||Pattern==EPattern::Chain;}
    constexpr bool Follow(double Distance,double Size)const
    {
        if(!(Distance>=.01))return false;
        if(Pattern==EPattern::Circle)return Distance<=Reach+Size;
        return Jumps()&&Distance<=Reach+Size+(Pattern==EPattern::Quake?Radius:Radius*2.);
    }
    constexpr bool InJump(double Span2)const{return Jumps()&&Span2>=0.&&Span2<=Radius*Radius;}
};

struct FBank
{
    int Drive=0;
    float Rest=0.f,Cycle=0.f;
    constexpr float Cooling()const{return Cycle>0.f?Rest/Cycle:0.f;}
};
struct FClock
{
    FBank Family[EdgeLaw::Families]{};
    FStroke Swing;
    int RiposteItem=-1,GuardItem=-1;
    float CounterTime=0.f,GuardTime=0.f,GuardLock=0.f;
    constexpr int Drive(int Item)const{return EdgeLaw::Valid(Item)?Family[EdgeLaw::Family(Item)].Drive:0;}
    constexpr float Rest(int Item)const{return EdgeLaw::Valid(Item)?Family[EdgeLaw::Family(Item)].Rest:0.f;}
    constexpr void Cancel()
    {
        Swing={};
        CounterTime=GuardTime=0.f;
        RiposteItem=GuardItem=-1;
    }
    constexpr void Tick(float Dt,int Worn)
    {
        if(Dt==0.f)return;
        if(!(Dt>0.f&&Dt<=1.0f)){Cancel();return;}
        auto Dec=[Dt](float& Value){Value=Value>Dt?Value-Dt:0.f;};
        Dec(CounterTime);Dec(GuardTime);Dec(GuardLock);
        for(auto& Bank:Family)Dec(Bank.Rest);
        if(Swing.Item!=Worn)Cancel();
    }
    constexpr EUse Prompt(int Item,int Code,bool Manual)const
    {
        if(!Manual||!Enabled(Code)||!EdgeLaw::Valid(Item)||Rest(Item)>0.f)return EUse::Ordinary;
        if(CounterTime>0.f&&RiposteItem==Item&&Drive(Item)>0)return EUse::Counter;
        return Drive(Item)>=Full?EUse::Technique:EUse::Ordinary;
    }
    constexpr void Start(int Item,int Code,int XP,bool Manual)
    {
        if(!EdgeLaw::Valid(Item)||!CanUse(Code,XP)||!Enabled(Code)){Cancel();return;}
        Swing={Prompt(Item,Code,Manual),Item,Code,XP,false};
        GuardTime=0.f;GuardItem=-1;
        if(Swing.Live())return;
        // A held repeat never opens an incoming-hit window.
        if(Manual&&Known(Guard,XP)&&GuardLock<=0.f&&Rest(Item)<=0.f)
        {
            GuardTime=Swing.Option(Guard,0)?.17f:.26f;
            GuardItem=Item;
        }
    }
    constexpr float Intercept(int Item,float Power,bool Boss)
    {
        if(!(Power>0.f&&Power<1.e12f)||!EdgeLaw::Valid(Item)||GuardTime<=0.f||GuardLock>0.f||
           GuardItem!=Item||Swing.Item!=Item||Swing.Live()||Rest(Item)>0.f)return Power;
        GuardTime=0.f;
        GuardLock=GuardRecovery;
        RiposteItem=Item;
        CounterTime=Swing.Option(Guard,0)?1.8f:1.45f;
        auto& Bank=Family[EdgeLaw::Family(Item)];
        if(Bank.Drive<Full)++Bank.Drive;
        const float Mitigation=(Swing.Option(Guard,0)?.40f:.22f)*(Boss?.5f:1.f);
        return Power*(1.f-Mitigation);
    }
    constexpr bool Confirm(int Item,bool Heavy)
    {
        if(!EdgeLaw::Valid(Item)||Item!=Swing.Item||Swing.Paid||!Enabled(Swing.Code))return false;
        auto& Bank=Family[EdgeLaw::Family(Item)];
        if(Swing.Live())
        {
            if(Bank.Drive<Swing.Price()||Bank.Rest>0.f)return false;
            Bank.Drive-=Swing.Price();
            Bank.Rest=Bank.Cycle=Swing.Lockout();
            if(Swing.Counter())CounterTime=0.f;
        }
        else
        {
            Bank.Drive+=Heavy&&Swing.Option(Tempo,0)?2:1;
            if(Bank.Drive>Full)Bank.Drive=Full;
        }
        Swing.Paid=true;
        return true;
    }
};
static_assert(EdgeLaw::Families==30&&Forms==60&&Rows<8&&Opens[Apex]<=EdgeLaw::LastRank);
}
