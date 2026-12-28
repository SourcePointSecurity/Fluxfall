#pragma once
#include "CoreMinimal.h"
#include "Progress.h"
#include "ShotMarks.h"

class AField;
class UAudioComponent;
class UProceduralMeshComponent;

// Trigger mechanics and frozen shot records. The weapon rig only reads public pose data.
struct FFluxVectorFire
{
 struct FRound {
  FFluxOffense Shot;
  int32 Id=0,Ammo=0,Hits=0;
  float Power=0,Aim=0,Flight=0,Range=0,Trail=0;
  bool Disc=false,Banked=false;
  FFluxShotMarks Used;
  FVector At=FVector::ZeroVector,V=FVector::ZeroVector,Offset=FVector::ZeroVector;
  TWeakObjectPtr<AActor> Past[3];
  TWeakObjectPtr<UProceduralMeshComponent> Part;
 };
 struct FShell {
  bool Disc=false;
  TWeakObjectPtr<UProceduralMeshComponent> Part;
 };
 TArray<FRound> Rounds;
 TArray<FShell> Spare;
 TWeakObjectPtr<UAudioComponent> Rotor;
 float Draw=1,Roll=0,Pump=0,Charge=0,Preview=0;
 float Cycle=0,Duration=.3f,LastCharge=0,Feedback=0;
 bool Charging=false,PinReady=false;
 int32 PageHeld=0;
 float PageDelay=0;
 int32 Launched[4]={},Hits[4]={},Banks=0,Tricks[4]={},Walls=0,Crates=0;
 FString Cue;

 void Reset(AField& F);
 void Equip(AField& F);
 void Cancel();
 bool Request(AField& F,bool Trigger,float Dt);
 void Report(AField& F,FVector Muzzle,float Interval);
 void Launch(AField& F,FVector Origin,FVector Dir,FVector Muzzle);
 void Pose(AField& F,float ReloadT,float Dt);
 void Tick(AField& F,float Dt);
 float Instant(AField& F);
 bool Pin(AField& F,float StickX,float StickY,bool KeyPin,bool Up,bool Down,int32& Delta,float Dt);
 void Success(int Type);
private:
 void Release(FRound& R);
 bool Advance(AField& F,FRound& R,float Dt);
 void Forecast(AField& F,float Dt);
};

