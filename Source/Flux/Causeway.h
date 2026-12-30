#pragma once
#include "CoreMinimal.h"
#include "CausewayRules.h"

class AActor;
class AField;
class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UWorld;

namespace Causeway
{
struct FPlan
{
    int Id=INDEX_NONE;
    FVector Bells[3]{};
    double Yaw[3]{};
    int Region()const{return Id/6;}
    bool Active()const{return Id>=0&&Id<Total;}
};

// Owned by one district. Mesh components belong to the yard actor, so
// deleting a world or returning to the title cannot orphan a particle field.
struct FCourts
{
    FPlan Sites;
    FRun Run;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Light[3];
    TWeakObjectPtr<UProceduralMeshComponent> Wheels[3];
    int ArtParts=0;
    TWeakObjectPtr<UMaterialInstanceDynamic> Hue[3];
    TArray<FTransform> Stamps;
    double Clock=0.,NextUpdate=0.;
    int LastMask=-1;
    void Start(AActor* Owner,const FPlan& Plan);
    void Advance(UWorld* World,float Dt);
    void Touch(AField& Field);
    FString Status(int Kills)const;
};
FCourts* Find(UWorld* World);
void Visit(AField& Field);
}
