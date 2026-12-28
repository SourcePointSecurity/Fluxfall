#pragma once
#include "CoreMinimal.h"

class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// Existing Vector slots 0,1 are idle outside models 26..29.
// Bind after VectorView.Bind, and RestoreVisibility after VectorView.RestoreVisibility.
struct FKilnRender
{
    static bool Handles(int32 Id){return Id>=30 && Id<=34;}
    void Bind(AField& F,int32 Id,int32 Finish,UProceduralMeshComponent* Action);
    void Step(AField& F,float ReloadT,float Dt);
    void RestoreVisibility(AField& F) const;
    int32 ActiveModel() const {return Model;}
    bool IsAssembled() const {return Ready;}
    float Angle() const {return Twist;}
    float Travel() const {return Slide;}
private:
    int32 Model=INDEX_NONE;
    bool Ready=false;
    float Twist=0,Slide=0,LastIntensity=-1;
    TWeakObjectPtr<UProceduralMeshComponent> Drive;
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[2];
};
