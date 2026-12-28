#pragma once
#include "CoreMinimal.h"
#include "TandemRecord.generated.h"

// The active orders are tied to the exact Summit contract, including the
// pre-win ledger. Only completed team attacks advance these counters.
USTRUCT()
struct FTandemRecord
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) int32 Sector=0;
 UPROPERTY(SaveGame) int32 Venue=-1;
 UPROPERTY(SaveGame) int32 Risk=0;
 UPROPERTY(SaveGame) int32 Target=-1;
 UPROPERTY(SaveGame) int32 Prior=0;
 UPROPERTY(SaveGame) int32 Clears=0;
 UPROPERTY(SaveGame) TArray<int32> Won;
 UPROPERTY(SaveGame) TArray<int32> Best;
};
