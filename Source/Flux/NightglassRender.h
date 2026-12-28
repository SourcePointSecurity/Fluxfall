#pragma once
#include "CoreMinimal.h"
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// Hands and weapons stay in the camera's coordinate system. Only Muzzle
// crosses into world space. Never feed a cosmetic transform into damage tests.
struct FNightglassRender
{
    void Bind(AField& Field,int32 Id,int32 Finish,UProceduralMeshComponent* Slide);
    void Step(AField& Field,float Reload,float Dt);
    void Badge(AField& Field);
    void Restore(AField& Field) const;
    bool LeftFree(const AField& Field) const;
    FVector Muzzle(AField& Field,int32 Hand=0) const;
    float ArgentPull()const{return LeftFinger;}
    bool Paired() const {return Model==35&&Ready;}
    bool Bound() const {return Ready;}
    FTransform Support() const;
    FTransform OffHand=FTransform::Identity;
    float LeftFinger=0;
    static FTransform CantedMagazine(float T);
private:
    int32 Model=INDEX_NONE;
    bool Ready=false, Visible[5]{};
    TWeakObjectPtr<UProceduralMeshComponent> SlideMesh;
    TWeakObjectPtr<UMaterialInstanceDynamic> Signal[5],ActionSignal;
    float Phase=0,Stow=0,LastGlow[5]{};
    void Animate(AField& F,float T,float Dt);
    void Duet(AField& F,float T,float Dt);
};

