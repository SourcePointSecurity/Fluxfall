#pragma once
#include "CoreMinimal.h"
#include "StandardRules.h"
class AField;
class UProceduralMeshComponent;
struct FHostile;

namespace FluxStandards
{
 struct FBanner {
  ERole Role=ERole::None;
  TWeakObjectPtr<UProceduralMeshComponent> Wing[2];
  FVector Aim=FVector::ZeroVector,Forward=FVector::ForwardVector;
  float Delay=1.32f,Wind=0,Flash=0,Open=0,Relay=0,Beat=0;
  int Warnings=0,Casts=0,Breaks=0,Cancelled=0;
 };
 bool Enabled(const AField& F);
 int Round(const AField& F);
 void Admit(AField& F,FHostile& B,int Seat);
 void Step(AField& F,FHostile& B,float Dt);
 float Hit(AField& F,FHostile& B,float Damage,bool Crit);
 bool Down(AField& F,FHostile& B);
 const TCHAR* Name(const FHostile& B);
 bool Charging(const FHostile& B);
 FLinearColor Light(ERole Role);
}

