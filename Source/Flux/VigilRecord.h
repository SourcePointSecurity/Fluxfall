#pragma once
#include "CoreMinimal.h"
#include "VigilRecord.generated.h"

USTRUCT()
struct FVigilRecord
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) int32 Hall=0;
 UPROPERTY(SaveGame) int32 Threat=0;
 UPROPERTY(SaveGame) int32 Aid=0;
 UPROPERTY(SaveGame) int32 Cleared=0;
 UPROPERTY(SaveGame) int32 Counters=0;
 UPROPERTY(SaveGame) int32 Seals=0;
 UPROPERTY(SaveGame) int32 Lost=0;
 UPROPERTY(SaveGame) int32 Paid=0;
 UPROPERTY(SaveGame) int32 Wins=0;
 UPROPERTY(SaveGame) int32 Best=0;
 UPROPERTY(SaveGame) int32 Peak=0;
 UPROPERTY(SaveGame) int32 Crowns=0;
};
