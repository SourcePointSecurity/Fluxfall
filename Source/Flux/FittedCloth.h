#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace FittedCloth
{
 void Finish(UProceduralMeshComponent& Mesh,UMaterialInstanceDynamic* Gem,int32 Garment,bool Woven);

 // A small spring lattice drives the render sections together so the sewn
 // border, metal clasps and jewel do not separate as the fabric swings.
 struct FSilk
 {
  static constexpr int Width=13,Height=16,Count=Width*Height;
  struct FSection
  {
   TArray<FVector> Source,Points;
   TArray<FVector2D> UV;
   TArray<FColor> Color;
   TArray<FVector> Normals,RestNormals;
   TArray<FProcMeshTangent> Tangents,RestTangents;
  };
  // Only the active inspection duplicate can share these deformations.
  TWeakObjectPtr<UProceduralMeshComponent> Cloth,Twin;
  TArray<FSection> Layers;
  FVector RestCenter=FVector::ZeroVector;
  double RestRadius=0.;
  FVector2f Nodes[Count]{},Speed[Count]{};
  float LastTurn=0,Step=0,Tail=0,Max=0;
  bool InMotion=false;
  int32 Orders=0;
  void Set(UProceduralMeshComponent& Mesh,float Turn);
  void Solve(float S,float Dt,float Turn);
  void Frame(float Time,float Dt,float Turn,bool Enabled);
 };
}
