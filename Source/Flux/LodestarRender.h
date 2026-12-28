#pragma once
#include "CoreMinimal.h"
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// Animation-only state. The authority for shots and hits lives in FLodestar.
struct FLodestarRig
{
    int32 Model=INDEX_NONE;
    TWeakObjectPtr<UProceduralMeshComponent> Drive;
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[6];
    bool Visible[4]{};
    bool Fresh=false;
    float PrevSpin=0,Spin=0,Duration=.12f,Elapsed=1.f;
    float Stroke=0,Cradle=0;
    int32 LastStage=INDEX_NONE;
    bool Active()const{return Model>=39&&Model<=42;}
    void Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action,UMaterialInstanceDynamic* Signal);
    void Restore(AField& F)const;
    void Shot(AField& F);
    void Pose(AField& F,float T,float Delta);
    void ReloadPose(AField& F,float Dip)const;
};
#if !UE_BUILD_SHIPPING
void FluxLodestarArtTrial(AField& F,float Previous);
#endif
