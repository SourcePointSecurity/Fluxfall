#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
class UTexture2D;
class UMaterialInterface;
class UMaterialInstanceDynamic;

namespace FluxLacquer
{
// Each assembly shares one local-space swatch. Moving components keep the
// texture fixed on their surface. Lower enemy tiers retain their cheap paint.
struct FPanel
{
    UMaterialInterface* Parent = nullptr;
    bool Wardrobe=false;
    explicit FPanel(const FString& Model);
    UMaterialInstanceDynamic* Apply(UProceduralMeshComponent* Part, FColor Swatch,
        const TArray<FVector>& Normals,TArray<FProcMeshTangent>& Basis) const;
};
FVector Coating(FColor Swatch);
UTexture2D* Detail();
}

