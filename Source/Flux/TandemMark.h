#pragma once
#include "CoreMinimal.h"
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

namespace TandemMark
{
struct FDisplay
{
    void Pose(AField& F,int32 Model,int32 Hand,float Reload,float Spell,float Inspect);
    void Restore(const AField& F,bool Show)const;
#if !UE_BUILD_SHIPPING
    int32 Worn()const{return Loaded?Variant:INDEX_NONE;}
    UProceduralMeshComponent* Part(int32 Id)const;
#endif
private:
    TWeakObjectPtr<UProceduralMeshComponent> Plates[2];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[2];
    int32 Variant=INDEX_NONE;
    int32 Bright=INDEX_NONE;
    bool Loaded=false,Exposed=false;
    void Fit(AField& F,int32 Choice);
};
}
