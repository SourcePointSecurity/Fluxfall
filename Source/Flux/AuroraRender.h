#pragma once
#include "CoreMinimal.h"
#include "AuroraMotion.h"
class AField;
class UFluxSave;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

struct FAuroraRig
{
    TWeakObjectPtr<UProceduralMeshComponent> Drive;
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[7];
    AuroraMotion::FDrive Movement;
    int32 Model=INDEX_NONE,Stage=INDEX_NONE,SignatureZone=INDEX_NONE;
    bool Instrument=false;
    bool Bound[6]{},Visible[6]{};
    float Cradle=0,Stroke=0;
    bool Active()const{return AuroraBook::Handles(Model);}
    static int32 Identify(const FString& Key);
    static bool IsEmitter(int32 Receiver,FColor Ink);
    static const TCHAR* InstrumentPreview(const UFluxSave& Profile,int32 GunId);
    static const TCHAR* Unique(int32 GunId);
    void Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action,UMaterialInstanceDynamic* Lamp);
    void Restore(AField& F)const;
    void Pose(AField& F,float ReloadAlpha,float Delta);
    void ReloadPose(AField& F,float Dip)const;
    void Pull(AField& F,float Finger)const;
    void Shot(AField& F,float Strength=1.f,bool Bonus=false,bool Clear=true);
    FVector Tip(const AField& F)const;
};
#if !UE_BUILD_SHIPPING
void FluxBeaconArtTrial(AField& F,float Previous);
void FluxAuroraArtTrial(AField& F,float Previous);
#endif
