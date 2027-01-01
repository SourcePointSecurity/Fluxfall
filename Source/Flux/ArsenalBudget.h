#pragma once

#if !UE_BUILD_SHIPPING
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"

// These are wall-clock and game-thread samples. Fixed simulation Dt cannot
// measure first-use hitches or the time between two rendered game ticks.
namespace ArsenalBudget
{
inline bool Measure()
{
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("FluxGearBudget"));
    return Enabled;
}
// Discrete simulation and real wall time are separate. The RT request is
// sampled at input injection and the grant at the actual ammo decrement.
struct FTrigger
{
    int32 Model=INDEX_NONE;
    float Draw=0,Stage=0,Requested=0;
    double Pressed=0;
    int32 Count=0;
    void Mount(int32 M,float Swap)
    {
        Model=M;Draw=Swap;Stage=Requested=0;Pressed=0;
    }
    void Signal(float Clock,bool Pull)
    {
        if(!Stage)Stage=Clock;
        if(Pull&&!Pressed){Requested=Clock;Pressed=FPlatformTime::Seconds();}
    }
    void Shot(int32 M,int32 Technique,float Clock,float Delay,bool Boost)
    {
        if(M!=Model||!Pressed)return;
        const double Wall=FPlatformTime::Seconds()-Pressed;
        UE_LOG(LogTemp,Display,TEXT("GearTrigger gun model=%d rule=%d boosted=%d drawMS=%.3f setupMS=%.3f fireMS=%.3f simMS=%.3f cadenceMS=%.3f"),
            Model,Technique,int32(Boost),Draw*1000.,(Requested-Stage)*1000.,Wall*1000.,(Clock-Requested)*1000.,Delay*1000.);
        ++Count;Model=INDEX_NONE;
    }
};
inline FTrigger Trigger;
struct FSample
{
    TArray<double> Values;
    void Record(double Millis){Values.Add(Millis);}
    void Finish(const TCHAR* Test,const TCHAR* Name,bool Baseline)const
    {
        auto Sorted=Values;
        Sorted.Sort();
        const int32 N=Sorted.Num();
        auto Percentile=[&](double Probability)
        {
            const int32 I=FMath::Max(0,FMath::CeilToInt32(double(N)*Probability)-1);
            return N?Sorted[I]:0.;
        };
        int32 Over=0,Severe=0;
        for(double V:Sorted){Over+=int32(V>1000./60.);Severe+=int32(V>1000./30.);}
        UE_LOG(LogTemp,Display,TEXT("GearBudget %s metric=%s baseline=%d samples=%d medianMS=%.4f p95MS=%.4f peakMS=%.4f over60=%d over30=%d"),
            Test,Name,int32(Baseline),N,Percentile(.5),Percentile(.95),Percentile(1.),Over,Severe);
    }
};
struct FRun
{
    FSample Frames,Prepare,First,Repeat,Response;
    double Last=0,Pressed=0;
    void Tick()
    {
        if(!Measure())return;
        const double Now=FPlatformTime::Seconds();
        if(Last>0)Frames.Record((Now-Last)*1000.);
        Last=Now;
    }
    void Finish(const TCHAR* Test,bool Baseline,bool Melee)const
    {
        if(!Measure())return;
        Frames.Finish(Test,TEXT("frames"),Baseline);
        First.Finish(Test,TEXT("first"),Baseline);
        Response.Finish(Test,TEXT("response"),Baseline);
        if(Melee)
        {
            Prepare.Finish(Test,TEXT("prepare"),Baseline);
            Repeat.Finish(Test,TEXT("repeat"),Baseline);
        }
    }
};
}
#endif
