#pragma once
#include "FurnacebackVisual.h"
#include "FurnacebackDrive.h"

class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
namespace FurnacebackVisual
{
struct FRig
{
    TWeakObjectPtr<UProceduralMeshComponent> Piece[FurnacebackDrive::Count];
    TWeakObjectPtr<UMaterialInstanceDynamic> Signal[6];
    int32 Stamp[6]{INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
    FVector Center[6]{},Mouth[3]{};
    float LastYaw=0,Clock=0,Course=0,Recover=0,Chimney=0;
    FPursuitState Previous;
    bool Low=false,Posed=false;
    int32 Stack=0;
};
}
