#pragma once
#include "CoreMinimal.h"
#include "Progress.h"
#include "ArsenalFeel.h"

class APlayerController;

class AField;
class AFluxHUD;
class UCanvas;
class UStaticMeshComponent;
class UProceduralMeshComponent;
struct FHostile;
namespace Illuminator { struct FSignal; }

// Short-lived weapon state belongs to the equipped item. Grenades in the air
// and attached cables instead persist on swap until impact or retraction.
struct FBreakline
{
 struct FRound {
  FVector At,Velocity,MuzzleOffset;
  float Flight,Power,Aim,Range,Trail;
  int32 Id,Ammo;
  TWeakObjectPtr<UStaticMeshComponent> Body;
  FFluxOffense Shot;
 };
 struct FCable {
  TWeakObjectPtr<AActor> Target;
  TWeakObjectPtr<UStaticMeshComponent> Line;
  float Life,Remaining;
 };
 int32 Burst=0;
 float Charge=0,Lost=0,AudioDelay=0,HapticDelay=0,Hint=0;
 bool ControllerInput=false;
 ArsenalFeel::FRoute WeaponPad;
 TWeakObjectPtr<APlayerController> MotorOwner;
 uint64 LowMotor=0,HighMotor=0;
 TWeakObjectPtr<AActor> Conductor;
 TArray<FRound> Grenades;
 TArray<FCable> Cables;
 int32 Fired[4]={},Hits[4]={},Splash=0,Pulls=0;
 FVector Site=FVector::ZeroVector;
 bool Present=false;
 float Claim=0,Hold=0,Rewards=0;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Pylons;
 TWeakObjectPtr<UProceduralMeshComponent> Pad;
 TSharedPtr<Illuminator::FSignal> Lanterns;
 FRandomStream FX{9703};
 void Reset(AField& F);
 void Equip(AField& F);
 void Deploy(AField& F);
 void Tick(AField& F,float Dt);
 void Feedback(AField& F,float Strength,float Duration,bool Heavy=false);
 void StopFeedback();
 void ReadFeedback(AField& F,APlayerController& PC);
 void Motors(AField& F,ArsenalFeel::FPair Pair,bool Priority);
 void Recoil(AField& F,float Strength,float Duration,bool Heavy=false,float Interval=0.f);
 float BeginShot(AField& F,int Model,float Interval);
 float Link(AField& F,AActor* Victim);
 void Cable(AField& F,FHostile& Enemy,FVector Muzzle);
 void Launch(AField& F,FVector Origin,FVector Dir,FVector Muzzle);
 void Beam(AField& F,FVector Muzzle,FVector End,bool OnTarget);
 void Cancel();
 void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas) const;
 void DrawChart(AFluxHUD* HUD,AField& F,UCanvas* Canvas) const;

private:
 void AdvanceGrenades(AField& F,float Dt);
 void AdvanceCables(AField& F,float Dt);
 void Resolve(AField& F,const FRound& Round,FVector Where,int32 Victim,int32 Crate,bool Critical,int32 BodySlot=INDEX_NONE);
 void SiteTick(AField& F,float Dt);
 void CloseSite(AField& F);
};
