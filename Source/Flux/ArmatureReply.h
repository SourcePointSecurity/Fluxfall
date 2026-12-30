#pragma once
#include "CoreMinimal.h"
#include "ArmatureTravel.h"
#include "EdgeArtsRules.h"
class AField;
class UFluxSave;
class AActor;

namespace Armature
{
 bool TapCover(AField& F,int Item,FVector Origin,FVector Forward,bool Heavy);
 // All fields are transient. No second strike can outlive the weapon route,
 // owner, sector, controller, pause or training-room boundary.
 struct FReply {
  bool Active()const{return Echo(Mode);}
  void Clear();
  void Start(AField& F,const EdgeArts::FStroke& Paid,const EdgeLaw::FStats& Stats,
             const FVector& SourceSpot,const FVector& Axis,TWeakObjectPtr<AActor> Foe);
  void Tick(AField& F,float Dt);
  FString Cue()const;
#if !UE_BUILD_SHIPPING
  int Casts=0,Resolved=0,Contacts=0,Blocked=0,Passes=0;
#endif
 private:
  TWeakObjectPtr<UFluxSave> Owner;
  TWeakObjectPtr<AActor> Primary;
  TArray<TWeakObjectPtr<AActor>,TInlineAllocator<6>> PaidHits;
  EdgeArts::FStroke Attack;
  FFlight Path{};
  FVector Center=FVector::ZeroVector,Forward=FVector::ForwardVector,Right=FVector::RightVector;
  FVector Point[3]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
  int Mode=-1,Stage=-1,Stop=0,Frame=0,Frames=0;
  float Duration=0.f,Age=0.f,Damage=0.f;
  double Gravity=980.,Height=0.;
  bool Audible=false;
  bool Bound(const AField& F)const;
  bool Draw(const AField& F)const;
  FVector Goal(int Index,double T)const;
  void Pass(AField& F,int Index,double Before,double Now);
  void Hit(AField& F,FVector From,FVector To,double Inside,double Outside);
  void PaintRing(AField& F,FVector Mid,double Radius,int Color);
 };
}
