#pragma once
#include "CoreMinimal.h"
#include "CanticleRules.h"
#include "Counterpoint.h"

class AField;
class UProceduralMeshComponent;

// One gesture and at most one resolving effect per operator. No saved state.
struct FCanticle
{
    Canticles::FClock Clock;
    Canticles::FVerse Verse;
    TSharedPtr<Counterpoint::FScene> Score;
    int32 Releases=0,Hits=0,Stops=0,Pulses=0;
    int32 Answer=-1;
    float Banner=0.f;
    bool Paid(AField& F,int32 School,float Damage,FVector Eye,FVector Aim,FVector Target);
    void Power(AField& F);
    void Tick(AField& F,float Delta);
    void Clear();
    bool Active() const {return Verse.Live();}
    int32 Pieces() const;
private:
    using FMesh=TWeakObjectPtr<UProceduralMeshComponent>;
    FMesh Art[8];
    FVector Seat[8]{};
    FVector Eye{},Direction{},Right{},Point{},Ledge{},Hawk{},Relay{};
    double Elapsed=0.,GlowTime=0.;
    float Strength=0.f;
    int32 Step=0,Mirrors=0;
    bool Rewarded=false;
    TArray<TWeakObjectPtr<AActor>> Touched;
    void End();
    void Pulse(AField& F);
    void Counter(AField& F,int32 Count,bool Reflect);
    void Shock(AField& F,FVector Center,float Range,float Factor,float Slow,bool Unique);
    bool Contact(AField& F,int32 Index,FVector To,float Factor,float Slow);
    void Ranged(AField& F,FVector From,FVector At,float Range,bool Once);
    void Beam(AField& F,double Spread);
    FVector Side(AField& F,int32 Index) const;
    FVector Surge(AField& F,int32 Index,double Fraction) const;
    void Conjure(AField& F);
    void Show(AField& F);
};
