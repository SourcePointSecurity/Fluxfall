#pragma once
#include "CoreMinimal.h"
#include "SluiceRules.h"

struct FCistern;
class AField;
class AFluxHUD;
class AActor;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UCanvas;
class APlayerController;

struct FSluice
{
 TWeakObjectPtr<AActor> Rig[3];
 TWeakObjectPtr<UProceduralMeshComponent> Wheel[3];
 TWeakObjectPtr<UMaterialInstanceDynamic> Lamp[3];
 FVector Target[3]{},Stand[3]{};
 int District=-1,Wave=0,Layer=0,Pin=-1,Near=-1,Hint=-1;
 double ChimeAt=0;
 bool Safe=false,Held=false;
 Canal::FHold Turn;
 Canal::FQuote Offer;
 FString Receipt,Reward;
 void Reset();
 void Build(AField& F);
 void Cancel();
 bool Input(AField& F,APlayerController& PC);
 bool Destination(AField& F,FVector& Point)const;
 void Step(AField& F,float Dt);
 void Chart(AFluxHUD& H,AField& F,UCanvas& C,const FCistern& Plan,bool Foreground)const;
 void Draw(AFluxHUD& H,AField& F,UCanvas& C)const;
 bool Selected(const AField& F,const FVector& P)const;
 bool Segment(const AField& F,FVector& A,FVector& B)const;
 bool Ground(const AField& F)const;
 void Paint(AField& F)const;
};
