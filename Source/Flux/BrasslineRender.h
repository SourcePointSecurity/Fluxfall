#pragma once
#include "CoreMinimal.h"
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// Rendering state is transient. Ammo, aim and hit credit all belong to FBrassline.
struct FBrasslineRig
{
    TWeakObjectPtr<UProceduralMeshComponent> Drive;
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[5];
    int32 Model=INDEX_NONE,Stage=INDEX_NONE,Mode=INDEX_NONE;
    bool Bound[4]{},Visible[4]{},Fresh=false;
    float Cradle=0,Stroke=0,PreviousAngle=0,StopAngle=0,Travel=.1f,Age=1.f,LastReload=0;
    bool Active()const{return Model>=43&&Model<=46;}
    static bool IsEmitter(int32 Id,FColor Color);
    void Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action,UMaterialInstanceDynamic* Lamp);
    void Restore(AField& F)const;
    void Shot(AField& F,int32 NewMode);
    void Pose(AField& F,float ReloadAlpha,float Delta);
    void ReloadPose(AField& F,float Dip)const;
    void Pull(AField& F,float Finger)const;
};
#if !UE_BUILD_SHIPPING
void FluxBrassArtTrial(AField& F,float Previous);
#endif
