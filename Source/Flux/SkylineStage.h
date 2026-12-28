#pragma once
#include "CoreMinimal.h"
#include "SkylineCourse.h"
#include "SkylinePass.h"

class AActor;
class UProceduralMeshComponent;

namespace SkylineStage
{
bool Classic();
struct FDisplay
{
    // No world map, independent actor or timers. Registered components are
    // owned and released by the same arena owner as Nightglass.
    TWeakObjectPtr<UProceduralMeshComponent> Pieces[SkylineCourse::Count];
    int32 Climate=INDEX_NONE,District=0,Mood=0;
    bool Shifted=false;
    SkylineCourse::FPass Passage;
    double Last=0,Clock=0;
    bool Present()const{return Climate!=INDEX_NONE;}
    void Install(AActor* Owner,int32 Zone,int32 Plan,int32 Weather,bool Split);
    void Advance(double Time);
private:
    void Rollback();
    void Apply();
};
}
