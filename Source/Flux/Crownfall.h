#pragma once
#include "CoreMinimal.h"
#include "CrownfallRules.h"

class AField;
class UFluxSave;
class AFluxHUD;
class UCanvas;
class UAudioComponent;
struct FHostile;
namespace Crownfall
{
 struct FStage;
 FLinearColor Tint(unsigned RGB);
 FString Preview(const UFluxSave& P,int Route);
 FString Settle(UFluxSave& P,int Zone,const FScore& Score,bool FullClear,bool Live);

 struct FRun
 {
  int Zone=INDEX_NONE,Grade=0;
  FScore Score;
  bool Awake=false,Defeated=false,EscapeReady=false;
  FVector Site[Stations]{},Escape=FVector::ForwardVector,Origin=FVector::ZeroVector;
  float Reach[Stations]={136.f,136.f,136.f};
  TSharedPtr<FStage> Stage;
  FString Receipt;
  bool Active()const{return Valid(Zone);}
  void Reset();
  void Enter(AField& F);
  void Awaken(AField& F,FHostile& B);
  void Visit(AField& F,float Dt);
  void Begin(AField& F,FHostile& B,FVector Axis);
  void Animate(AField& F,FHostile& B,float Dt);
  FVector Offset(FVector Axis,int Lane)const;
  void Resolve(AField& F,bool Good,bool Stopped);
  void Knockout(AField& F,const FHostile& B);
  void Finish(AField& F);
  float Scale(const AField& F,const FHostile& B,bool Critical)const;
  void Cast(AField& F);
  FString Hint(const AField& F)const;
  FString Danger(bool Electric)const;
  const TCHAR* Direction(const AField& F,const TCHAR* Fallback)const;
  void Legend(AFluxHUD& Hud,const AField& F,UCanvas& Canvas,float X,float Y,float Zoom)const;
  bool Inspect(const AField& F)const;
 private:
  int Near=INDEX_NONE;
  float Dwell=0,LastPermitted=-10,ViewUntil=0;
  TWeakObjectPtr<UAudioComponent> Voice;
  bool DrawSites(AField& F);
  void Wander(AField& F,float Dt);
  void Attune(AField& F,int G);
  void Display(AField& F);
  void Fade(AField& F);
 };
}
#if !UE_BUILD_SHIPPING
class APlayerController;
void FluxCrownfallTrial(AField& F,APlayerController& PC,float Before);
#endif
