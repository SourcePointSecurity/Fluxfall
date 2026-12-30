#pragma once
#include "GlassMarshalRules.h"
#include "WakeEngineRules.h"

// Mid-wave field bosses. They never enter the Warden deck or the chapter
// ledger, consume a second kill, or change the saved district seed.
namespace ConvoyGiants
{
struct FRig;
enum class EKind:int {None,Ferry,Ray,Marshal,Chainwright,Heron};
constexpr bool LastWatch(EKind K){return K==EKind::Chainwright||K==EKind::Heron;}
constexpr EKind Watch(unsigned Seed,int Mode,int Sector)
{
    if(WakeEngines::SlotNo(Mode,Sector)<0)return EKind::None;
    return WakeEngines::FirstCrane(Seed,Mode,Sector)?EKind::Chainwright:EKind::Heron;
}
// The surveyor visits the third regular Expedition district before a Keep.
// This is independent of the two alternating convoy appointments.
constexpr bool Survey(int Mode,int Sector){return Mode==1&&Sector>=3&&Sector%4==3;}
constexpr int Appointment(int Mode,int Sector)
{
    if(Mode!=1&&Mode!=2)return -1;
    if(Sector==2)return 0;
    const int Step=Mode==1?4:3;
    return Sector>=5&&(Sector-5)%Step==0?1+(Sector-5)/Step:-1;
}
constexpr EKind Pick(unsigned Seed,int Mode,int Sector)
{
    const int Visit=Appointment(Mode,Sector);
    if(Visit<0)return EKind::None;
    const unsigned First=Seed^(Seed>>12)^unsigned(Mode);
    return ((First^unsigned(Visit))&1u)==0?EKind::Ferry:EKind::Ray;
}
constexpr bool Slot(int Mode,int Stage,int Issued,int Total)
{
    return ((Mode==1&&Stage==7)||(Mode==2&&Stage==1))&&Issued>=4&&Issued+3<Total;
}
constexpr bool Stock(int Role)
{
    return Role==0||Role==1||Role==2||Role==4||Role==7||Role==9||Role==15||Role==16||Role==18||Role==19;
}
constexpr int Stage(float Fraction){return Fraction>.67f?0:Fraction>.34f?1:2;}
constexpr float Tell(EKind Kind,int StageNo){return (Kind==EKind::Ferry?1.56f:1.47f)-.11f*StageNo;}
constexpr float Rest(EKind Kind,int StageNo){return (Kind==EKind::Ferry?3.21f:2.82f)-.33f*StageNo;}
constexpr float Open(EKind Kind){return LastWatch(Kind)?WakeEngines::OpenTime:Kind==EKind::Marshal?GlassMarshal::Exposure:Kind==EKind::Ferry?1.74f:2.16f;}
constexpr float Reach(EKind Kind){return Kind==EKind::Chainwright?2130.f:Kind==EKind::Heron?2430.f:Kind==EKind::Marshal?2350.f:Kind==EKind::Ferry?1840.f:2180.f;}
constexpr float Pace(EKind Kind){return Kind==EKind::Chainwright?263.f:Kind==EKind::Heron?335.f:Kind==EKind::Marshal?298.f:Kind==EKind::Ferry?275.f:337.f;}
constexpr int Pieces(EKind Kind){return LastWatch(Kind)?WakeEngines::Parts:Kind==EKind::Marshal?GlassMarshal::Parts:Kind==EKind::Ferry?22:20;}
constexpr int Marks=5;
constexpr float Bonus=1.28f;
// Applies BEFORE the ordinary siege multiplier, after the sector modifier.
// Snapshot once at arrival. No owner stat, health gate or outgoing damage
// is adjusted if the player changes weapons half way through a fight.
constexpr float Hull(EKind Kind,float HostMultiplier,float Output,bool Swarm)
{
    if(LastWatch(Kind))return WakeEngines::Weight(Kind==EKind::Chainwright,HostMultiplier,Output,Swarm);
    if(Kind==EKind::Marshal)return GlassMarshal::Weight(HostMultiplier,Output);
    const float Base=(Kind==EKind::Ferry?1720.f:1510.f)*HostMultiplier;
    const float Limit=78000.f+Base*.35f;
    const float Target=Output*(Swarm?32.f:39.f)*(Kind==EKind::Ferry?1.f:.94f);
    const float Desired=Target>Limit?Limit:Target;
    return Desired>Base?Desired:Base;
}
struct FMark
{
    float Along=0,Across=0,Radius=0,Delay=0;
    bool Safe=false;
};
constexpr int Count(int Phase){return 3+Phase;}
constexpr FMark Mark(EKind Kind,int Phase,int Hand,int I)
{
    if(Kind==EKind::Ferry){
        // The tall, notched plate marks the gap in the hammer pattern.
        const float Y[]={0.f,-264.f,264.f,-528.f,528.f};
        const int Safe=2;
        return {0.f,Y[I]*Hand,142.f+Phase*4.f,.81f+float(I)*.18f,I==Safe};
    }
    // Fork starts as a straight line. Higher tiers add offset prongs.
    const float X[]={0.f,-274.f,274.f,-274.f,274.f};
    const float Y[]={0.f,0.f,0.f,270.f,-270.f};
    return {X[I],Y[I]*Hand,131.f+Phase*5.f,.80f+.14f*float(I%3),false};
}
constexpr int Stars(int Mask){return (Mask&1)+((Mask>>1)&1)+((Mask>>2)&1);}
struct FDrive
{
    EKind Kind=EKind::None;
    int Phase=0,WindPhase=0,Hands=1,Strikes=0,Interrupted=0,Mask=0;
    float Pressure=0,Exposed=0,Clock=0;
    bool Live=false;
    constexpr void Advance(float Dt,float HP)
    {
        if(Dt>0.f){
            Clock+=Dt;
            Exposed=Exposed>Dt?Exposed-Dt:0.f;
        }
        const int Next=Stage(HP);
        if(Next>Phase)Phase=Next;
    }
    constexpr void Start()
    {
        Live=true;WindPhase=Phase;Pressure=0.f;
        Hands=-Hands;
    }
    constexpr bool Contact(float Fraction,bool Critical,bool Primed)
    {
        if(!Live||!(Fraction>0))return false;
        Pressure+=Fraction*(Primed?1.65f:1.f);
        if(!Critical&&Pressure<(Kind==EKind::Ferry?.051f:.042f))return false;
        Live=false;Exposed=Open(Kind);Mask|=1<<WindPhase;
        ++Interrupted;
        return true;
    }
    constexpr bool End()
    {
        if(!Live)return false;
        Live=false;++Strikes;
        return true;
    }
};
// A short-lived receipt on FOpeningRanks, reset when the sector is rebuilt.
// A storm grants Alloy + equipped spell study. A ferry teaches the active
// firearm and pays springs. Each interrupted health band counts at most once.
struct FVisit
{
    EKind Kind=EKind::None;
    int Sector=0,Mode=0,Mask=0,Metal=0,XP=0,OtherXP=0;
    int Lane=0,SignedGun=-1;
    bool SpellStudy=false;
    bool Down=false,Settled=false;
    constexpr bool Improved()const{return Kind==EKind::Marshal?(Mask&3)==3:Stars(Mask)>=2;}
    constexpr int Grant()const{
        if(Kind==EKind::Chainwright)return Improved()?68:45;
        if(Kind==EKind::Heron)return Improved()?34:21;
        if(Kind==EKind::Marshal)return Lane==1?(Improved()?27:18):(Improved()?52:34);
        return Kind==EKind::Ferry?(Improved()?22:14):(Improved()?40:25);
    }
    constexpr int Study()const{
        if(Kind==EKind::Chainwright)return Improved()?55:32;
        if(Kind==EKind::Heron)return SpellStudy?(Improved()?165:110):(Improved()?28:16);
        if(Kind==EKind::Marshal)return Lane==1?(Improved()?155:95):(Improved()?245:160);
        return Kind==EKind::Ferry?(Improved()?180:110):(Improved()?120:70);
    }
    constexpr bool Claim(int Here,int Route,bool Cleared,bool Rewardable)
    {
        if(Settled||!Cleared||!Down||Sector!=Here||Mode!=Route||Kind==EKind::None)return false;
        if(LastWatch(Kind)){
            if(WakeEngines::SlotNo(Route,Here)<0)return false;
        }else if(Kind==EKind::Marshal){
            if(!Survey(Route,Here)||(Lane!=1&&Lane!=2))return false;
        }else if(Appointment(Route,Here)<0)return false;
        Settled=true;
        return Rewardable;
    }
};
static_assert(Appointment(1,2)==0&&Appointment(1,13)==3&&Appointment(2,8)==2&&Appointment(0,2)<0);
static_assert(Pick(11,1,2)!=Pick(11,1,5)&&Pick(11,2,2)!=Pick(11,2,5));
}

