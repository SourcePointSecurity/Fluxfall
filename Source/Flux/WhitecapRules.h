#pragma once
#include <cmath>
#include <cstdint>

namespace Whitecap
{
constexpr int First=64,Total=16;
// The shuffled seed is the same wrapped uint32 used by AField::Sector.
// Shuffle each family independently so its art recurs at useful intervals.
// Each 20-slot group starts with 0/2/3/4 and ends with 1/5/6/7, so groups
// and complete decks never share a family across the join.
inline uint32_t Mix(uint32_t X)
{
    X^=X>>16;X*=0x7feb352du;
    X^=X>>15;X*=0x846ca68bu;
    return X^(X>>16);
}
inline int Card(uint32_t LayoutSeed,int Wave)
{
    const uint32_t N=uint32_t(Wave>0?Wave-1:0);
    const uint32_t Campaign=LayoutSeed-uint32_t(Wave)*7919u;
    const uint32_t Deck=Mix(Campaign+0x9e3779b9u*(N/80+1));
    constexpr int Count[]={24,8,4,4,4,8,12,16};
    constexpr int Base[]={0,24,32,36,40,44,52,64};
    constexpr int Ring[]={0,7,5,0,6,1,7,0,2,6,0,7,5,3,0,6,7,4,0,1};
    constexpr int Forward[]={0,3,7,10,13,17};
    constexpr int Backward[]={0,3,8,10,14,18};
    const uint32_t Key=Mix(Deck+0x1b873593u*(N/20%4+1));
    const bool ForwardOrder=(Key&8u)==0;
    const int Begin=(ForwardOrder?Forward:Backward)[(Key>>17)%6];
    const int Dir=ForwardOrder?1:-1;
    const int Family=Ring[(20+Begin+Dir*int(N%20))%20];
    int Pick=Count[Family]/4*int(N/20%4);
    for(int J=0;J<int(N%20);++J)Pick+=Ring[(20+Begin+Dir*J)%20]==Family;
    int Pool[24];
    for(int I=0;I<Count[Family];++I)Pool[I]=Base[Family]+I;
    uint32_t Order=Mix(Deck+0x85ebca6bu*(Family+1));
    for(int I=Count[Family]-1;I>0;--I)
    {
        Order=Mix(Order+0x9e3779b9u);
        const int J=int(Order%uint32_t(I+1));
        const int A=Pool[J];Pool[J]=Pool[I];Pool[I]=A;
    }
    return Pool[Pick];
}
constexpr double Length=5142.,Half=286.,BeaconRange=542.;
constexpr float Period=22.f,Forecast=4.f,Blow=6.f;
enum class ESky {Clear,Warning,Front};
inline ESky At(float Seconds)
{
    const float Tick=std::fmod(Seconds,Period);
    return Tick>=Period-Blow?ESky::Front:Tick>=Period-Blow-Forecast?ESky::Warning:ESky::Clear;
}

constexpr float SurfaceBoost=1.39f,Grip=.78f,Coast=205.f,BrakeGrip=13.8f,StopRate=3510.f;
constexpr float ChargeTime=.55f,WarmTime=5.25f;
struct FSignal
{
    int Lane=-1,Beacon=-1;
    float Speed=0,Along=0,Turn=0;
    bool Indoor=false,Ground=true,Sprint=false,Aim=false,Ready=true;
};
struct FRun
{
    float Seconds=0,Charge=0,Warm=0,Slide=0,Power=0;
    int Pad=-1,Track=-1,Slides=0,Brakes=0,Heats=0,Fronts=0,Warnings=0,Saves=0;
    bool Inside=false,Safe=false,Braking=false;
    ESky Sky=ESky::Clear;
    bool Active()const{return Track>=0;}
    float Countdown()const
    {
        const float Time=std::fmod(Seconds,Period);
        return Period-Time-(Sky==ESky::Front?0.f:Sky==ESky::Warning?Blow:Blow+Forecast);
    }
    float Threat(bool Protected)const{return Protected?0.f:Power;}
    float EnemyRate(bool Covered,bool Immune)const{return 1.f-.21f*Threat(Covered||Immune);}
    float PlayerRate()const{return 1.f-.09f*Threat(Safe);}
    void Step(float Dt,FSignal In)
    {
        if(Dt<=0||!In.Ready)return;
        const bool WasSafe=Safe;
        const auto Old=Sky;
        Seconds+=Dt;Sky=At(Seconds);
        if(Old!=Sky){Fronts+=Sky==ESky::Front;Warnings+=Sky==ESky::Warning;}
        const float Time=std::fmod(Seconds,Period);
        const float T=Time-(Period-Blow);
        Power=T>0.f?(T<.85f?T/.85f:T>Blow-.85f?(Blow-T)/.85f:1.f):0.f;
        if(Pad!=In.Beacon){Charge=0;Pad=In.Beacon;}
        if(Pad>=0&&In.Ground)
        {
            const bool Filled=Charge>=ChargeTime;
            Charge+=Dt;
            if(Charge>=ChargeTime)
            {
                if(!Filled&&Warm<WarmTime-.5f)++Heats;
                Charge=ChargeTime;Warm=WarmTime;
            }
        }
        else
        {
            Charge=0;
            Warm=Warm>Dt?Warm-Dt:0.f;
        }
        Inside=In.Indoor;Safe=Inside||Warm>0.f;
        if(Safe&&!WasSafe&&Sky==ESky::Front)++Saves;
        Braking=false;
        if(!In.Ground||In.Lane<0||Track!=In.Lane||In.Aim||In.Turn<-.42f||In.Speed<135.f)
        {
            Braking=Active()&&In.Ground&&(In.Aim||In.Turn<-.42f);
            if(Braking)++Brakes;
            Track=-1;Slide=0;
        }
        if(!Active()&&!Braking&&In.Ground&&In.Lane>=0&&In.Sprint&&!In.Aim&&
            In.Speed>405.f&&In.Along>.62f&&In.Turn>.17f)
        {
            Track=In.Lane;++Slides;
        }
        if(Active())Slide+=Dt;
    }
};
}
