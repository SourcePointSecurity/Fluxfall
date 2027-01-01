#pragma once
#include "CoreMinimal.h"
#include "SwarmRules.h"
#include "SwarmFlow.h"

class AField;
class AActor;
class AFluxHUD;
class UCanvas;
class UStaticMeshComponent;
struct FHostile;

// Run-local only. A completed district advances the profile in the same
// transaction as the reward. A retry always starts at surge one.
struct FSwarmRun
{
    Endless::FClock Clock;
    int32 District=0,Kind=0,Choice=0,Claims=0,Gift=0;
    int32 Emitted=0,Peak=0,ScreenCount=0,Arrivals=0;
    bool Issuing=false,Pending=false,Chief=false,Placed=false,Linked=false,Heard=false;
    float Signal=0,Pulse=0,GuardTime=0;
    int32 ActorType=0,Routes=0;
    FVector Portal=FVector::ZeroVector;
    SwarmFlow::FWave Flight;
    FVector Gates[SwarmFlow::Width]{};
#if !UE_BUILD_SHIPPING
    int32 Deployments=0,Largest=0,Leaders=0,Reroutes=0;
    float Earliest=60;
#endif
    FVector Pad[2]{};
    TWeakObjectPtr<AActor> Guard;
    TWeakObjectPtr<UStaticMeshComponent> Tether;
    TWeakObjectPtr<UStaticMeshComponent> Sign[2][7];
    static bool Active(const AField& F);
    void Reset(AField& F);
    void Begin(AField& F);
    bool Step(AField& F,float Dt);
    void Award(AField& F);
    void Arrive(AField& F,FHostile& Bot);
    float Screen(AField& F,const FHostile& Bot,float Incoming);
    bool Resting(const AField& F)const;
    FString Status(const AField& F)const;
    void Draw(AFluxHUD& Hud,AField& F,UCanvas* Canvas)const;
private:
    void Rest(AField& F,float Dt);
    void Supply(AField& F,int32 Side);
    void Markers(AField& F,bool Visible);
    bool Mark(AField& F,bool Boss,int32 Ahead=0);
    bool Pack(AField& F,float Dt);
    void Release(AField& F);
    void Link(AField& F,float Dt);
    void Unlink(AField& F);
};
