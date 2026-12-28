#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;

namespace AtlasRidge
{
    // Called only on assembled, unregistered static mountain and terrace meshes.
    void Shade(UProceduralMeshComponent& Mesh,int32 Climate,bool Mountain);
}
