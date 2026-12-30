#pragma once
#include "CoreMinimal.h"
class AField;
class AActor;
class UFluxSave;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FHostile;

namespace CapeFlight
{
 // A single cape timer lives on the field. A wardrobe change never
 // refreshes it. The pending gesture and charges belong to a specific kit.
 FLinearColor Gleam(int Index);
 struct FWeave
 {
  TWeakObjectPtr<UFluxSave> Bearer;
  TWeakObjectPtr<AActor> Contact;
  TWeakObjectPtr<UProceduralMeshComponent> Mesh;
  TWeakObjectPtr<UMaterialInstanceDynamic> Surface;
  int32 Held=-1,Stage=-1,Worn=-1,Seen=-1,Color=-1,Actor=-1;
  int32 Casts=0,Hits=0,Spends=0,Connects=0;
  float From=0,Rest=0,Started=0,Stamp=-1,HookUntil=0;
  float Charge[5]{};
  uint8 Rank[5]{};
  bool Range=false,Moving=false;
  FVector Path=FVector::ForwardVector;
  bool Equipped(const AField& F)const;
  void Bind(AField& F);
  void Clear();
  void OnDash(AField& F);
  void Tick(AField& F);
  void Release(AField& F);
  void Display(AField& F);
  void Shade(AField& F,int Id,float T);
  void Prime(AField& F,int Key,int Bonus);
  void Touch(AField& F,const FHostile& B,bool Blade);
  // Avoid promoting indirect hits or multiplying last-hit effects. Only
  // a primary contact that cost the target HP may consume a primer.
  uint8 Mark(AField& F,FHostile& B,float& Damage);
  void Settle(AField& F,FHostile& B,uint8 Ticket,float Loss);
  FString Strip(const AField& F)const;
 };
}
