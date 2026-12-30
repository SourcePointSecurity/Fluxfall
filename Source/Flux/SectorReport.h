#pragma once
#include "CoreMinimal.h"
class AField;
class AFluxHUD;
class UCanvas;
class APlayerController;
class UFluxSave;

// Lives for one successful district. Read the inventory before deployment and
// after settlement. Never run a roll, XP award or progression repair from UI.
struct FSectorReport
{
 struct FRecord
 {
  int Id=0,Grade=-1,XP=0,Rank=0,A=0,B=0,Count=0;
 };
 struct FLine
 {
  FString Kind,Name,Result,Detail;
  FLinearColor Ink;
  int Gun=-1,Order=0;
 };
 enum { Summary,Finds,Study,Pages,Rows=6 };
 TArray<FRecord> Before;
 TArray<int> Classes;
 FString PinnedGoal;
 TArray<FLine> Lists[Pages];
 int Room=0,StartLevel=0,StartKills=0,StartXP=0,StartAlloy=0,StartRank=0;
 int TotalXP=0,New=0,Upgrades=0,Tab=0,Row=0;
 float Duration=0,Delay=0;
 bool Ready=false,Reading=false,Released=false;
 void Begin(const AField& F);
 void Finish(AField& F);
 void Compare(const UFluxSave& P);
 void Collect(AField& F);
 bool Visible(const AField& F)const;
 bool Input(AField& F,APlayerController& PC,float Dt);
 bool Draw(AFluxHUD& Hud,AField& F,UCanvas& C)const;
};
