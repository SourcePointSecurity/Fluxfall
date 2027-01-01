#pragma once
#include "CoreMinimal.h"

class AActor;
class AField;
class UWorld;
class UProceduralMeshComponent;

namespace BreakshoreLandmarks
{
void Assemble(AActor* Owner,int District,int Climate,int Coast,int Weather);
#if !UE_BUILD_SHIPPING
struct FAudit
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh[2];
    int Sections=0,Triangles=0,Surfaces[5]{};
    int64 Bytes=0,LibraryBytes=0;
    double Height=0.,BuildMs=0.;
};
bool Inspect(UWorld* World,FAudit& Status);
void Trial(AField& F,float Previous);
#endif
}
