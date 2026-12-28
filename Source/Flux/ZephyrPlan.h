#pragma once
#include "CoreMinimal.h"
#include "ZephyrCards.h"

class UWorld;
class AActor;

namespace Zephyr
{
struct FSite
{
    int32 Id=INDEX_NONE; // 0..11, global district First + Id
    int32 Region() const {return Id/4;} // 0 pearl, 1 kite, 2 copper
    FVector Seal[3]{}; // airborne centers at Z=678, each 166 cm above a broad walkable floor
    FVector Launch{},Land{}; // feet at Z=512, 160 cm before and 240 cm after the lips
    FVector Hero{}; // floor=0, axis of the primary wind machine
    TWeakObjectPtr<AActor> SoundAnchor;
    int32 CollectedMask=0;
    static constexpr int32 Gap=576, Deck=512;
};
// Reapply on entry and after credit. Only the low three bits affect visuals.
// Suggested collect test: nearby capsule center within 125 cm horizontally,
// 52 cm vertically while above a gallery (feet >= Deck+38). All specs can
// reach every gyre by the ramps and a plain jump. No forced launch or gap.
void Mark(UWorld* World,int32 CollectedMask);
}
// Owned by the district. Reacquire after every sector transition.
const Zephyr::FSite* FluxZephyr(UWorld* World);
