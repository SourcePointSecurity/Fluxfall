#pragma once

#include "CoreMinimal.h"
#include "DungeonRecord.generated.h"

// One independent, bounded checkpoint per destination. Claim numbers come
// from DungeonReceipts so the prize and the next route share a single ledger.
USTRUCT()
struct FDungeonRecord
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) int32 Run=0;
 UPROPERTY(SaveGame) int32 Chamber=0;
 UPROPERTY(SaveGame) int32 Grade=0;
 UPROPERTY(SaveGame) int32 Keys=0;
 UPROPERTY(SaveGame) int32 Foes=0;
 UPROPERTY(SaveGame) int32 Cabinets=0;
 UPROPERTY(SaveGame) int32 Falls=0;
 UPROPERTY(SaveGame) int32 Stamps=0;
};
