#pragma once
#include "CoreMinimal.h"
#include "WitnessOptic.h"

class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;

namespace VanguardVisual
{
constexpr int32 Count=21;
struct FRig
{
    UProceduralMeshComponent* Part[Count]{};
    TWeakObjectPtr<UMaterialInstanceDynamic> Iris,Arms;
    int32 Tier=0,Style=0,Light=INDEX_NONE,Rank=0;
    FVector Position=FVector::ZeroVector;
    float Bearing=0;
    int32 Triangles[2]{},Sections[2]{};
    float Walk=0,Step=0,Prepare=0,Recover=0,Recoil=0,Run=0,Flinch=0,Heal=0;
    FVector Sockets[2]{};
    bool Started=false;
    WitnessOptic::FHit Precision;
    UProceduralMeshComponent* Leaf[2]{};
    bool Witness=false;
};
bool ClassicWitness();
bool Bind(AField& F,FHostile& B);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
FVector Muzzle(const FHostile& B);
FVector Tip(const FHostile& B,int32 Index);
}
