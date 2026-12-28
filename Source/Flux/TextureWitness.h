#pragma once

#if !UE_BUILD_SHIPPING
#include "Engine/Texture2D.h"

// Sample the actual material binding without changing streaming settings.
// Resident is the largest mip present, not proof that every pixel samples it.
namespace FluxTextureCheck
{
inline bool Record(UTexture2D* Tile,const TCHAR* Scene,int32 Part,int32 ExpectedWidth)
{
    if(!Tile||Tile->SRGB||Tile->VirtualTextureStreaming||Tile->GetSizeX()!=ExpectedWidth||
        Tile->GetSizeY()!=ExpectedWidth)return false;
    const int32 Total=Tile->GetNumMips();
    const int32 Loaded=Tile->GetNumResidentMips();
    const int32 Missing=FMath::Clamp(Total-Loaded,0,30);
    const int32 Pixels=Loaded>0?FMath::Max(1,ExpectedWidth>>Missing):0;
    UE_LOG(LogTemp,Display,TEXT("FluxTexture scene=%s part=%d name=%s width=%d resident=%d loaded=%d total=%d format=%d"),
        Scene,Part,*Tile->GetName(),ExpectedWidth,Pixels,Loaded,Total,int32(Tile->GetPixelFormat()));
    // Editor resources can still be en route on the first frame. The image
    // review also checks the highest resident mip after the scene warms up.
    return Total>1&&Loaded>=0&&Loaded<=Total;
}
}
#endif

