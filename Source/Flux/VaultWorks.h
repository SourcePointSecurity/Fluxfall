#pragma once
#include "VaultPlan.h"
#include "VaultMotion.h"
#include "AudioFX.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class AField;

namespace VaultPlan
{
struct FSetting
{
    FRoom Plan;
    FVector Machine{};
    double ChestYaw=0.;
    TArray<FTransform> Stacks,Carvings,Branches,Headers,Murals,Ornaments;
};
struct FBackdrop;
struct FWorks
{
    FRoom Plan;
    FMotion Motion;
    TSharedPtr<FBackdrop> Scenery;
    FFluxRoomLoop Loop;
    FVector Machine;
    double ChestYaw=0.;
    int32 Sections=0,Parts=0;
    bool Loaded=true;
    int32 OldDone=-1,OldFocus=-2;
    bool OldGate=false,LidSettled=false,GateSettled=false;
    TWeakObjectPtr<UProceduralMeshComponent> Mechanism[3],Plaques[3],Creases[3],Lid,Doors[2];
    TWeakObjectPtr<UMaterialInstanceDynamic> Keys[3],DoorLamp;
    void Build(AActor* Owner,const FSetting& Set);
    void Advance(UWorld* World,float Dt);
};
FWorks* Locate(UWorld* World);
}
void FluxVaultWorldTrial(AField& F,float Previous);
