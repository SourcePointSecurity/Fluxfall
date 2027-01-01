#pragma once

#include "Tactics.h"
#include <cstdint>

// Independent of save ordinals. Every species occupies a pre-existing,
// ordinary encounter seat. The mission, boss latch and payout keep that seat.
namespace BreakshoreFauna
{
enum EKind : int { Slipfin=11, Embermoth=12, Rimehorn=13, Forkfin=14 };
constexpr bool Valid(int Id){return Id>=Slipfin&&Id<=Forkfin;}
constexpr bool Flying(int Id){return Id==Slipfin||Id==Embermoth;}
constexpr int Sound(int Id,int Cue){return Valid(Id)&&Cue>=0&&Cue<4?2758+4*(Id-Slipfin)+Cue:-1;}
constexpr float Health(int Id){return Id==Slipfin?86.f:Id==Embermoth?107.f:Id==Rimehorn?166.f:124.f;}
constexpr float Height(int Id){return Id==Slipfin?148.f:Id==Embermoth?158.f:Id==Rimehorn?178.f:142.f;}
constexpr float Altitude(int Id){return Id==Slipfin?91.f:Id==Embermoth?139.f:0.f;}
constexpr float TellTime(int Id,int Beat){
    return Id==Slipfin?(Beat%2?1.04f:.85f):Id==Embermoth?1.18f:
        Id==Rimehorn?(Beat%2?1.17f:1.03f):1.11f;
}
constexpr float RestTime(int Id,int Beat){
    return Id==Slipfin?(Beat%2?2.16f:1.79f):Id==Embermoth?2.97f:
        Id==Rimehorn?2.34f:2.55f;
}
constexpr FluxTactics::FProfile Profile(int Id){
    using namespace FluxTactics;
    if(Id==Slipfin)return {1770.f,415.f,ERole::Skirmisher};
    if(Id==Embermoth)return {2180.f,267.f,ERole::Artillery};
    if(Id==Rimehorn)return {841.f,322.f,ERole::Lancer};
    return {1950.f,311.f,ERole::Gunner};
}

constexpr unsigned Mix(unsigned Key){
    Key^=Key>>16;Key*=0x7feb352du;Key^=Key>>15;Key*=0x846ca68bu;
    return Key^(Key>>16);
}
// Draw a new species after the established opening wildlife formation.
// The early waves stay intact. One of every four later recruits is a
// specialist, with a greater chance of a return visit on the coast.
constexpr int Invite(unsigned Seed,int Stage,int Round,int Ordinal,int Released,int Last,bool Sea){
    if(Stage<3||Ordinal<0||Released<0)return 0;
    const auto Ticket=Mix(Seed+uint32_t(Stage)*0x612a49b5u+uint32_t(Round)*0x39baff15u);
    const unsigned Roll=Mix(Ticket^uint32_t(Ordinal)*0x1bd17babu);
    if(Ordinal>0&&Roll%100u>=(Sea?46u:25u))return 0;
    if(Ordinal==0&&!Sea&&Stage<5)return 0;
    const int Offset=(int(Ticket%4u)+Released%4+int(Roll>>30))%4;
    const int Pick=Slipfin+Offset;
    return Pick==Last?Slipfin+(Offset+1)%4:Pick;
}

// Each attack paints the exact same locked geometry it later releases.
// Side and Forward are offsets from the lock in the attacker's local plane.
enum class EStrike : uint8_t { Shot,Pool,Ram };
struct FStrike
{
    EStrike Type=EStrike::Shot;
    float Forward=0,Side=0,Power=0,Speed=0,Delay=0,Radius=0;
    int Port=0;
};
struct FVolley
{
    int Num=0;
    FStrike Paths[4]{};
    constexpr void Shot(float Side,float Power,float Speed,int Port=0){
        Paths[Num++]={EStrike::Shot,0,Side,Power,Speed,0,0,Port};
    }
    constexpr void Pool(float X,float Y,float Power,float Delay,float Radius){
        Paths[Num++]={EStrike::Pool,X,Y,Power,0,Delay,Radius,0};
    }
};
constexpr FVolley Pattern(int Id,int Beat){
    FVolley V;
    const bool Odd=(Beat&1)!=0;
    if(Id==Slipfin){
        if(Odd){
            V.Shot(-249,8,1230,-1);V.Shot(249,8,1230,1);
            V.Pool(0,0,10,.91f,136);
        }else{
            V.Shot(0,8,1180,-1);V.Shot(0,8,849,1);
        }
    }else if(Id==Embermoth){
        if(Odd){
            V.Pool(0,-255,13,.86f,157);V.Pool(0,255,13,.86f,157);
            V.Pool(-297,0,14,1.34f,164);
        }else{
            V.Pool(-224,0,12,.79f,148);V.Pool(0,0,13,1.03f,163);
            V.Pool(250,0,14,1.28f,164);
        }
    }else if(Id==Rimehorn){
        if(Odd){
            V.Pool(0,0,14,.75f,182);V.Pool(-106,-301,13,1.15f,156);
            V.Pool(-106,301,13,1.15f,156);
        }else V.Paths[V.Num++]={EStrike::Ram,0,0,17,1130,0,123,0};
    }else if(Id==Forkfin){
        if(Odd){
            V.Shot(-313,8,951,-1);V.Shot(-101,8,1122,-1);
            V.Shot(101,8,1122,1);V.Shot(313,8,951,1);
        }else{
            V.Pool(116,-246,12,1.05f,151);V.Pool(116,246,12,1.05f,151);
            V.Shot(0,11,1220);
        }
    }
    return V;
}
static_assert(Pattern(Rimehorn,0).Paths[0].Type==EStrike::Ram);
static_assert(Pattern(Forkfin,1).Num==4&&Sound(Forkfin,3)==2773);
}
