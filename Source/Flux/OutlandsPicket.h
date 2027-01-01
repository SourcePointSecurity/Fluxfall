#pragma once
#include "OutlandsAtlas.h"

// A street encounter belongs to the current visit. It never consumes a job,
// grants permanent loot or locks a crossing. Outcomes are single-use events.
namespace Outland::Picket
{
enum class EAnswer : unsigned char { Quiet, Kill, Turn, Reinforce, Disband };
constexpr int Crews=6;
constexpr int Capacity(int Danger){return 6+Danger;}
constexpr int Ranks(int Danger){return 4+(Danger>=2)+(Danger>=4);}
constexpr int Relief(int Danger){return 2+(Danger>=4);}
constexpr float Window(int Danger){return 6.6f-.42f*Danger;}
constexpr float Return(int Danger,bool Block){return (Block?.11f:.065f)+.005f*Danger;}
constexpr int Style(unsigned Seed,int Site,int RegionId,int Sortie)
{
    return (int(Seed%Crews)+Safe(Site)*5+Region(RegionId)+Sortie%Crews)%Crews;
}
constexpr int Seat(int Crew,int I)
{
    // Captain, vanguard, short-range pair, rear guard, response detail.
    constexpr int Types[Crews][9]={
        {1, 0, 3, 1, 4,16,  0,  3,  2},
        {7, 8, 1, 3,17, 9,  4,  1, 16},
        {1, 2, 0, 8,20, 3,  7, 18,  4},
        {7, 4, 3, 0,19,10,  1,  2, 17},
        {1, 3, 9, 0,18, 7,  3,  8, 15},
        {7, 1, 8, 4, 0,15,  1, 19, 20}
    };
    return Crew>=0&&Crew<Crews&&I>=0&&I<9?Types[Crew][I]:1;
}
struct FCall
{
    float Time=0.f,Limit=0.f,Cool=0.f;
    int Number=0,Crew=0;
    bool Blocked=false;
    constexpr bool Live()const{return Time>0.f;}
    constexpr bool Available()const{return !Live()&&Cool<=0.f;}
    constexpr float Fraction()const{return Live()?Time/Limit:0.f;}
    constexpr bool Ring(unsigned Seed,int Site,int RegionId)
    {
        if(!Available()||!Valid(Site))return false;
        Crew=Style(Seed,Site,RegionId,Number);
        Number=(Number+1)%Crews;
        Time=Limit=Window(Risk(Site));
        Blocked=false;
        return true;
    }
    constexpr void Block(){if(Live())Blocked=true;}
    constexpr EAnswer Step(float Dt,bool Street,bool Alive)
    {
        if(Dt<=0.f)return EAnswer::Quiet;
        if(!Live())
        {
            Cool=Cool>Dt?Cool-Dt:0.f;
            return EAnswer::Quiet;
        }
        Time-=Dt;
        if(Street&&Alive&&!Blocked&&Live())return EAnswer::Quiet;
        const auto Answer=!Street?EAnswer::Disband:Blocked?EAnswer::Turn:!Alive?EAnswer::Kill:EAnswer::Reinforce;
        Blocked=false;
        Time=0.f;
        Cool=18.f;
        return Answer;
    }
};
}
