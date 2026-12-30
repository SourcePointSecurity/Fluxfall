#pragma once
#include "CoreMinimal.h"

struct FHostile;
class UProceduralMeshComponent;

namespace WildhuntVisual::Forge
{
void Plate(UProceduralMeshComponent& Mesh);
void Attach(FHostile& B);
void Animate(FHostile& B,float Dt,float Walk,float Draw,float Kick,float Hurt,bool Projecting,const FVector& Target);
void Retire(FHostile& B);
float Intensity(const FHostile& B,float Wanted);
}
