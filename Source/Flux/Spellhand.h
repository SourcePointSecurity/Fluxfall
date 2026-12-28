#pragma once
#include "CoreMinimal.h"
#include "SpellhandMotion.h"

class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

namespace Spellhand
{
bool Classic();
// Display only. A successful cast records a channel. The ordinary hand
// solve owns cancellation, finger reach, magazine exchanges and handedness.
struct FDisplay
{
    void Cue(int32 Value){Channel=Value;}
    void Reset();
    void Hide()const;
    void Pose(AField& Field,int32 Gesture,int32 Style,bool Paired,float Remaining,
              FVector& Wrist,FQuat& Rotation,UProceduralMeshComponent* Digit);
#if !UE_BUILD_SHIPPING
    const UProceduralMeshComponent* Part(int32 I)const;
    int32 Loads()const{return Built;}
    int32 Intent()const{return Channel;}
#endif
private:
    TWeakObjectPtr<UProceduralMeshComponent> Mesh[Pieces];
    TWeakObjectPtr<UMaterialInstanceDynamic> Light[Pieces];
    int32 Channel=INDEX_NONE,StyleKey=INDEX_NONE,PowerKey=INDEX_NONE,ShadeKey=INDEX_NONE;
    bool Ready=false;
#if !UE_BUILD_SHIPPING
    int32 Built=0;
#endif
    bool Prepare(AField& Field,int32 Style);
};
}
