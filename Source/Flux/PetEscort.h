#pragma once
#include "CoreMinimal.h"
class AField;
struct FEscortRuntime;

// Cosmetic follower. No save data, input bindings, nav writes or damage.
struct FPetEscort
{
    void Reset(AField& F);
    void Tick(AField& F,float Dt);
    // Located on the actual posed rig. Zero means use the eye-side fallback.
    // The combat owner must still validate the muzzle-to-target segment.
    FVector Source(const AField& F)const;
private:
    TSharedPtr<FEscortRuntime> State;
#if !UE_BUILD_SHIPPING
    friend void FluxPetEscortTrial(AField&,float);
#endif
};
