#pragma once
#include "CoreMinimal.h"
#include "AetherBudget.h"
class AField;
class UNiagaraComponent;

struct FAetherBursts
{
 struct FLease
 {
  TWeakObjectPtr<UNiagaraComponent> Component;
  float Life=0;
  int32 Cost=0;
 };
 void Load(AField& F);
 void Tick(AField& F,float Dt);
 void Clear();
 bool Emit(AField& F,AetherFX::ECue Cue,const FVector& At,const FVector& Axis=FVector::UpVector);
 int32 Busy()const{return Active.Num();}
 int32 LoadCount()const{return Loaded;}
 int32 Particles()const{return Live;}
 int32 Fired()const{return Spawned;}
 private:
 TArray<FLease> Active;
 AetherFX::FBudget Limit;
 int32 Loaded=0,Live=0,Spawned=0;
 void Release(int32 Slot);
};
