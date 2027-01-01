#pragma once
#include "CoreMinimal.h"

class AField;
class UProceduralMeshComponent;
struct FHostile;

namespace BreakshoreSignals
{
struct FCast;
// The enemy owns one short-lived cast. The projected mark has no tick,
// collision, nav, or save state. The old launch path is still the fallback.
bool Enabled(const TCHAR* Command);
void Begin(AField& F,FHostile& B);
void Step(AField& F,FHostile& B);
void Critical(AField& F,FHostile& B);
bool Release(AField& F,FHostile& B);
void Drop(FHostile& B);
const TCHAR* Hint(const FHostile& B);

#if !UE_BUILD_SHIPPING
struct FProbe
{
    FVector Pad{},Exit{},Ring[3]{};
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    int32 Draws=0,Triangles=0;
    bool Cut=false,Safe=false;
};
bool Inspect(AField& F,FHostile& B,FProbe& Probe);
void Trial(AField& F,float Previous);
#endif
}
