#pragma once
#include "CoreMinimal.h"
#include "IsleRules.h"
#include "GuardianHeart.h"
#include "IsleTargets.h"
class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UTexture2D;
class UFluxSave;
struct FHostile;
namespace Wildhunt {struct FBodySample;}
namespace BrassIsles
{
 namespace Desk {UTexture2D* Portrait(int Kind);}
 struct FRig;
 Wildhunt::FBodySample Sample(const FHostile& B,int Index);
 int Pick(const UFluxSave& P,int Track,int Target,int Chart);
 FString TargetName(const UFluxSave& P,int Track,int Target);
 FString ItemName(const UFluxSave& P,int Track,int Id);
 bool Ready(const UFluxSave& P,int Track,int Target);
 FString Claim(UFluxSave& P,int Chart,int Breaks,bool Clean=false);
 struct FRun
 {
  int Chart=-1,Track=Gun,Target=-1,PickTrack=Gun,PickTarget=-1;
  bool Open=false,Selected=false,Centered=false,Neutral=false,Engaged=false,Defeated=false;
  int Breaks=0,Hits=0,Shots=0;
  float Marked=0,Clock=0,Repeat=0;
  int Held=0;
  TArray<int> Arsenal;
  FString Receipt,Inscription;
  GuardianHeart::FAction Heart;
  GuardianHeart::FMenu Reliquary;
  FTargetList Finder;
  bool Active()const{return Valid(Chart);}
  int Kind()const{return King(Chart);}
  bool Offer(const AField& F)const;
  void Bind(AField& F);
  bool Board(AField& F,APlayerController& PC);
  bool Input(AField& F,APlayerController& PC,float Dt);
  void Choose(const UFluxSave& P,int Row);
  void Step(int By);
  void Sign(AField& F,bool Scored);
  void Draw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const;
  void DrawOffer(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const;
  FString Aim(const AField& F)const;
  FString Status(const FHostile& B)const;
  FString Boss()const;
  bool Recruit(AField& F,FHostile& B);
  void WindUp(AField& F,FHostile& B);
  void Fire(AField& F,FHostile& B);
  void Animate(AField& F,FHostile& B,float Dt,float Speed);
  void Enrage(AField& F,FHostile& B);
  void Wound(AField& F,FHostile& B,float Lost,bool Critical);
  void Finish(AField& F);
 };
}
