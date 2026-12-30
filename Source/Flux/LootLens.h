#pragma once
#include "CoreMinimal.h"
#include "VaultRules.h"
#include "LootLensRules.h"
#include "GunLegacyDesk.h"
class AField;
class UFluxSave;
class APlayerController;
class UCanvas;
class AFluxHUD;

namespace FluxLootLens
{
 using Drop=VaultTrail::FEntry;
 bool Improved(const Drop& Item);
 bool Ordinary(const Drop& Item);
 FEvent Classify(const UFluxSave& P,const Drop& Item);
 FMatch Check(const UFluxSave& P,FPolicy Plan,const Drop& Item);
 int Subject(const UFluxSave& P,int Route);
 FString Recipient(const UFluxSave& P,int Route,int Id);
 FString Detail(const UFluxSave& P,const Drop& Item);
 const TCHAR* Reason(int Which);
 const TCHAR* ModeLabel(int Mode);
 const TCHAR* RouteLabel(int Route);
 void Share(UFluxSave& P,Drop& Item);
 struct FToast
 {
  FMatch Match;
  bool Applies=false;
  FString Title,Line;
  FLinearColor Color=FLinearColor::White;
 };
 FToast Receipt(const UFluxSave& P,int Id);
 struct FBoard
 {
  FPolicy Draft,Original;
  GunLegacy::FStick Move;
  TWeakObjectPtr<UFluxSave> Owner;
  int Row=0,Offset=0;
  float Until=0;
  bool Open=false,Pad=false,Neutral=false,Ask=false,OnlyMatches=false;
  FString Status;
  void Start(AField& F);
  bool Handle(AField& F,APlayerController& PC);
  void Draw(AFluxHUD& H,const AField& F,UCanvas& C)const;
  bool Dirty()const{return !Draft.Same(Original);}
 };
}
