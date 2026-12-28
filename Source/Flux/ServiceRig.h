#pragma once
#include "CoreMinimal.h"
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

struct FServiceRig
{
    void Bind(AField& F,int32 Family,int32 Finish,UProceduralMeshComponent* Action,UMaterialInstanceDynamic* Signal);
    void Restore(AField& F)const;
    void Shot(AField& F,float Delay);
    void Step(AField& F,float T,float Dt);
    void ReloadPose(AField& F,float Dip)const;
    bool Active()const{return Model>=2&&Model<=4;}
    float Pump()const{return PumpX;}
    FTransform Fold()const{return Grip;}
    double Tip()const{return Model==2?69.:Model==3?77.:43.;}
    int32 Family()const{return Model;}
    bool Ejecting()const{return Model==2&&Visible[1];}
    float Time()const{return Seconds;}
    bool Light()const{return Indicator.IsValid();}
    int32 Shots()const{return CycleCount;}
private:
    int32 Model=INDEX_NONE,CycleCount=0;
    bool Visible[2]={};
    float Seconds=1.f,Duration=.4f,PumpX=0,LastT=0;
    int32 Glow=-1;
    bool Fresh=false;
    FTransform Grip=FTransform::Identity;
    TWeakObjectPtr<UProceduralMeshComponent> Drive;
    TWeakObjectPtr<UMaterialInstanceDynamic> Indicator;
};

