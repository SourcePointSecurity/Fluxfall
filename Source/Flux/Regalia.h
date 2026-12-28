#pragma once
#include "CoreMinimal.h"
struct FHostile;

// Three legacy wardens share the standard six-component rig. No new handles
// are needed for collision, death, pooling, or the existing limb animation.
namespace Regalia
{
bool Classic();
bool Bind(FHostile& B);
void Tell(FHostile& B,float Windup,float Strike,float Flash);
}
