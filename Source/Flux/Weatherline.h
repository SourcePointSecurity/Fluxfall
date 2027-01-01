#pragma once
#include "CoreMinimal.h"
#include "GroundPet.h"

class AField;
struct FTraceCanvas;

// Owned by the current sector, never serialized. Contact sampling can
// only submit a decal or cue, never move an actor or mutate movement state.
struct FWeatherline
{
    GroundPet::FHeels Heels;
    void Reset();
    void Tick(AField& F);
private:
    TSharedPtr<FTraceCanvas> Canvas;
#if !UE_BUILD_SHIPPING
    friend void FluxWeatherlineTrial(AField&,float);
    friend void FluxPetEscortTrial(AField&,float);
#endif
};
