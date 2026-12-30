#pragma once
#include "CoreMinimal.h"
#include "GuardianHeartRules.h"
class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UTexture2D;
struct FVolley;
class UFluxSave;
class AActor;
namespace GuardianHeart
{
 UTexture2D* Seal(int BeastId);
 struct FBuckle
 {
  TWeakObjectPtr<UProceduralMeshComponent> Mesh;
  TWeakObjectPtr<UMaterialInstanceDynamic> Light;
 };
 struct FAction
 {
  FBuckle Parts[3];
  TArray<TWeakObjectPtr<AActor>> Hit;
  FVector Source=FVector::ZeroVector,Axis=FVector::ZeroVector,LastPoint=FVector::ZeroVector;
  int Code=0,Tier=0,Seated=-1,Triggers=0,Contacts=0,Guards=0,Next=0;
  float Clock=-1.f,Last=-100,Glow=0;
  bool Working=false;
  void Bind(AField& F);
  void Unseat();
  bool Eligible(const AField& F)const;
  void Wear(AField& F);
  void Use(AField& F,bool Mend);
  void Spend(AField& F);
  void Tick(AField& F,float Dt);
  void Dash(AField& F);
  bool Catch(AField& F,const FVolley& Shot,const FVector& End);
  void Discharge(AField& F,int Limit,const FVector& Center);
  void Pulse(AField& F,float Radius,int TargetCap,const FVector& Point,float Threshold=-1.f);
 };
 struct FMenu
 {
  bool Open=false,Mend=false,Rearmed=false;
  int Pick=0;
  float Timer=0;
  void Show(const UFluxSave& P);
  void Select(int Id);
  bool Read(AField& F,APlayerController& PC,float Dt);
  void Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const;
 };
}
