#pragma once
#include "CoreMinimal.h"

class AField;
struct FHostile;
struct FSupply;

namespace ScopeGoals
{
// All points use the same world coordinates as the chart. Priority marks
// the current destination. Secondary markers can fall off the edge.
enum class ERole:uint8 { Waypoint, Mission, Defend, Exit, Supply, Jump, Gear, FirstAid };
struct FGoal
{
    FVector Pos;
    ERole Role;
    bool Priority;
};
using FGoals=TArray<FGoal,TInlineAllocator<12>>;
void Gather(const AField& F,FGoals& Out);
bool Contact(const FHostile& Bot);
bool Available(const AField& F,const FSupply& Item);
#if !UE_BUILD_SHIPPING
bool CheckAid(AField& F);
#endif
int Check();
}
