#pragma once
#include "CoreMinimal.h"
#include "HuntProfiles.h"

class AActor;
class AField;
struct FHostile;

namespace Wildhunt
{
struct FBodySample
{
    FVector Center;
    float Radius;
    bool Critical;
};
int SampleCount(const FHostile& B);
FBodySample Sample(const FHostile& B,int Slot);
FVector Aim(const FHostile& B);
FVector Muzzle(const FHostile& B);
FVector Body(const FHostile& B);

struct FUnit
{
    TWeakObjectPtr<AActor> Ally;
    FVector Origin{}, LineEnd{}, Hide{};
    float Probe=0, Shelter=0;
    bool Linked=false, Locked=false, Hiding=false;
};
struct FPanel
{
    TWeakObjectPtr<AActor> Owner, Ward;
    FVector Center{}, Normal{}, Right{};
    float HalfWidth=88, HalfHeight=99, HP=0, Max=0, Life=0;
    bool Active() const { return Life>0 && HP>0 && Owner.IsValid() && Ward.IsValid(); }
};
struct FOrb
{
    FVector From{}, To{}, At{};
    float Age=0, Flight=0, Arc=0, Next=0;
    int Pulses=0;
    bool Active() const { return Pulses>0; }
    bool Flying() const { return Active() && Age<Flight; }
};
struct FSquad
{
    FPanel Panel;
    FOrb Orb;
    void Reset();
    void Begin(AField& F,float Dt);
    bool CanStart(const AField& F,const FHostile& B) const;
    void BeginTell(AField& F,FHostile& B);
    bool Track(AField& F,FHostile& B,float Dt);
    bool Fire(AField& F,FHostile& B);
    FVector Steer(AField& F,FHostile& B,FVector Route,float Dt) const;
    float PanelHit(FVector Origin,FVector UnitDir,float MaxDistance,float Padding=0) const;
    bool HitPanel(float Damage);
private:
    float Rest=0;
    bool Special=false, Hazard=false, BossWind=false;
};
}
