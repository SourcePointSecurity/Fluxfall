#pragma once
#include "CoreMinimal.h"
#include "OperatorCardRules.h"
class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;

// Draft selection only. The flight deck still owns deploy, save and cancel.
struct FOperatorWall
{
 static constexpr int Columns=10,Rows=6;
 static_assert(Rows*Columns==Crew::Count);
 static constexpr OperatorCards::FZone Tab{657,15,169,34},Clip{35,176,272,190},
  Apply{952,650,298,49},Back{742,650,195,49},Reset{35,566,272,49};
 static constexpr OperatorCards::FZone Cell(int I){
  return {341.f+91*(I%Columns),76.f+93*(I/Columns),85.f,87.f};
 }
 static constexpr int Step(int I,int X,int Y){
  return ((I/Columns+Rows+Y)%Rows)*Columns+(I%Columns+Columns+X)%Columns;
 }
 bool Open=false;
 float FirstPress=-1;
 int32 BeforeStep=INDEX_NONE,PriorNode=0;
 float PriorZoom=0;
 int32 Focus=0;
 OperatorCards::FSentinel Movie;
 OperatorCards::FSelector Horizontal,Vertical;
 bool Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const;
 static bool ArtReady();
};
