#pragma once
#include "CoreMinimal.h"

class AField;
namespace Counterpoint
{
struct FScene;
// Effects only. School IDs run from 0 (Chain Lightning) to 7 (Sun Lens).
// Equal IDs draw the same element on both sides of the burst.
bool Impact(AField& F,FVector Point,int First,int Last);
bool React(AField& F,FVector Point,int First,int Last);
void Mark(AField& F);
void Tick(AField& F,float Delta);
void Clear(TSharedPtr<FScene>& Scene);
struct FCounters { int Pairs=0,Hits=0,Marks=0,Quads=0,Peak=0; bool Live=false; };
FCounters Stats(const AField& F);
}
