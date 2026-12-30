#pragma once
#include "FieldSuit.h"

namespace SuitLoupe
{
 // All drawing lives on the fitting camera, separate from the saved
 // loadout, gameplay meshes and the player's pickup / inventory data.
 struct FAssembly
 {
  static bool Supported();
  static int32 Layout(int32 Slot,bool Mantles);
  static double ModelX(int32 LayoutId);
  void Hide();
  bool Present(AField& F,UProceduralMeshComponent& Worn,const FFieldSuit::FPiece& Design,
    int32 Slot,int32 LayoutId,bool Refresh,const FittedCloth::FSilk* Weave,bool Motion,
    float Yaw,float Pitch,double UnitsPerDepth);
  TWeakObjectPtr<UProceduralMeshComponent> Replica;
#if !UE_BUILD_SHIPPING
  bool Inspect(UProceduralMeshComponent* Worn,const FFieldSuit::FPiece& Design,
    int32 Slot,FTransform& Model,FTransform& Slide)const;
#endif
 private:
  bool Create(AField& F);
  bool Copy(UProceduralMeshComponent& Worn,const FittedCloth::FSilk* Weave);
  TWeakObjectPtr<USceneComponent> Mount;
  TWeakObjectPtr<UProceduralMeshComponent> Body,Vernier,Latch[3],Stones;
  TWeakObjectPtr<UProceduralMeshComponent> Source;
  TWeakObjectPtr<UPointLightComponent> Key,Fill;
  FVector Center=FVector::ZeroVector;
  double Scale=1;
  int32 Focus=INDEX_NONE,Cut=INDEX_NONE;
  float Start=0,Picked=0;
 };
}
