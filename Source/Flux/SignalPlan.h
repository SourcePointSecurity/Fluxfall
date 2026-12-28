#pragma once
#include "CoreMinimal.h"
class UWorld;
class AField;

// The Last Signal. Original fixed quest geography, never a campaign card.
// Coordinates in cm. Use floor positions for every point except Glass.
// Layers 0, 1, 2 are the garden, cloister and lantern. A ramp is reversible.
namespace SignalPlan
{
struct FSpan
{
    FVector Low{},High{};
};
struct FSite
{
    FVector Arrival{0,0,0},Escape{8440,-1040,1024};
    FVector Landing[3]={{0,0,0},{3232,0,512},{7450,-1920,1024}};
    FVector Goal[3]={{1430,0,0},{3968,0,512},{9090,0,1024}};
    FVector Secret[3]={{2120,3660,0},{4608,-3072,512},{9250,1180,1024}};
    FVector Spawn[6]={{2950,-1024,0},{3280,1024,0},{3584,-1990,512},{4340,1850,512},{7936,-1060,1024},{7936,1060,1024}};
    FVector Boss{8360,0,1024},Glass{9910,0,2524};
    TArray<FSpan> Ramps;
    TArray<FVector> Tiles; // elevated walkable 1024 cm squares at top Z
};
// Read returns null outside this venue. Do not cache references over travel.
const FSite* Read(UWorld* World);
FVector Focus(UWorld* World); // normalized outgoing optical axis, zero off site
void Set(UWorld* World,int32 Completed,int32 SecretsMask,bool Lit);
}
#if !UE_BUILD_SHIPPING
void FluxSignalViews(AField& F,float Previous);
#endif
