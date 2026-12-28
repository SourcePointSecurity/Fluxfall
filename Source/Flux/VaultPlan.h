#pragma once
#include "CoreMinimal.h"
class UWorld;

// Dungeon index first, chamber index second. Every point is a world-space
// floor point, in centimetres. Goal[1] sits on a 360 cm raised gallery.
namespace VaultPlan
{
constexpr int32 Count=9;
constexpr int32 Stations=3;
constexpr int32 Resolve(int32 Dungeon,int32 Room)
{
    return Dungeon>=0&&Dungeon<3&&Room>=0&&Room<3?Dungeon*3+Room:-1;
}
constexpr bool Valid(int32 Id){return Id>=0&&Id<Count;}
struct FRoom
{
    int32 Dungeon=-1,Room=-1;
    FVector Goal[Stations]{};
    FVector Chest{};
    FVector Guard[2]{};
    FVector Exit{};
};
// Returns the dungeon title when Room<0. Invalid positive IDs return empty.
FString Name(int32 Dungeon,int32 Room=-1);
const FRoom* Get(UWorld* World);
// Visual feedback follows the activity snapshot. The caller owns all saves,
// rewards and progression. Do not retain the room pointer across travel.
void Set(UWorld* World,int32 Completed,bool ChestClaimed,bool ExitReady,int32 Lamps=-1,int32 Goal=-2);
}
