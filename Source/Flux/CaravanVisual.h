#pragma once
#include "CoreMinimal.h"

class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FHostile;

namespace CaravanVisual
{
constexpr int32 Capacity=18;
struct FRig
{
    UProceduralMeshComponent* Part[Capacity]{};
    TWeakObjectPtr<UMaterialInstanceDynamic> Iris,Tools;
    int32 Kind=0,Count=0,Tier=0,Triangles[2]{},Sections[2]{},Near[Capacity]{};
    int32 LastFace=INDEX_NONE,LastTool=INDEX_NONE;
    float Step=0,Walk=0,Heading=0,PrevTell=0,PrevStrike=0,PrevBroken=0,PrevHurt=0;
    FVector Previous=FVector::ZeroVector;
    FVector Ports[2]{};
    bool Posed=false;
};
bool Bind(AField& F,FHostile& B);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
// Left/right world-space emitter from the last pose. No input or damage ownership.
FVector Tip(const FHostile& B,int32 Side=0);
}
