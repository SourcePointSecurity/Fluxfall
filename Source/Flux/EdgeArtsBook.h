#pragma once
#include "EdgeArtsRules.h"

namespace EdgeArts
{
inline constexpr const char* Tier[Rows]={"Technique","Guard","Finisher","Drive","Link","Signature","Mastery"};
struct FNode
{
    const char *Name,*First,*Second;
};
inline constexpr FNode Options[][2]={
    {{"Hard catch","Guard the first 0.17 s of a fresh normal swing.","Block 40%. Counter within 1.8 s for 1 Drive."},
     {"Soft catch","Guard the first 0.26 s of a fresh normal swing.","Block 22%. Counter within 1.45 s for 1 Drive."}},
    {{"Break point","Below 28% health, deal 38% more art damage.","Bosses take 8% more below 15% health."},
     {"Revive","Finish a wounded enemy to heal 9% once.","Bonus damage is 12%, or 4% on a wounded boss."}},
    {{"Momentum","Land a normal heavy strike to bank 2 Drive.","Dodge then strike to build it faster."},
     {"Quick return","Spend 3 Drive to trigger your technique.","Recover 1.1 s faster after a confirmed hit."}},
    {{"Pack bond","Your technique cuts pet recovery by 1.5 s.","It also grants a shield worth 7% of max HP."},
     {"Ley bond","Your technique restores 7 mana.","Each spell timer also loses 0.7 s."}},
    {{"Wide open","Add a target and widen the attack pattern.","Adds 9 degrees or expands a line or jump."},
     {"First light","Deal 23% more art damage to the first target.","No extra targets or coverage."}}
};
inline constexpr FNode Signatures[EdgeLaw::Families][2]={
    {{"Quick silver","Add 19 crit points to the technique.","Combines with Duel point, capped at 95%."},
     {"Draw steel","Prime the equipped gun after an art hits.","Gain at least 20% more shot power for 3 s."}},
    {{"Rivet shock","Stagger ordinary targets for at least 1.31 s.","Bosses retain their normal stagger rules."},
     {"Iron bell","Gain a shield worth 16% of max health.","Keep a stronger existing shield."}},
    {{"Long lead","Reach one extra foe with either baton art.","Kite arc can jump to one more target."},
     {"Transformer","Cut Nova recovery by 2.5 s.","Applies once on contact."}},
    {{"Long handle","Add 0.75 m of reach to both axe arts.","Turning tide also extends behind you."},
     {"Red harvest","A wounded contact restores 8% of max HP.","One payment, even on a full sweep."}},
    {{"Pilot shaft","Add 1.45 m of reach to either thrust.","Aim down a lane before committing."},
     {"Long shot","Beyond 3 m, add 20% art damage.","Pairs with the spear's tip bonus."}},
    {{"Iron vine","Gain a shield worth 13% of max HP.","It works on Net cast and Life toll."},
     {"Soul thread","Cut your hero power cooldown by 2.5 s.","Only a confirmed contact counts."}},
    {{"Snap drive","Shorten technique wind-up and recovery by 16%.","The contact point moves with your glove."},
     {"Double die","Strike one more target with either gauntlet art.","Adds a second victim to Piston break."}},
    {{"Refraction","Prime shots for at least 6 s.","Keep the stronger of your gun bonuses."},
     {"Solar flare","Cut Heal and Nova recovery by 1.7 s.","Applies once on contact."}},
    {{"Outer rim","Add 1.05 m to your first wheel strike.","Reach a back rank or start orbit sooner."},
     {"Slingshot","Gain Haste for 2.3 s on contact.","Dash recovers 1 s sooner. Steer the return."}},
    {{"Rain shadow","Expand the lamp and bolt radius by 0.9 m.","Also expands the healing circle."},
     {"Catalyst","Restore 11 mana when a technique lands.","Reduce both spell timers by 1.1 s."}},
    {{"Keep watch","Extend the block window to 3 s.","One block per confirmed shield art."},
     {"Bell ringer","A block primes gunfire +26% for 4 s.","Swap back to ranged fire after a catch."}},
    {{"Wide trawl","Both techniques hit one extra foe.","Reel in a larger group or widen the snare."},
     {"Bow wave","Strike at 3 m or more to ready your dash.","Reduce Nova recovery by 2 s on the same hit."}},
    {{"Rain sail","Add 0.85 m to the fan's reach.","Squall gate can start farther out."},
     {"Air pocket","Cut both spell timers by 1 s.","Applies once on contact."}},
    {{"Keen hinge","Gain 16 extra crit points on either technique.","Combine with Whetstone for a hard close."},
     {"Quick splice","Restore 9 mana and cut reload by 1.3 s.","The reload must already be in progress."}},
    {{"Pilot bit","Strike one extra foe on the first pass.","Core sample can pin two targets."},
     {"Miner's rest","Heal 5% if a foe is at least 3 m away.","One payout for any number of contacts."}},
    {{"Long chain","Each foe after the first takes 17% more damage.","Applies to the initial sweep or blast."},
     {"Still weight","Receive a 12% shield and 1 s off hero recovery.","Keep the better of two shields."}},
    {{"Spare wheel","Shorten both tonfa techniques by 14%.","Slip lock still completes a full orbit."},
     {"Turn back","Cut hero recovery by 2.1 s.","One payment per attack."}},
    {{"Barbed rim","Strike one extra foe with either saw technique.","Reef run can jump to one more enemy."},
     {"Fresh teeth","Finish a wounded foe to gain 2.4 s of Haste.","Works on a direct hit only."}},
    {{"Long prongs","Add 1.12 m to the initial thrust.","Secondary tines keep their regular length."},
     {"Breakers","Restore 8 mana and cut spell timers by 0.9 s.","Adds to the Ley bond reward."}},
    {{"Pinning grip","Stagger ordinary foes for at least 0.96 s.","Only the first wave can pin."},
     {"Lynx eye","Gain 14 crit points on both techniques.","The mark's second bite cannot crit."}},
    {{"Resonance","Strike one extra foe when the bell sounds.","Turn the last spark into another jump."},
     {"Safe haven","Grant a shield worth at least 12% of max HP.","Great peal can still raise this to 15%."}},
    {{"Bright chip","Gain 15 crit points on either technique.","The final crit chance is capped at 95%."},
     {"Fuse wire","Cut Nova recovery by 2.3 s.","Triggers on a direct hit."}},
    {{"Lever arm","Add 0.67 m to either initial bite.","Reach deeper before the jaws close."},
     {"Open palm","Reduce dodge recovery by 1.2 s.","Restore 6 mana on the same hit."}},
    {{"Far bearing","Deal 20% extra art damage beyond 3 m.","Only the leading thrust or cut gains power."},
     {"Duel oath","On contact, reduce Heal recovery by 1.7 s.","Cut both spell timers by 0.8 s."}},
    {{"Pressure gauge","Gain 18 crit points on either technique.","Standard crit caps apply."},
     {"Steam jacket","Cut hero recovery by 1.9 s on impact.","Gain at least 9% shield on contact."}},
    {{"Long teeth","Catch one more target in either opening sweep.","Drag net still trails three lines."},
     {"Shore leave","Reduce Heal recovery by 0.55 s per foe.","Each target only counts once."}},
    {{"Extension arm","Add 1.28 m of reach to both opening strikes.","The returning arc keeps its original size."},
     {"Rescue line","Restore 7% health on a hit at 3 m or more.","The first sweep counts. Its echo is separate."}},
    {{"Outer orbit","Extend either first hit by 0.79 m.","Eclipse still jumps the original distance."},
     {"Star dial","Cut spell timers by 1.2 s and reload by 0.8 s.","Applies once on contact."}},
    {{"Quick bearing","Shorten the technique swing by 12%.","Recovery starts when the blades connect."},
     {"Slip stream","Hit two targets to ready dodge.","Gain Haste for 2.4 s on the same contact."}},
    {{"Heavy crop","The third and later targets take 24% more.","Apply to either opening strike."},
     {"Second harvest","A takedown primes gunfire by 33% for 4 s.","Return to the gun to use the bonus."}}
};
inline constexpr FNode Node(int Family,int Row,int Side)
{
    if(Family<0||Family>=EdgeLaw::Families||Row<0||Row>=Rows||Side<0||Side>1)
        return {"Unknown","",""};
    if(Row==Art)
    {
        const auto& D=Design(Family*2+Side);
        return {D.Name,D.Shape,D.Benefit};
    }
    if(Row==Signature)return Signatures[Family][Side];
    return Options[Row==Apex?4:Row-1][Side];
}
inline constexpr const char* Guidance(int Row)
{
    switch(Row)
    {
    case Art:return "One charge per landed swing. Hold for normal combos.";
    case Guard:return "Bosses halve the block. Guard recharges in 6 s.";
    case Finish:return "Wounded at 28% health, or 15% for a boss.";
    case Tempo:return "Misses and practice targets never spend Drive.";
    case Link:return "Both spenders activate this link once per attack.";
    case Signature:return "Both techniques in this family use this signature.";
    default:return "Most bonuses stack. Boss and phase limits still apply.";
    }
}

struct FResult
{
    int Count=0,Sides=0;
    bool Wound=false,Takedown=false,Far=false,Near=false;
    constexpr void Record(bool Hurt,bool Dead,double Dist,double Side)
    {
        ++Count;
        Wound|=Hurt;Takedown|=Hurt&&Dead;Far|=Dist>=300.;Near|=Dist<170.;
        if(Side<-.015)Sides|=1;
        if(Side>.015)Sides|=2;
    }
};
struct FPayout
{
    float Heal=0,Shield=0,Dash=0,Haste=0,Pet=0,Mana=0,Spell=0;
    float Nova=0,Medic=0,Hero=0,Prime=0,Seconds=0,Reload=0;
    bool Overflow=false,ReadyDash=false;
};
inline constexpr FPayout Benefits(const FStroke& Move,const FResult& Result)
{
    FPayout Out;
    if(!Move.Live()||!Move.Paid||Result.Count<1||Result.Count>Move.Cap())return Out;
    switch(Move.Mode())
    {
    case 0:Out.Dash=.6f*float(Result.Count-1);break;
    case 3:Out.Shield=.1f;break;
    case 5:Out.Mana=16.f;Out.Spell=1.2f;break;
    case 6:Out.Heal=.02f*float(Result.Count-1);break;
    case 8:if(Result.Far)Out.Haste=2.2f;break;
    case 9:if(Result.Sides==3)Out.Shield=.14f;break;
    case 11:Out.Heal=.09f;Out.Overflow=true;break;
    case 12:Out.ReadyDash=Result.Near;break;
    case 13:Out.Haste=2.6f;Out.Dash=1.f;break;
    case 14:Out.Prime=.25f;Out.Seconds=4.f;break;
    case 15:Out.Prime=.38f;Out.Seconds=5.f;Out.Reload=1.f;break;
    case 21:Out.Shield=.09f;break;
    case 24:Out.Hero=.45f*float(Result.Count-1);break;
    case 32:Out.ReadyDash=Result.Count>=2;break;
    case 34:Out.Medic=.75f*float(Result.Count-1);break;
    case 36:if(Result.Sides==3){Out.Prime=.27f;Out.Seconds=4.f;}break;
    case 38:if(Result.Near)Out.Haste=2.2f;break;
    case 40:if(Result.Count>=3){Out.Shield=.15f;Out.Nova=2.f;}break;
    case 44:Out.Reload=1.3f;break;
    case 46:if(Result.Far){Out.Prime=.31f;Out.Seconds=5.f;}break;
    case 48:if(Result.Near)Out.Shield=.14f;break;
    case 50:if(Result.Sides==3)Out.Hero=2.6f;break;
    case 52:Out.ReadyDash=Result.Far;break;
    case 54:Out.Mana=3.f*(Result.Count-1);break;
    case 56:Out.Haste=1.6f;break;
    case 58:if(Result.Takedown)Out.Heal=.06f;break;
    default:break;
    }
    if(Move.Option(Finish,1)&&Result.Takedown)Out.Heal+=.09f;
    if(Move.Option(Link,0))
    {
        Out.Pet=1.5f;
        if(Out.Shield<.07f)Out.Shield=.07f;
    }
    if(Move.Option(Link,1)){Out.Spell+=.7f;Out.Mana+=7.f;}
    if(Move.Path(0))
    {
        if(Move.Family()==EdgeLaw::Sickle)Out.Shield=.13f;
        if(Move.Family()==EdgeLaw::Greatsword)Out.Seconds=6.f;
    }
    if(Move.Path(1))
    {
        switch(Move.Family())
        {
        case EdgeLaw::Cutlass:Out.Prime=.2f;Out.Seconds=3.f;break;
        case EdgeLaw::Hammer:Out.Shield=.16f;break;
        case EdgeLaw::Baton:Out.Nova=2.5f;break;
        case EdgeLaw::Axe:if(Result.Wound)Out.Heal+=.08f;break;
        case EdgeLaw::Sickle:Out.Hero=2.5f;break;
        case EdgeLaw::Greatsword:Out.Medic=Out.Nova=1.7f;break;
        case EdgeLaw::Dawnwheel:Out.Haste=2.3f;Out.Dash=1.f;break;
        case EdgeLaw::Censer:Out.Mana+=11.f;Out.Spell+=1.1f;break;
        case EdgeLaw::Lash:if(Result.Far){Out.ReadyDash=true;Out.Nova=2.f;}break;
        case EdgeLaw::Gale:Out.Spell+=1.f;break;
        case EdgeLaw::Shears:Out.Mana+=9.f;Out.Reload=1.3f;break;
        case EdgeLaw::Auger:if(Result.Far)Out.Heal+=.05f;break;
        case EdgeLaw::Flail:Out.Shield=.12f;Out.Hero=1.f;break;
        case EdgeLaw::Tonfa:Out.Hero=2.1f;break;
        case EdgeLaw::Coral:if(Result.Takedown)Out.Haste=2.4f;break;
        case EdgeLaw::Trident:Out.Mana+=8.f;Out.Spell+=.9f;break;
        case EdgeLaw::Chime:if(Out.Shield<.12f)Out.Shield=.12f;break;
        case EdgeLaw::Starpick:Out.Nova=2.3f;break;
        case EdgeLaw::Vise:Out.Dash=1.2f;Out.Mana+=6.f;break;
        case EdgeLaw::Foil:Out.Medic=1.7f;Out.Spell+=.8f;break;
        case EdgeLaw::Shunt:Out.Hero=1.9f;if(Out.Shield<.09f)Out.Shield=.09f;break;
        case EdgeLaw::Harrow:Out.Medic=.55f*Result.Count;break;
        case EdgeLaw::Gaff:if(Result.Far)Out.Heal+=.07f;break;
        case EdgeLaw::Orrery:Out.Spell+=1.2f;Out.Reload=.8f;break;
        case EdgeLaw::Rotor:if(Result.Count>=2){Out.ReadyDash=true;Out.Haste=2.4f;}break;
        case EdgeLaw::Reaper:if(Result.Takedown){Out.Prime=.33f;Out.Seconds=4.f;}break;
        default:break;
        }
    }
    if(Out.Heal>.20f)Out.Heal=.20f;
    return Out;
}
}
