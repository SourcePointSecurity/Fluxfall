#pragma once
#include "CoreMinimal.h"
class AField;
struct FHostile;

namespace FurnacebackVisual
{
struct FRig;
bool Bind(AField& F,FHostile& B);
bool IsBound(const FHostile& B);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
void Release(FHostile& B);
// Slot 0 forehead, 1 left vent (-Y), 2 right vent (+Y), 3 chest, 4 hip, 5 belly.
bool Body(const FHostile& B,int32 Slot,FVector& At,float& Radius);
// Slot 0 trunk muzzle, 1 left shock port (-Y), 2 right shock port (+Y).
FVector Tip(const FHostile& B,int32 Side);
}
