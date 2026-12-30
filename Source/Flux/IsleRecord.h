#pragma once
#include "CoreMinimal.h"
#include "IsleRecord.generated.h"

USTRUCT()
struct FBrassChart
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) int32 Hall=0;
 UPROPERTY(SaveGame) int32 Track=0;
 UPROPERTY(SaveGame) int32 Target=-1;
 UPROPERTY(SaveGame) int32 PaidWave=0;
 UPROPERTY(SaveGame) int32 Captures=0;
 UPROPERTY(SaveGame) int32 Seen=0;
 UPROPERTY(SaveGame) int32 Breaks=0;
 UPROPERTY(SaveGame) int32 Flawless=0;
 // Three six-bit ledgers. The Heart code uses a one-based variant id.
 UPROPERTY(SaveGame) int32 Tokens=0;
 UPROPERTY(SaveGame) int32 Heart=0;
 UPROPERTY(SaveGame) int32 Pin=-1;
};
