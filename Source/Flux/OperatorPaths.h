#pragma once
#include "PathActions.h"
#include "OperatorCardRules.h"
class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;
class UTexture2D;
struct FHostile;
struct FFluxOffense;

struct FOperatorPaths
{
 SlipPaths::FWindow Window;
 FPathAction Action;
 bool HadShell=false,NetCaught=false;
 FVector Site=FVector::ZeroVector;
 SlipPaths::EGift Due=SlipPaths::EGift::None;
 bool Active=false,Confirm=false;
 int Node=0,Suggestion=INDEX_NONE;
 OperatorCards::FSelector Across,Flick;
 float FocusAt=0,ChosenAt=-5;
 FString Notice,Result;
 float ResultUntil=0;
 static int Read(const UFluxSave& P,int H);
 static void Repair(UFluxSave& P);
 static const TCHAR* Label(int H,int Node);
 static const TCHAR* Choice(int H,int Code,int Row);
 void Cancel();
 void Begin(AField& F);
 void Signal(AField& F,SlipPaths::EGoal Goal);
 void Capture(const AField& F,FFluxOffense& Shot)const;
 void Contact(AField& F,const FHostile& B,const FFluxOffense& Shot,bool Critical,float Aim,float Range,bool& Used);
 void OnSpell(AField& F);
 bool Release(AField& F);
 void Step(AField& F);
 void Open(AField& F);
 void Input(AField& F,APlayerController& PC,bool Accept,bool Toggle);
 void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas,UTexture2D* Portrait)const;
 void Status(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
};
