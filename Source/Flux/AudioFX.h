#pragma once
#include "CoreMinimal.h"
class UWorld;
class UAudioComponent;

// 0–6 weapon report, 7 hit, 8 kill, 9 damage, 10 heal, 11 nova, 12 reload, 13 unlock, 14 hostile shot
// 34 updraft, 35 landing, 36 field kite, 37 kite pulse
// 38 bow, 39 slug, 40 coil, 41 disc, 42 charge, 43 bank
UAudioComponent* FluxSound(UWorld* World, int32 Id);
UAudioComponent* FluxSoundAtGain(UWorld* World,int32 Id,float Gain);

// Reach sets the outer attenuation radius, in cm. A room loop belongs to
// its scene owner and is fed from the game thread even when its motion pauses.
class AActor;
class USoundWaveProcedural;
UAudioComponent* FluxWorldSound(UWorld* World, int32 Id, FVector Location, float Gain=.58f, float Reach=4300.f);
struct FFluxRoomLoop
{
    TWeakObjectPtr<USoundWaveProcedural> Voice;
    int32 Cue=INDEX_NONE;
    void Begin(AActor* Anchor,int32 Id,FVector Location,float Gain,float Reach);
    void Feed();
};
