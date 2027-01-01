#pragma once
#include "SiegeRules.h"
#include "SwarmRules.h"

// Gameplay-only formation clock. The seed selects a formation, not a drop,
// a breach location or a target. Stock costs, cap and boss queue still win.
namespace SwarmFlow
{
constexpr int Width=5;
constexpr int Lesser(int A,int B){return A<B?A:B;}
constexpr int Rank(int District){return FluxSiege::Front(District)/3;}
constexpr float Warning=.62f;
constexpr float Spacing(int Kind)
{
    return Kind==Endless::Rush?.057f:Kind==Endless::Cross?.079f:Kind==Endless::Siege?.094f:
           Kind==Endless::Wing?.061f:.086f;
}
// A returning player can be many ranks ahead of the local opposition.
// Improve later line troops, with only a small capped catch-up on retries.
// A new district, escorts and the Warden retain their own encounter rules.
constexpr float LineStrength(int Surge,int Sector,int Level)
{
    const int Lead=Level-12;
    return 1.12f+.105f*Surge+(Sector==1&&Lead>0?.014f*Lesser(10,Lead):0.f);
}
constexpr int BeforeBreak(int District,int Surge,int Issued,int Left,int Reserve)
{
    const int Front=FluxSiege::Front(District),Batch=Rank(District);
    if(Issued<0||Issued>=Front||Surge<0||Surge>2||Left<=0)return 0;
    const int Safe=Surge==2?Left-Reserve:Left;
    return Safe<=0?0:Lesser(Batch-Issued%Batch,Lesser(Front-Issued,Safe));
}
constexpr int Request(unsigned Seed,int Kind,int District,int Surge,int Issued,int Left,int Cap,int Alive,int Reserve)
{
    const int Room=Lesser(BeforeBreak(District,Surge,Issued,Left,Reserve),Cap-Alive);
    if(Room<=0)return 0;
    const unsigned Salt=Endless::Shuffle(Seed^unsigned(District)*1327u^unsigned(Issued)*17u^unsigned(Surge+1)*499u);
    // The early screen has a readable centre and three lateral threats.
    const int Group=Issued==0&&Surge==0?4:
        Kind==Endless::Rush?5:Kind==Endless::Siege?3+int(Salt%3u):4+int(Salt&1);
    // Don't leave a solitary gate at the end of each street.
    const int Want=Room-Group==1&&Group>=4?Group-1:Group;
    return Lesser(Want,Room);
}
constexpr float Interval(int District,int Kind,int Count,bool Last)
{
    if(Count<=0)return .46f;
    // Aim for about a second per kill across the district, with
    // faster runs of targets in rushes and a longer gap after gun crews.
    const float Per=1.018f-.002f*FluxSiege::Depth(District)+
        (Kind==Endless::Rush?-.055f:Kind==Endless::Siege?.055f:0.f);
    const float Pause=Count*Per-(Count-1)*Spacing(Kind);
    return Last&&Pause<4.45f?4.45f:Pause;
}
struct FWave
{
    int Count=0,Next=0,Accepted=0;
    float Age=0.f,Gap=0.f;
    constexpr bool Pending()const{return Count>0&&Next<Count;}
    constexpr int Left()const{return Pending()?Count-Next:0;}
    constexpr void Begin(int Size)
    {
        Count=Size<0?0:Lesser(Width,Size);
        Next=Accepted=0;Age=Gap=0.f;
    }
    constexpr bool Tick(float Dt)
    {
        if(!Pending()||Dt<=0.f)return false;
        Age+=Dt;Gap-=Dt;
        return Age>=Warning&&Gap<=0.f;
    }
    constexpr void Advance(bool Clear,int Kind)
    {
        if(!Pending())return;
        if(Clear)++Accepted;
        ++Next;
        Gap=Clear?Spacing(Kind):.033f;
    }
};
}
