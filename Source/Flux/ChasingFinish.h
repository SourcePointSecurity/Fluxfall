#pragma once
#include "CoreMinimal.h"
class AField;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

namespace FluxChasing
{
 // Non-emissive slots follow the shared blade / fitting swatch order.
 bool Coat(UProceduralMeshComponent* Mesh,int32 Section,FLinearColor Color,int32 Swatch);
 struct FMonitor
 {
  TWeakObjectPtr<UMaterialInterface> Receiver;
  TWeakObjectPtr<UMaterialInstanceDynamic> Ink;
  int32 Model=INDEX_NONE,Shots=0,Capacity=0;
  float Probe=0,Impulse=0,Near=0;
  bool Covered=false,Loading=false;
  void Tick(AField& F,float Dt,int32 Family,double Length,double Height);
 };
}
