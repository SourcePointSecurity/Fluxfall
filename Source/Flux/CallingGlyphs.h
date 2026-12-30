#pragma once
#include "CoreMinimal.h"
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// A pair of cosmetic parts attached to the field. ArtID is class * 3 + path.
// Normal points towards the reader, who sees the design upright. At unit
// scale the brass mechanism is 48 cm across and turns about the normal.
// Keep one plate per active effect. Hide between uses and Destroy on teardown.
namespace CallingGlyphs
{
 FString Mark(int32 ArtID);
 FString Ring(int32 ArtID);
 bool Bind(UProceduralMeshComponent& Part,int32 ArtID,bool Outer,UMaterialInstanceDynamic* Lamp);
 struct FPlate
 {
  void Pose(AField& F,int32 ArtID,const FVector& WorldPos,const FVector& Normal,
            float RollDegrees,float Scale,float Glow01);
  void Hide();
  void Destroy();
  bool Visible()const{return Showing;}
#if !UE_BUILD_SHIPPING
  bool Inspect(const AField& F,int32 ArtID,bool On)const;
#endif
 private:
  TWeakObjectPtr<UProceduralMeshComponent> Parts[2];
  TWeakObjectPtr<UMaterialInstanceDynamic> Signal;
  int32 Loaded=INDEX_NONE,LightStep=INDEX_NONE;
  bool Showing=false;
  bool Prepare(AField& F,int32 ArtID);
 };
}
