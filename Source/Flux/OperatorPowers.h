#pragma once
#include "CoreMinimal.h"
#include "CrewRules.h"
#include "OperatorWake.h"

class AField;
class AActor;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;
namespace OperatorEngine {struct FPlan;}

// Each activation owns an immutable profile and, at most, one visible
// mechanism. Damage and recovery never depend on a cosmetic component.
struct FOperatorDrive
{
    Crew::FCast Kit;
    TWeakObjectPtr<UProceduralMeshComponent> Device;
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamp;
    TWeakObjectPtr<AActor> Lock;
    FOperatorWake Wake;
    int32 Pulses=0,Hits=0,Blocks=0,Beats=0;
    float Elapsed=0,Granted=0,Restored=0;
    bool Active()const{return Running;}
    FString Status()const;
    bool CanBegin(AField& F)const;
    void Begin(AField& F);
    void Reset(AField& F);
    void Update(AField& F,float Dt);
    static int Gesture(int Hero);
    float GestureTime(const AField& Field,float Remaining,bool FreeHand);
    void Trace(AField& F,FVector StartPoint,FVector EndPoint,int Hero,float Width,float Life);
private:
    bool Running=false;
    bool HoldGesture=false;
    int32 CastWeapon=INDEX_NONE;
    TWeakObjectPtr<UMaterialInstanceDynamic> TrailInk;
    int32 Level=1,Stored=0;
    float Glow=0,NextSound=0;
    FVector Start=FVector::ZeroVector,Site=FVector::ZeroVector,Front=FVector::ForwardVector;
    FVector Foot=FVector::ZeroVector,Touch=FVector::ZeroVector,Wheel=FVector::ZeroVector;
    bool Live(const AField& F)const;
    void End(AField& F,bool Complete);
    void Pose(AField& F);
    void Intercept(AField& F);
    void Pulse(AField& F,int I);
    void Apply(AField& F,FHostile& B,bool Final);
    void Payout(AField& F,bool Successful);
    void Barrier(AField& F,float Fraction);
    void Heal(AField& F,float Fraction);
    void Build(AField& F,int I,OperatorEngine::FPlan& Work);
    FVector Orbit(AField& F)const;
};
#if !UE_BUILD_SHIPPING
class APlayerController;
void FluxOperators48Trial(AField&,APlayerController&,float);
#endif
