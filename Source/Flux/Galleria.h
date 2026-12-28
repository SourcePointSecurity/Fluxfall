#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;
namespace Galleria
{
enum class EShell:uint8 { Studio,Shop,Terminal,Atrium,Drift,Line,Tide,Wind,Hangar,Depot,Tram };
enum class EKit:uint8 { Zenith,Kiln,Haven,Arbour };
struct FSite
{
    EShell Shell;
    EKit Kit;
    FVector Base;
    double Yaw,Height;
    int32 Floors;
};
struct FBlocks
{
    TArray<FSite> Sites;
    void Add(EShell S,EKit K,const FVector& P,double A,double H,int32 Floors=0) { Sites.Add(FSite{S,K,P,A,H,Floors}); }
    void Build(AActor* Owner) const;
};
bool Classic();
void FitConcourse(AActor* Owner,FVector Base,double Yaw,int32 PlanId,bool Major);
bool UseBreadcrumbs();
void RelayArtwork(UProceduralMeshComponent* Pad);
void RelayApproach(UProceduralMeshComponent* Pad,double RangeSq);
void StationThresholds(AActor* Owner,const FVector& Base,double Yaw,bool Major);
EKit Region(int32 District);
const TArray<FSite>* Probe(UWorld* World);
}

