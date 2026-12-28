#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Strato
{
inline bool Classic()
{
    static const bool Original=FParse::Param(FCommandLine::Get(),TEXT("ClassicStrato"));
    return Original;
}
inline const TCHAR* Path(int32 Region)
{
    const TCHAR* const Tiles[]={
        TEXT("/Game/Finish/T_Str_Celeste.T_Str_Celeste"),
        TEXT("/Game/Finish/T_Str_Ember.T_Str_Ember"),
        TEXT("/Game/Finish/T_Str_Rime.T_Str_Rime"),
        TEXT("/Game/Finish/T_Str_Lichen.T_Str_Lichen")
    };
    return Tiles[FMath::Clamp(Region,0,3)];
}
inline FLinearColor Finish(int32 Region)
{
    // Mean lightness, slope strength, metal fraction.
    static const FLinearColor Settings[]={
        {.524f,.92f,.18f},{.516f,.92f,.31f},
        {.630f,.92f,.045f},{.530f,.92f,.084f}
    };
    return Settings[FMath::Clamp(Region,0,3)];
}
}
