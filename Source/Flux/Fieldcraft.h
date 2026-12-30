#pragma once
#include "CoreMinimal.h"
#include "FieldcraftCore.h"
#include "GunLegacyDesk.h"
class UFluxSave;
class AField;
class APlayerController;
class AActor;
class AFluxHUD;
class UCanvas;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;
struct FFluxOffense;

namespace FluxFieldcraft
{
 struct FCircuit
 {
  FPattern Route;
  TArray<TWeakObjectPtr<AActor>> Victims;
  FVector Origin=FVector::ZeroVector,Point=FVector::ZeroVector,Axis=FVector::ForwardVector;
  int Next=0,Made=0,Power=0;
  float Elapsed=-1;
  bool Live()const{return Elapsed>=0;}
  FVector Pivot(int N)const{return Route.OnUser(N)?Origin:Point;}
 };
 struct FDesktop
 {
  bool Open=false,Center=false,Ready=false,Steady=false,NeutralPad=false;
  int Page=0,Node=0,Bits=0,Original=0;
  GunLegacy::FStick Entry,Move;
  FString Message;
  float Age=0,Feedback=0;
  TWeakObjectPtr<UFluxSave> Owner;
  void Select(const AField& F,int Id);
  bool Read(AField& F,APlayerController& PC);
  void Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 };
 struct FTraining
 {
  FDesktop Desk;
  FCircuit Cast;
  FClock Timer;
  TWeakObjectPtr<UFluxSave> Save;
  TWeakObjectPtr<AActor> Mark;
  TWeakObjectPtr<UProceduralMeshComponent> Halo;
  TWeakObjectPtr<UMaterialInstanceDynamic> Light;
  FVector Spot=FVector::ZeroVector;
  FString Notice;
  int Weapon=-1,Word=0,Stage=0,Hits=0,Windows=0,Clears=0,Lessons=0,Events=0,Marks=0;
  unsigned Focus=0;
  float Tagged=-1,Flash=0,Life=-1;
  bool Resolving=false,Simulated=false;
  void Clear();
  bool Bound(const AField& F)const;
  bool Allowed(const AField& F)const;
  void Begin(AField& F);
  void Press(AField& F,APlayerController& PC,bool Mask);
  void Finish(AField& F,bool Refilled);
  void Update(AField& F,float Dt);
  unsigned Token(const AField& F,int Page)const;
  void Gun(AField& F,const FHostile& B,const FFluxOffense& Offense);
  void Hurt(AField& F,const FHostile& B,float Before,float Amount);
  void Land(AField& F,int Page,unsigned Key,int Source,const FVector& Point);
  void Resolve(AField& F);
  void Paint(AField& F,int Wave);
  void Hud(AFluxHUD& H,const AField& F,UCanvas& C)const;
 };
}
