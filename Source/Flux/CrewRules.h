#pragma once
#include "OperatorRules.h"

// This is the portable part of the progression and activation snapshot.
// Save layout: 6 rank slots + 3 independent paired choices per operator.
namespace Crew
{
    constexpr int Count=60, Nodes=6, Rows=3, RankSlots=Count*Nodes, ChoiceSlots=Count*Rows;
    constexpr int Tern=8, Briar=9, Lyra=10, Beryl=11, Echo=12, Ferris=13, Kora=14, Vale=15, Juno=16, Cairn=17, Rill=18, Orris=19, Suri=20, Kest=21;
    constexpr int Ziva=22, Garr=23, Ione=24, Hexa=25, Omar=26, Seya=27, Nox=28, Tycho=29, Oona=30, Brax=31, Tala=32, Orin=33, Vexa=34, Ulix=35, Zeno=36, Amra=37, Ivo=38, Reko=39, Opia=40, Wren=41, Neve=42, Doro=43, Suko=44, Jada=45, Voss=46, Myra=47;
    constexpr int Aris=48, Beck=49, Ceto=50, Dian=51, Enzo=52, Faye=53, Goro=54, Hali=55, Ivar=56, Lumi=57, Pax=58, Yara=59;
    static_assert(OperatorRules::Last+1==Count&&OperatorRules::First==Kest+1);
    constexpr float SightGrace=1.5f;
    constexpr bool Valid(int H){return H>=0 && H<Count;}
    constexpr bool NodeValid(int Node){return Node>=0 && Node<Nodes;}
    constexpr int Bound(int V,int A,int B){return V<A?A:V>B?B:V;}
    constexpr int Budget(int Shards){return 1+Bound(Shards,0,8);}
    constexpr int Requires(int Row){return Row>=0 && Row<Rows?3*(Row+1):2147483647;}
    constexpr int ChoiceValue(int Shards,int Row,int Value)
    {
        return Row>=0 && Row<Rows && Shards>=Requires(Row) && (Value==1 || Value==2)?Value:0;
    }
    // Repeated free Heals cannot bank unlimited shield behind cover.
    // Preserve any stronger existing source, just like ArcFlight::ShieldGrant.
    constexpr float MossBarrier(float Shield,float MaxHP,int Rank)
    {
        const float Limit=MaxHP*.5f;
        const float Raised=Shield+10.f*Bound(Rank,0,2);
        return Limit<=Shield?Shield:Raised<Limit?Raised:Limit;
    }
    constexpr float CooldownFromRank(int R){return 22.f-2.f*Bound(R,0,2);}
    constexpr float Retimed(float Remaining,float OldPeriod,float NewPeriod)
    {
        if(!(Remaining>0) || !(NewPeriod>0))return 0;
        if(!(OldPeriod>0) || Remaining>=OldPeriod)return NewPeriod;
        return Remaining/OldPeriod*NewPeriod;
    }
    struct FCast
    {
        int Hero=-1, Mode=0, Resource=0, Stance=0, Ranks[6]={};
        float Cooldown=22, Duration=0, ShotInterval=.78f, Radius=1, Hit=1;
        float Regen=.085f, Dash=0, Mark=0, Range=0, Interval=0;
        float Lift=0, Control=0, Stun=0, Mag=0, Shield=0, Mana=0;
        int Targets=0, Shots=0, Capacity=0;
        float Stamp=-1;
        // Damage per visible impact. Shots is the number per distinct mark.
        float LoomDamage(int Level) const
        {
            return Hero==Lyra?(90.f+4.3f*Bound(Level,1,100000000))*Hit:0.f;
        }
        // Damage per enemy on release, after clipping the number of catches.
        float BellDamage(int Level,int Catches) const
        {
            return Hero==Beryl && Mode!=1?(36.f+1.75f*Bound(Level,1,100000000))*Hit*Bound(Catches,0,Capacity):0.f;
        }
        // Add this amount once. Never trim a stronger existing shield.
        float BellShield(int Catches,float MaxHP,float ExistingShield) const
        {
            if(Hero!=Beryl || Mode!=1 || MaxHP<=0 || Catches<=0)return 0;
            const float Space=.40f*MaxHP-(ExistingShield>0?ExistingShield:0.f);
            const float Amount=MaxHP*Shield*Bound(Catches,0,Capacity);
            return Space<=0?0:Space<Amount?Space:Amount;
        }
        float TraceDamage(int Level) const
        {
            return Hero==Echo?(56.f+2.8f*Bound(Level,1,100000000))*Hit:0.f;
        }
        float SawDamage(int Level) const
        {
            return Hero==Ferris?(80.f+4.f*Bound(Level,1,100000000))*Hit:0.f;
        }
        // One strike after guard. A precision catch is only possible with at least one bolt.
        float SunDamage(int Level,int Charges,bool Perfect) const
        {
            if(Hero!=Kora)return 0.f;
            const int Counted=Bound(Charges,0,Capacity);
            const float Mult=1.f+.48f*Counted+(Counted&&Perfect?.42f:0.f);
            const float Style=Mode==2?.68f:Mode==1&&Counted?1.70f:1.f;
            return (75.f+3.75f*Bound(Level,1,100000000))*Hit*Mult*Style;
        }
        float StoneDamage(int Level) const
        {
            return Hero==Vale?(31.f+1.55f*Bound(Level,1,100000000))*Hit:0.f;
        }
        float DiscDamage(int Level,int Edge=0) const
        {
            return Hero==Juno?(74.f+3.7f*Bound(Level,1,100000000))*Hit*(1.f+Mark*Bound(Edge,0,Capacity)):0.f;
        }
        float MortarDamage(int Level) const
        {
            return Hero==Cairn?(53.f+2.65f*Bound(Level,1,100000000))*Hit:0.f;
        }
        float FoxDamage(int Level,int Diversions) const
        {
            return Hero==Rill?(90.f+4.5f*Bound(Level,1,100000000))*Hit*(1.f+.08f*Bound(Diversions,0,Capacity)):0.f;
        }
        float PealDamage(int Level,int Scores) const
        {
            return Hero==Orris?(45.f+2.25f*Bound(Level,1,100000000))*Hit*(1+Bound(Scores,0,Shots)):0.f;
        }
        // One optical or pressure impulse per eligible release. Scales like the existing operator weapons.
        float RayDamage(int Level,bool Charged) const
        {
            return Hero==Suri?(27.f+1.35f*Bound(Level,1,100000000))*Hit*(Charged?1.4f:1.f):0.f;
        }
        float JetDamage(int Level) const
        {
            return Hero==Kest?(36.f+1.8f*Bound(Level,1,100000000))*Hit:0.f;
        }
        int Rank(int Index) const {return NodeValid(Index)?Ranks[Index]:0;}
        int Pulses() const {return OperatorRules::Valid(Hero)?Shots:Hero==Briar && Interval>0?int(Duration/Interval):0;}
        int PulsesDue(float Elapsed) const
        {
            if(OperatorRules::Valid(Hero))return OperatorRules::Due(*this,Elapsed);
            if(Hero!=Briar || !(Elapsed>0) || !(Interval>0))return 0;
            return Elapsed>=Duration?Pulses():Bound(int((Elapsed+.0001f)/Interval),0,Pulses());
        }
    };
    inline FCast Snapshot(int H,const int* R,const int* Choices,int Shards)
    {
        FCast S;
        if(!Valid(H))return S;
        S.Hero=H;
        for(int I=0;I<Nodes;++I)S.Ranks[I]=R?Bound(R[I],0,2):0;
        S.Cooldown=CooldownFromRank(S.Rank(0));
        S.Resource=ChoiceValue(Shards,0,Choices?Choices[0]:0);
        S.Stance=ChoiceValue(Shards,1,Choices?Choices[1]:0);
        S.Mode=ChoiceValue(Shards,2,Choices?Choices[2]:0);
        if(OperatorRules::Valid(H)){OperatorRules::Tune(S);return S;}
        const bool A=S.Mode==1,B=S.Mode==2;
        switch(H)
        {
            case 0:
                S.Duration=6.f+S.Rank(4)+(A?-2.f:B?2.f:0.f);
                S.ShotInterval=A?.66f:B?.90f:.78f;
                break;
            case 1:
                S.Duration=7.f+S.Rank(4);
                S.Shield=A?.32f+.02f*S.Rank(2):0.f;
                S.Regen=A?.035f:B?.11f+.005f*S.Rank(2):.085f;
                break;
            case 2:
                S.Radius=A?.75f:B?1.28f:1.f;
                S.Hit=A?1.30f:B?.65f:1.f;
                break;
            case 3:
                S.Duration=7.f+S.Rank(4)+(A?-2.f:B?2.f:0.f);
                S.Hit=A?1.25f:B?.80f:1.f;
                break;
            case 4:
                S.Dash=A?0.f:B?3550.f:2840.f;
                S.Mark=(A?8.f:B?3.f:5.f)+S.Rank(1);
                break;
            case 5:
                S.Duration=8.f+S.Rank(3);
                S.Range=2200.f+400.f*S.Rank(5)+(A?-600.f:B?800.f:0.f);
                S.Interval=.56f*(1-.12f*S.Rank(1))*(A?.8f:B?1.2f:1.f);
                break;
            case 6:
                S.Duration=7.f+S.Rank(4);
                S.Radius=A?.75f:B?1.30f:1.f;
                S.Hit=A?1.50f:B?.65f:1.f;
                break;
            case 7:
                S.Duration=5.f+S.Rank(4);
                S.Radius=A?.70f:B?1.25f:1.f;
                S.Hit=A?1.40f:B?.70f:1.f;
                break;
            case Tern:
                S.Lift=740.f+55.f*S.Rank(1);
                S.Dash=(880.f+95.f*S.Rank(2))*(B?.75f:1.f);
                S.Control=.62f+.09f*S.Rank(3);
                S.Radius=(440.f+70.f*S.Rank(4))*(B?1.25f:1.f);
                S.Stun=(.55f+.15f*S.Rank(5))*(A?0.f:B?2.f:1.f);
                S.Mag=A?.30f+.05f*S.Rank(4):0.f;
                S.Mana=A?10.f+2.f*S.Rank(5):0.f;
                break;
            case Briar:
                S.Range=1000.f+200.f*S.Rank(1);
                S.Radius=540.f+80.f*S.Rank(2);
                S.Duration=8.f+S.Rank(4);
                S.Interval=2.f;
                S.Shield=A?.09f+.02f*S.Rank(3)+.005f*S.Rank(5):B?0.f:.045f+.01f*S.Rank(3);
                S.Mana=A?0.f:6.f+2.f*S.Rank(5);
                S.Stun=B?.45f+.05f*S.Rank(3):0.f;
                break;
            case Lyra:
                S.Range=3400.f+500.f*S.Rank(1);
                S.Hit=(1.f+.18f*S.Rank(2))*(A?.90f:B?.60f:1.f);
                S.Targets=A?1:(B?7:4)+S.Rank(3);
                S.Shots=A?3+S.Rank(3):1;
                S.Duration=6.f+.5f*S.Rank(4);
                S.Stun=(.35f+.15f*S.Rank(5))*(B?2.f:1.f);
                break;
            case Echo:
                S.Range=2600.f+400.f*S.Rank(1);
                S.Hit=(1.f+.15f*S.Rank(2))*(A?1.45f:B?.65f:1.f);
                S.Shots=(A?3:B?7:5)+S.Rank(3);
                S.Duration=A?2.6f:B?5.4f:4.f;
                S.Interval=A?.44f:.47f;
                S.Stun=(.15f+.08f*S.Rank(4))*(B?2.f:1.f);
                S.Shield=.03f+.02f*S.Rank(5);
                break;
            case Ferris:
                S.Range=2300.f+350.f*S.Rank(1);
                S.Hit=(1.f+.17f*S.Rank(2))*(A?1.4f:B?.75f:1.f);
                S.Targets=(A?2:B?6:4)+S.Rank(3);
                S.Radius=1100.f+200.f*S.Rank(4);
                S.Stun=(.32f+.11f*S.Rank(5))*(B?1.7f:1.f);
                S.Shield=A?.13f:0.f;
                S.Duration=5.6f;
                break;
            case Kora:
                S.Range=1080.f+180.f*S.Rank(1);
                S.Hit=1.f+.15f*S.Rank(2);
                S.Mark=.31f+.09f*S.Rank(3);
                S.Duration=(A?.82f:B?2.4f:1.8f)+.12f*S.Rank(4);
                S.Stun=.32f+.12f*S.Rank(5);
                S.Targets=A?1:B?8:5;
                S.Capacity=A?1:B?5:3;
                S.Radius=A?30.f:B?81.f:56.f;
                break;
            case Vale:
                S.Range=1350.f+200.f*S.Rank(1);
                S.Hit=(1.f+.15f*S.Rank(2))*(A?.7f:B?1.05f:1.f);
                S.Radius=(A?275.f:B?145.f:190.f)+30.f*S.Rank(3);
                S.Duration=A?7.2f:B?3.6f:5.6f;
                S.Interval=B?.45f:.8f;
                S.Shots=A?9:B?8:7;
                S.Targets=3+S.Rank(4);
                S.Shield=B?0.f:.10f+.025f*S.Rank(5);
                S.Mana=B?20.f+5.f*S.Rank(5):0.f;
                S.Stun=.12f;
                break;
            case Juno:
                S.Range=1800.f+300.f*S.Rank(1);
                S.Hit=(1.f+.14f*S.Rank(2))*(A?1.40f:B?.70f:1.f);
                S.Radius=(A?90.f:B?235.f:135.f)+22.f*S.Rank(3);
                S.Capacity=3+S.Rank(4);
                S.Mark=.12f+.04f*S.Rank(5);
                S.Duration=1.60f;
                S.Targets=A?1:B?6:3;
                break;
            case Suri:
                S.Range=2300.f+300.f*S.Rank(1);
                S.Hit=(1.f+.14f*S.Rank(2))*(A?1.20f:B?.70f:1.f);
                S.Interval=.88f-.08f*S.Rank(3);
                S.Duration=6.f+.8f*S.Rank(4);
                S.Capacity=2+S.Rank(5); // Bright rays per spell
                S.Radius=600.f;
                S.Targets=B?2:1;
                break;
            case Kest:
                S.Range=(A?800.f:1100.f)+150.f*S.Rank(1);
                S.Hit=(1.f+.14f*S.Rank(2))*(A?1.35f:B?.70f:1.f);
                S.Dash=800.f-100.f*S.Rank(3); // Planar distance for one pressure charge
                S.Duration=6.2f+.9f*S.Rank(4);
                S.Radius=38.f+4.f*S.Rank(5);
                S.Interval=.80f;
                S.Targets=A?2:3;
                S.Shield=B?.03f:0.f;
                break;
            case Rill:
                S.Range=1600.f+300.f*S.Rank(1);
                S.Hit=(1.f+.16f*S.Rank(2))*(A?1.35f:B?.5f:1.f);
                S.Capacity=4+S.Rank(3);
                S.Duration=5.4f+.6f*S.Rank(4)-(A?1.f:0.f);
                S.Radius=500.f+60.f*S.Rank(5);
                S.Targets=6;
                S.Shield=B?.14f:0.f;
                S.Mana=B?3.f:0.f;
                break;
            case Orris:
                S.Range=2100.f+200.f*S.Rank(1);
                S.Hit=(1.f+.15f*S.Rank(2))*(A?1.6f+.10f*S.Rank(5):B?.65f:1.f);
                S.Mark=(A?.18f:.26f)+.045f*S.Rank(3);
                S.Shots=4+S.Rank(4);
                S.Targets=A?1:(B?4:2)+S.Rank(5);
                S.Interval=1.4f;
                S.Duration=S.Shots*S.Interval+.9f;
                S.Radius=35.f;
                break;
            case Cairn:
                S.Range=2350.f+300.f*S.Rank(1);
                S.Hit=(1.f+.13f*S.Rank(2))*(A?1.15f:B?.70f:1.f);
                S.Radius=(A?225.f:B?410.f:300.f)+40.f*S.Rank(3);
                S.Shots=3+S.Rank(4);
                S.Interval=1.55f;
                S.Duration=1.6f*(S.Shots+1);
                S.Targets=A?3:B?6:4;
                S.Mark=B?0.f:2.f+.45f*S.Rank(5);
                S.Control=A?.24f:B?0.f:.12f;
                S.Capacity=A?2:B?0:1;
                S.Stun=B?.8f+.15f*S.Rank(5):0.f;
                break;
            case Beryl:
                S.Radius=260.f+45.f*S.Rank(1);
                S.Range=950.f+100.f*S.Rank(1);
                S.Hit=A?0.f:(1.f+.18f*S.Rank(2))*(B?1.4f:1.f);
                S.Shield=A?.035f+.0075f*S.Rank(2):0.f;
                S.Capacity=5+2*S.Rank(3)+(B?3:0);
                S.Duration=6.f+S.Rank(4);
                S.Stun=.6f+.2f*S.Rank(5);
                break;
        }
        return S;
    }

    struct FUtility
    {
        float Mana=0, Recovery=0, DashReduction=0, Shield=0;
    };
    inline FUtility Utility(const FCast& S,float Speed,float ExistingShield,float MaxHP)
    {
        FUtility U;
        if(!Valid(S.Hero))return U;
        if(S.Resource==1)U.Mana=15.f;
        if(S.Resource==2)U.Recovery=1.5f;
        if(S.Stance==1 && Speed>=300)U.DashReduction=2.f;
        if(S.Stance==2 && Speed<40 && MaxHP>0)
        {
            const float Space=.25f*MaxHP-ExistingShield;
            U.Shield=Space<=0?0:Space<.07f*MaxHP?Space:.07f*MaxHP;
        }
        return U;
    }
}
