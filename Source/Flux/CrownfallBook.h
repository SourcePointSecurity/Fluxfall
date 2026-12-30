#pragma once
#include "CoreMinimal.h"
#include "CrownfallBook.generated.h"

// A commission is written only by an ordinary Expedition signing. Older saves
// have an empty commission and keep their route until the next fork.
USTRUCT()
struct FFluxAstralLog
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) int32 Hall=0;
 UPROPERTY(SaveGame) int32 Seed=0;
 UPROPERTY(SaveGame) int32 Lane=0;
 UPROPERTY(SaveGame) int32 Paid=0;
 UPROPERTY(SaveGame) int32 Stars=0; // six independent 4-bit tracks
};
