#pragma once
#include "CoreMinimal.h"
#include "WardrobeRules.h"

class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UFluxSave;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

namespace FluxWardrobe
{
 int Worn(const UFluxSave* Profile);
 // Optional coating for the premium articulated glove. Signal/trim surfaces
 // still follow the operator and keep their charge and spell animations.
 UMaterialInstanceDynamic* Glove(UProceduralMeshComponent* Part,FColor Source,
                                 bool Fabric,bool Rubber,bool Steel,FLinearColor& Fallback);
 struct FPlate
 {
  TWeakObjectPtr<UProceduralMeshComponent> Part;
  int32 Section=INDEX_NONE;
  FLinearColor Source=FLinearColor::White,Surface=FLinearColor::Black;
  bool Lacquer=false;
 };
 // Only the current on-screen operator is cached. No UObject is retained on
 // leaving the deck and changing a finish never rebuilds a mesh or its pose.
 struct FDisplay
 {
  int32 Preview=Standard,Shown=Standard,Pilot=INDEX_NONE;
  bool PlateCustom=false;
  TArray<FPlate> Plates;
  TWeakObjectPtr<UProceduralMeshComponent> Medal,Chevrons;
  int32 MedalId=INDEX_NONE,Grade=0;
  float Inserted=-1.f;
  void Show(AField& F,int32 Hero);
  void Input(AField& F,APlayerController& PC);
  void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
 private:
  void Gather(UProceduralMeshComponent* Part);
  void Insignia(AField& F,int32 Hero);
 };
}

