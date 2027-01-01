#pragma once
#include "BreakshoreRules.h"

namespace Vanguard
{
enum ETrade:int { None=0,Loom=1,Kilnback=2,Haven=3,Zenith=4 };
constexpr bool Valid(int K){return K>=1&&K<=4;}
constexpr int Host(int K){return K==Loom?1:K==Kilnback?2:K==Haven?10:8;}
constexpr float Health(int K){return K==Loom?232.f:K==Kilnback?300.f:K==Haven?214.f:226.f;}
constexpr float Tell(int K){return K==Loom?1.15f:K==Kilnback?1.25f:K==Haven?1.55f:1.2f;}
constexpr float ResetTime(int K){return K==Loom?2.24f:K==Kilnback?2.08f:K==Haven?2.55f:2.3f;}
constexpr float Span=2.6f,Speed=905.f,Dive=.64f;
constexpr double GateWidth=390.,WaveWidth=210.;

// On either side of the moving 3..5 warden slot, never on sector 8.
// Groups begin on wave 6. This keeps the first assignment and its rerolls stable.
inline int Visit(uint32_t Seed,int N)
{
    const int Base=(N/2)*8+(N%2?9:6);
    return Base+int(Whitecap::Mix(Seed^uint32_t(N)*0x9361439du^0xf1573e29u)&1u);
}
inline int Slot(int Wave)
{
    const int Enemies=Wave>=26?60:8+Wave*2;
    const int N=Enemies*3/5;
    return (N-2)%(Wave<9?9:6)==0?N-1:N;
}
// Four district guilds, ordered like the authored map plans. Each four-visit
// batch maximizes local appointments. Unfilled slots get a visiting specialist.
inline constexpr uint8_t Guild[]={
    1,2,3,4,1,4,2,1,4,4,3,2,1,3,1,2,
    3,2,3,3,4,1,4,4,3,2,2,4,1,2,3,1,
    2,1,4,3,1,2,3,4,2,1,3,4,1,3,4,2,
    3,1,2,2,1,3,2,1,2,2,1,4,3,1,3,4,
    2,2,1,3,4,4,3,1,2,2,2,2,4,1,3,4,
    3,1,3,1,3,3,2,2,2,1,2,4,1,3,1,3,1,3,4,4,1,4,4,4,
    1,2,3,4,1,2,3,2,1,2,3,4,3,4,2,1,3,1,4,1,4,3,2,4,
    1,2,3,4,1,4,2,3,1,4,
    3,1,4,2,1,4,2,3,1,4,3,2,
    3,1,3,4,4,1,2,4,2,3,1,2,
    4,2,4,1,3,4, 2,4,2,3,1,2, 1,3,1,2,4,3,
    2,1,3,4, 3,4,1,2, 4,3,2,1
};
static_assert(sizeof(Guild)==Causeway::Count);
inline int Appointment(uint32_t Seed,int Wave,bool Old=false,bool SkyEra=false,bool CisternEra=false,bool CanopyEra=false,bool ZephyrEra=false,bool Wide=false,bool BreakshoreEra=false)
{
    if(Wave<6||Wave>2147483600)return 0;
    const int Index=(Wave-6)/8*2+((Wave-6)%8>=3?1:0);
    if(Visit(Seed,Index)!=Wave)return 0;
    const int Start=Index-Index%4;
    int Home[4];
    for(int I=0;I<4;++I){
        const int W=Visit(Seed,Start+I);
        const int Plan=(Old?Railhead::Card:SkyEra?Skyvault::Card:CisternEra?Waterway::Card:CanopyEra?Glasshouse::Card:ZephyrEra?Zephyr::Card:Wide&&BreakshoreEra?Breakshore::Card:Wide?Rainfront::Card:Causeway::Card)(Seed+uint32_t(W)*7919u,W);
        Home[I]=Breakshore::Present(Plan)?Breakshore::Guild(Plan):Rainfront::Present(Plan)?Rainfront::Guild(Plan):Guild[Plan];
    }
    int Best=-1,Role=0;
    for(int A=1;A<=4;++A)for(int B=1;B<=4;++B)if(B!=A)
    for(int C=1;C<=4;++C)if(C!=A&&C!=B){
        const int Team[]={A,B,C,10-A-B-C};
        int Score=int(Whitecap::Mix(Seed^uint32_t(Start)*7919u^uint32_t(100*A+10*B+C))&255u);
        for(int I=0;I<4;++I)Score+=Home[I]==Team[I]?256:0;
        if(Score>Best){Best=Score;Role=Team[Index%4];}
    }
    return Role;
}

// Sweep the player's capsule centre in source-relative space. Clip the same
// interval against all three axes so a jump cannot collide at an earlier time.
inline bool Slab(double A,double B,double Min,double Max,double& Lo,double& Hi)
{
    if(std::abs(B-A)<1.e-7)return A>=Min&&A<=Max;
    double L=(Min-A)/(B-A),R=(Max-A)/(B-A);
    if(L>R){const double T=L;L=R;R=T;}
    if(L>Lo)Lo=L;
    if(R<Hi)Hi=R;
    return Hi>=Lo;
}
inline bool Touch(double Ax,double Ay,double Az,double Bx,double By,double Bz,
                  double Depth,double Half,double Height,double& Entry)
{
    double End=1.;
    Entry=0;
    return Slab(Ax,Bx,-Depth,Depth,Entry,End)&&Slab(Ay,By,-Half,Half,Entry,End)&&
           Slab(Az,Bz,24.,Height,Entry,End);
}
inline float Travel(float T){return T*T*(3.f-2.f*T);}
}
