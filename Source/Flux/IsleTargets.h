#pragma once
#include "CoreMinimal.h"
class UFluxSave;
class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;

namespace BrassIsles
{
 // Choosing a weapon here fills the contract draft. The only direct save
 // action is Pin, deliberately separate from aiming, equipping or buying.
 struct FTargetList
 {
  static constexpr int Rows=7,Columns=4,Across=6,Grid=Columns*Across;
  enum ELens : int {ReadyNow,Missing,Match,Owned,Stars,Island,Locked,Count};
  bool Open=false,Typing=false,Picking=false,Neutral=false;
  int Lens=0,Family=0,Cell=0,Index=0,Held=0;
  float Still=0,Repeat=0;
  FString Query,Backup;
  TArray<int> Results,Families,Counts;
  int Totals[Count]={};
  int Current()const{return Results.IsValidIndex(Index)?Results[Index]:INDEX_NONE;}
  int Start()const{return Index/Rows*Rows;}
  void Show(const UFluxSave& P,int Id);
  void List(const UFluxSave& P,int Want);
  void View(const UFluxSave& P,int Mode,int Want);
  void BeginSearch();
  void Find(const UFluxSave& P,int Id);
  void Scroll(int By);
  void Jump(int Direction);
  void Read(AField& F,APlayerController& PC,float Dt);
  void Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 };
}
