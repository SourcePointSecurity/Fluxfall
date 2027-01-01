#pragma once
#include "CoreMinimal.h"
#include "ArmatureMotion.h"
class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace Armature
{
 const TCHAR* Preview(int Id);
 FLinearColor Dye(int Id,int K);
 void Prepare(UProceduralMeshComponent* Mesh,int Section,int Id);
 void Stamp(UProceduralMeshComponent* Mesh,int Section,int Id,int Swatch);
 bool Dressed(UProceduralMeshComponent* Mesh,int Id);
 struct FRig {
  int Id=-1,Count=0;
  TWeakObjectPtr<UProceduralMeshComponent> Parts[MaxLinks];
  TWeakObjectPtr<UMaterialInstanceDynamic> Glow[MaxLinks];
  bool Bind(AField& F,int Item,bool OnePiece=false);
  void Hide();
  bool Ready(int Item)const;
  void Tick(const FTransform& Grip,double Phase,int Combo,bool Heavy,double Motion,
            bool Contacted,float Pulse,float Signal);
#if !UE_BUILD_SHIPPING
  bool Check(int Item,bool Shaded)const;
#endif
 };
}
