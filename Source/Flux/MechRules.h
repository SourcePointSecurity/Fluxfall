#pragma once
#include "FieldMotion.h"
#include "Tactics.h"

// No engine state. This table is also compiled by the portable pose study.
namespace Mech
{
enum EFrame:int { Rasp=1,Grave,Wing,Sun,Headsman,Last=Headsman };
enum ECue:int { Arrival,Prime,Release,Super,Sever,Wreck };
inline constexpr int Parts=24,Contacts=24,FirstSound=1680,Stages=3;
inline constexpr bool Valid(int K){return K>=Rasp&&K<=Last;}
inline constexpr bool Air(int K){return K==Wing||K==Sun;}
inline constexpr bool Heavy(int K){return K==Grave||K==Headsman;}
inline constexpr int Sound(int K,int Event)
{
    return Valid(K)&&Event>=Arrival&&Event<=Wreck?FirstSound+6*(K-1)+Event:-1;
}
struct FSpec
{
    int Joints;
    float HP,Speed,Reach,High,Altitude,Step;
    FluxTactics::ERole Role;
};
inline constexpr FSpec Models[]={
    {18,88,421,709,121,0,77,FluxTactics::ERole::Lancer},
    {22,246,219,2160,283,0,121,FluxTactics::ERole::Artillery},
    {16,115,412,1840,175,165,171,FluxTactics::ERole::Skirmisher},
    {18,163,287,1570,193,84,163,FluxTactics::ERole::Gunner},
    {22,231,318,378,266,0,103,FluxTactics::ERole::Brawler}
};
inline constexpr const FSpec& Spec(int K){return Models[Valid(K)?K-1:0];}
inline constexpr FluxTactics::FProfile Profile(int K){return {Spec(K).Reach,Spec(K).Speed,Spec(K).Role};}
struct FAttack
{
    float Wind,Rest,Power,Width;
    int Lanes;
};
inline constexpr FAttack Moves[][Stages]={
    {{.83f,1.82f,12,134,1},{.94f,2.01f,14,157,1},{1.38f,3.25f,17,179,3}},
    {{1.17f,2.61f,16,172,1},{1.27f,2.83f,15,145,2},{1.79f,3.79f,18,137,4}},
    {{.73f,1.59f,10,0,1},{.91f,1.96f,9,93,2},{1.48f,3.14f,10,105,5}},
    {{.96f,2.04f,12,67,1},{1.12f,2.20f,13,79,2},{1.64f,3.51f,16,73,3}},
    {{.87f,1.76f,15,57,1},{1.05f,2.13f,17,31,1},{1.56f,3.05f,21,118,1}}
};
inline constexpr int Beat(int Pattern){return Pattern>=0?Pattern%Stages:0;}
inline constexpr bool Ultimate(int Pattern){return Beat(Pattern)==2;}
inline constexpr FAttack Move(int K,int Pattern){return Moves[Valid(K)?K-1:0][Beat(Pattern)];}
inline constexpr int Required(int K,int Pattern){return Heavy(K)&&Ultimate(Pattern)?2:1;}
inline constexpr int Capacity(int Stage,bool Swarm){return Stage<4?1:Stage>=12&&Swarm?3:2;}
inline constexpr int Unlocked(int Stage){return Stage<2?1:Stage<3?2:Stage<4?3:Stage<5?4:5;}
// Keep the original role, director budget, stock kill, and loot identity.
// Each successful appointment advances one slot in a seeded rotation.
// No draw touches the encounter generator, loot or input sampling.
struct FSeat
{
    int Stage=0,Journey=0,Round=0,Ordinal=0,Spawned=0,Active=0,Current=0;
    unsigned Seed=0,Occupied=0;
    bool Safe=false;
};
inline constexpr int Pick(const FSeat& A)
{
    if(!A.Safe||A.Stage<1||A.Journey<0||A.Journey>2||A.Ordinal<1||
       A.Active>=Capacity(A.Stage,A.Journey==2)||A.Current<0)return 0;
    const auto Roll=LineMotion::Ticket(A.Seed,A.Stage,A.Round,A.Ordinal,37+A.Journey);
    if(A.Spawned==0){
        if(A.Ordinal<2+int(Roll&1u))return 0;
    }else if(Roll%100u>=(A.Journey==2?27u:22u))return 0;
    const int Order[]={Rasp,Wing,Sun,Headsman,Grave};
    const int N=Unlocked(A.Journey==2?A.Stage+1:A.Stage);
    const int Start=int(LineMotion::Mix(A.Seed+43u*unsigned(A.Stage)+109u*unsigned(A.Journey))%unsigned(N));
    for(int Step=0;Step<N;++Step){
        const int K=Order[(Start+A.Spawned+Step)%N];
        if((A.Occupied&(1u<<K))||(A.Current==K&&N>1))continue;
        return K;
    }
    return 0;
}
inline constexpr float Reinforce(int Stage)
{
    return 1.f+.008f*float(Stage<3?0:Stage>22?20:Stage-2);
}
struct FLock
{
    int Kind=0,Pattern=0,Hits=0;
    unsigned Active=0;
    bool Armed=false,Released=false;
    constexpr void Begin(int K,int BeatIndex,unsigned Open)
    {
        Kind=K;Pattern=BeatIndex;Hits=0;Released=false;
        Active=Valid(K)?Open&((1u<<Move(K,BeatIndex).Lanes)-1u):0u;
        Armed=Active!=0u;
    }
    constexpr bool Has(int I)const{return I>=0&&I<5&&(Active&(1u<<I))!=0u;}
    constexpr void Cull(unsigned Open){Active&=Open;}
    constexpr void Cancel(){Active=0;Armed=false;}
    constexpr bool Interrupt(bool Critical,bool Disabled)
    {
        if(!Armed||Released)return false;
        if(!Disabled&&(!Critical||++Hits<Required(Kind,Pattern)))return false;
        Cancel();return true;
    }
    constexpr unsigned Spend(unsigned Visible,bool Alive)
    {
        if(!Armed||Released)return 0;
        const unsigned Result=Alive?(Active&Visible):0u;
        Cancel();Released=true;
        return Result;
    }
};
// Geometry of the fixed tell in the local ground plane. Neither the
// attacker nor a dodging target can retarget an already committed lane.
struct FOffset{float Along=0,Across=0;};
inline constexpr FOffset Aim(int Kind,int Pattern,int Lane)
{
    const int M=Beat(Pattern);
    if(Kind==Grave){
        if(M==2){
            constexpr FOffset Ring[]={{275,0},{0,275},{-275,0},{0,-275}};
            return Lane>=0&&Lane<4?Ring[Lane]:FOffset{};
        }
        if(M==1)return {0,Lane?207.f:-207.f};
    }
    if(Kind==Wing){
        if(M==2)return {0,float(Lane-2)*144.f};
        if(M==1)return {0,Lane?105.f:-105.f};
    }
    if(Kind==Sun){
        if(M==2)return {0,float(Lane-1)*235.f};
        if(M==1)return {0,Lane?147.f:-147.f};
    }
    if(Kind==Rasp&&M==2&&Lane>0)return {-54.f,Lane==1?-228.f:228.f};
    return {};
}
inline constexpr float Clamp(float V,float A,float B){return V<A?A:V>B?B:V;}
inline constexpr bool Cut(float Distance,float Height,float Facing,float Cosine,float Reach)
{
    return Distance>=0.f&&Distance<=Reach&&Height>=-110.f&&Height<=155.f&&
        (Distance<52.f||Facing>=Cosine);
}
static_assert(sizeof(Models)/sizeof(Models[0])==Last&&sizeof(Moves)/sizeof(Moves[0])==Last);
static_assert(Sound(Rasp,Arrival)==1680&&Sound(Headsman,Wreck)==1709);
}
