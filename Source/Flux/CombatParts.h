#pragma once
#include "CoreMinimal.h"

namespace CombatParts
{
// Game thread. Returns the original .tri bytes, including for loose fallback.
bool Read(const FString& Name,TArray<uint8>& Bytes);
}
