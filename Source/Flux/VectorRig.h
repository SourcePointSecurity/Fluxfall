#pragma once
#include "CoreMinimal.h"

class AField;
class UFluxSave;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// Cosmetic only. Input timing, projectile ownership and ammunition live outside the rig.
struct FFluxVectorRig
{
    enum EExtra : int32 { RotorLeft, CamRight, CableLeft, CableRight, Chamber, Counter, Count };
    static bool Handles(int32 Id) { return Id>=26 && Id<=29; }
    static const TCHAR* Asset(int32 Id);
    static float Zoom(int32 Id,float LegacyZoom);
    static UMaterialInstanceDynamic* Load(UProceduralMeshComponent* Part,const FString& Mesh,int32 Finish);
    void Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action);
    void Step(AField& F,float ReloadT);
    void Readout(AField& F);
    int32 CounterValue()const{return Shown;}
    void RestoreVisibility(AField& F) const;
    static void Receiver(UProceduralMeshComponent* Mesh,const UFluxSave* Profile,int32 Id,int32 Finish,int32 Item);
    void Preview(AField& F,int32 Id,int32 Finish,int32 Item=INDEX_NONE);

    // These values are reset on every equip, including transitions to earlier weapons.
    FVector HipOffset=FVector::ZeroVector;
    float RollBias=0, BenchTilt=12;
    float PumpTravel() const {return Bound==27?Slide:0.f;}
    int32 ActiveModel() const {return Bound;}
    bool IsAssembled() const {return Animated;}
private:
    int32 Bound=INDEX_NONE;
    bool Animated=false,SplitBolt=false,Loaded=false;
    float Slide=0,LastGlow=-1;
    TWeakObjectPtr<UProceduralMeshComponent> Drive;
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamp,Digits;
    int32 Shown=INDEX_NONE;
    void Glow(float Level);
};
