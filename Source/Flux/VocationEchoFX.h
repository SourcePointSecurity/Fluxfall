#pragma once
#include "CoreMinimal.h"

class AField;
struct FPathCast;
namespace FluxEncore
{
 // Call once when the player executes an unlocked follow-up. The field's
 // existing FX pools own all short-lived strokes and cull distant detail.
 void Animate(AField& F,const FPathCast& S,int Step,const FVector& At);
}
