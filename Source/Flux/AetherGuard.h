#pragma once

// Vanguard guild, Expedition commission, and active-tell data use separate IDs.
// Keep the original appointment and host. Upgrade one member of each armed guild.
namespace AetherGuard
{
enum ERank : int { None=0,Vesper=1,Piledriver=2,Harrier=3 };
constexpr int Rank(int Journey,int Wave,int Kind,bool Classic)
{
    if(Journey!=1||Wave<13||Classic)return None;
    return Kind==1?Vesper:Kind==2?Piledriver:Kind==4?Harrier:None;
}
constexpr int HostGuild(int R){return R==Vesper?1:R==Piledriver?2:R==Harrier?4:0;}
constexpr float Prepare(int R){return R==Vesper?1.43f:R==Piledriver?1.56f:1.46f;}
constexpr float Power(int R){return R==Vesper?1.29f:R==Piledriver?1.32f:R==Harrier?1.26f:1.f;}
constexpr float Fence=3.12f,Shock=765.f,Swoop=.79f;
constexpr double Reach=466.,Breaker=254.,Range=1800.;
}
