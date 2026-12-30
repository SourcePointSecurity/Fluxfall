#pragma once
#include "CoreMinimal.h"
#include "BroadsideRules.h"

class AField;
class AFluxHUD;
class UCanvas;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;

struct FBroadside
{
    Broadside::FDrive Drive;
    FVector Previous=FVector::ZeroVector;
    TWeakObjectPtr<UProceduralMeshComponent> Wings[2];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[2];
    int32 Lit=0;
    void Begin(AField& F,FHostile& B);
    float Hit(const AField& F,float Damage,float HullHP);
    void Finish();
    void Tick(AField& F,const FHostile& B,float Dt);
    void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
private:
    void Pose(AField& F,const FHostile& B);
};
