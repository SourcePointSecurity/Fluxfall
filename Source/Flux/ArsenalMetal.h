#pragma once
#include "ArsenalBook.h"
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace ArsenalMetal
{
// Local projected UVs remain fixed on the moving springs and scales.
// The last three dies are reserved for the twelve hand weapon families.
inline UTexture2D* Die(int32 Index)
{
    static const TCHAR* const Keys[]={
        TEXT("Bell"),TEXT("Ivy"),TEXT("Coal"),TEXT("Nacre"),TEXT("Astral"),
        TEXT("Knot"),TEXT("Flint"),TEXT("Wing")
    };
    constexpr int32 Size=UE_ARRAY_COUNT(Keys);
    static TWeakObjectPtr<UTexture2D> Cached[Size];
    static bool Missing[Size]{};
    static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicAtelier"));
    if(Index<0||Index>=Size||Missing[Index]||Classic)return nullptr;
    if(!Cached[Index].IsValid()){
        const FString Path=FString::Printf(TEXT("/Game/Finish/T_Atelier_%s.T_Atelier_%s"),Keys[Index],Keys[Index]);
        auto* Texture=LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_Quiet|LOAD_NoWarn);
#if WITH_EDITOR
        if(Texture)Texture->BlockOnAnyAsyncBuild();
#endif
        if(!Texture||Texture->GetSizeX()!=2048||Texture->GetSizeY()!=2048||Texture->SRGB){
            UE_LOG(LogTemp,Display,TEXT("Atelier etching unavailable for %s, using workshop grain"),Keys[Index]);
            Missing[Index]=true;
            return nullptr;
        }
        Texture->bForceMiplevelsToBeResident=true;
        Cached[Index]=Texture;
    }
    return Cached[Index].Get();
}
inline UTexture2D* Family(int32 Model)
{
    return Arsenal::Handles(Model)?Die(Arsenal::Design(Model).House):nullptr;
}
}
