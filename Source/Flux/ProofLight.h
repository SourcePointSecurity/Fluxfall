#pragma once
#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace FluxLight
{
    enum : int32 { Trim=1, Surface=2, Skyline=4 };
    inline int32 Mask()
    {
        constexpr int32 Approved=7;
        static const bool UseClassic=FParse::Param(FCommandLine::Get(),TEXT("ClassicLighting"));
        if(UseClassic)return 0;
#if UE_BUILD_SHIPPING
        return Approved;
#else
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxLightOriginal"))) return 0;
        int32 Value=Approved;
        FParse::Value(FCommandLine::Get(),TEXT("FluxLightMask="),Value);
        return Value>=0 && Value<=7 ? Value : 0;
#endif
    }
}
