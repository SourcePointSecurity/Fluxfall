#pragma once
#include "GunLegacySwitch.h"
#if FLUX_GUN_LEGACY
#include "CoreMinimal.h"
#include "GunLegacyDesk.h"
#include "GunLegacyBeat.h"

class AActor;
class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;
struct FFluxOffense;
struct FHostile;

namespace GunLegacy
{
 struct FBrush;
 FKit Build(const UFluxSave& P,int Id,int Word,int EffectiveMK);
 struct FMarker {
  TWeakObjectPtr<AActor> Actor;
  FVector At=FVector::ZeroVector;
  FVector Origin=FVector::ZeroVector;
  unsigned Sequence=0;
  bool Sight=false;
 };
 struct FRelease {
  FKit Kit;
  FMarker Target;
  int Gun=-1,School=-1;
  float Damage=0,Age=0;
  bool Resolved=false,Reprise=false;
  bool Active()const{return Gun>=0;}
  float Delay()const{return Reprise?ImpactDelay:Kit.FinishDelay();}
  float Duration()const{return Delay()+.51f;}
 };
}

struct FGunLegacy
{
 GunLegacy::FClock Chain;
 GunLegacy::FFinalBeat Beat;
 GunLegacy::FBoard Desk;
 GunLegacy::FStick Entry;
 GunLegacy::FMarker Mark,Candidate,Next,BeatMark;
 GunLegacy::FRelease Burst;
 TWeakObjectPtr<UFluxSave> Owner,Reader;
 TSharedPtr<GunLegacy::FBrush> Brush;
 FString Notice,Message;
 int Gun=-1,Stage=-1,Rank=0,Hero=-1;
 unsigned Epoch=1,Issued=0;
 float TouchTime=-1,Visible=0,Pace=1;
 bool Room=false,Resolving=false,Refresh=false;
 int Primes=0,Starts=0,Hits=0,Payments=0,Reloads=0,Contacts=0,Denied=0,Segments=0;
 int Beats=0,Perfects=0,Returned=0;
 float EchoDamage=0;
 float PaidDamage=0,Delivered=0;
 TWeakObjectPtr<AActor> Payee;
 void Reset();
 void Clear();
 bool Bound(const AField& F)const;
 bool Running(const AField& F)const;
 bool Sync(AField& F);
 void Tick(AField& F,float Dt);
 void Trigger(AField& F);
 void Stamp(AField& F,FFluxOffense& Shot);
 void Contact(AField& F,const FHostile& B,const FFluxOffense& Shot,bool InHands,bool& Used,float Aim);
 bool Match(const AField& F,const FHostile& B);
 void Receive(AField& F,const FHostile& B,float Before,float Amount,bool Direct);
 void Cast(AField& F,int School);
 float Recoil(const AField& F)const;
 void StartReload(AField& F);
 float ReloadStep(const AField& F)const;
 bool Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD& H,const AField& F,UCanvas& Canvas)const;
 void Button(AFluxHUD& H,const AField& F,UCanvas& Canvas)const;
 FString Cue(const AField& F)const;
 float Progress()const;
 FLinearColor Ink()const;
 void Post(AField& F);
 void Hide();
private:
 void Note(AField& F,GunLegacy::EEvent State,const GunLegacy::FMarker& Hit);
 void Offer(AField& F,const GunLegacy::FMarker& Hit);
 void AdvanceBeat(AField& F,float Dt);
 void ResolveBeat(AField& F,const GunLegacy::FMarker& Hit);
 void Perfect(AField& F);
 void Finish(AField& F);
 void Change(AField& F);
};
#endif
