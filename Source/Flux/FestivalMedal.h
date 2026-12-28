#pragma once
#include "CoreMinimal.h"

class UCanvas;

namespace FestivalMedal
{
    // Activity = Dungeon, Summit, Redoubt, Last Signal, Passage, Theatre, Estuary (0..6).
    // Stamps = 0 for an outline, 1 for the first win, 2 for the upgraded prize.
    // Center and Diameter are in canvas pixels, including both pennants.
    // Pass a negative Age for stills or elapsed award seconds for a single celebration.
    // Reduced motion skips the celebration. False means the caller can use its own fallback.
    bool Draw(UCanvas* Canvas,FVector2D Center,float Diameter,int32 Activity,int32 Stamps,float Age,bool Reduced);
}
