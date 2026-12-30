#pragma once
#include "CoreMinimal.h"
#include "FieldLife.h"

class AField;
struct FHostile;
namespace Ironfold {
struct FRig;
// Requires a root component with the actor's world pose already assigned.
// Kind 4 is the treaded gun carrier, 5 the split-wheel blade fighter.
// Paint 0..3. Failure leaves B and its current rig intact.
bool Bind(AField& F,FHostile& B,int Kind,int Paint,bool Far);
void Pose(AField& F,FHostile& B,const FluxLife::FFrame& Frame);
FVector Muzzle(const FHostile& B);
FVector Lens(const FHostile& B);
FVector Chest(const FHostile& B);
FVector Pelvis(const FHostile& B);
void Scatter(AField& F,const FHostile& B);
} // namespace Ironfold
