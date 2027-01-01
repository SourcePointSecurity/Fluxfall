#pragma once
#include "CoreMinimal.h"

class AActor;
class AField;
class UWorld;
class UProceduralMeshComponent;

namespace BreakshoreVista
{
struct FDisplay;
TSharedPtr<FDisplay> Assemble(AActor* Owner,int District,int Climate,int Coast);
void Advance(const TSharedPtr<FDisplay>& View,double Time,float Wind);
#if !UE_BUILD_SHIPPING
const FDisplay* Probe(UWorld* World);
struct FStatus
{
    int District=-1,Flight=-1,MeshCount=0,Triangles=0,Fliers=0,Palette=0;
    double Travel=0.,Swing=0.;
    bool Suspended=false;
    TWeakObjectPtr<UProceduralMeshComponent> Emblem;
};
bool Inspect(const FDisplay* View,FStatus& Status);
void Trial(AField& F,float Previous);
#endif
}
