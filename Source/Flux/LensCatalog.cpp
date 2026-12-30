#include "FluxGlassHUD.h"

namespace FluxGlass
{
const TCHAR* Name(int Id)
{
    static const TCHAR* const Text[]={TEXT("Factory"),TEXT("Open iron"),TEXT("Reflex"),TEXT("Dot"),
        TEXT("Scout"),TEXT("Rangefinder"),TEXT("Night prism"),TEXT("Marksman"),TEXT("Sniper")};
    static_assert(UE_ARRAY_COUNT(Text)==Count+1);
    return Text[Safe(Id)];
}
const TCHAR* Description(int Id)
{
    static const TCHAR* const Text[]={
        TEXT("Receiver zoom and standard sight"),
        TEXT("1.05 / 1.45x   Open rear notch"),
        TEXT("1.25 / 1.85x   Wide view for tracking"),
        TEXT("1.4 / 2.3x   Fine point for close shots"),
        TEXT("1.8 / 3.4x   Chevron for quick aim"),
        TEXT("2.1 / 4.5x   Live distance in meters"),
        TEXT("1.6 / 3.2x   Cool rim and bright center"),
        TEXT("2.6 / 5.5x   Fine cross and distance"),
        TEXT("3.5 / 8x   Long scope and distance")
    };
    static_assert(UE_ARRAY_COUNT(Text)==Count+1);
    return Text[Safe(Id)];
}
const TCHAR* Reticle(int Id)
{
    static const TCHAR* const Text[]={TEXT("Factory"),TEXT("Post"),TEXT("Arc"),TEXT("Pin"),
        TEXT("Chevron"),TEXT("Ladder"),TEXT("Diamond"),TEXT("Cross"),TEXT("Mil grid")};
    static_assert(UE_ARRAY_COUNT(Text)==Count+1);
    return Text[Safe(Id)];
}
const TCHAR* Tint(int Id)
{
    static const TCHAR* const Text[]={TEXT("Factory"),TEXT("Crimson"),TEXT("Gold"),TEXT("Mint"),
        TEXT("Cyan"),TEXT("Blue"),TEXT("Violet"),TEXT("Rose"),TEXT("White")};
    static_assert(UE_ARRAY_COUNT(Text)==Count+1);
    return Text[Safe(Id)];
}
}
