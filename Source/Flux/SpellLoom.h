#pragma once
#include "CoreMinimal.h"
#include "WeaveRules.h"
class AField;
class AFluxHUD;
class UCanvas;
class UFluxSave;
class APlayerController;
struct FHostile;

struct FSpellLoom
{
 SpellLoom::FClock Clock;
 SpellLoom::FBoard Board;
 FVector Origin{},End{};
 TWeakObjectPtr<AActor> Target;
 int Gun=INDEX_NONE;
 int Triggers=0,Pulses=0,Victims=0;
 float Notice=0,Glow=0;
 FString Readout,Note;
 static FString Name(int Code);
 static const TCHAR* Piece(int Row,int Col);
 void Reset(const AField& F);
 void Change(const AField& F);
 void Arm(AField& F,unsigned Pass,FVector Cast,FVector Hit);
 void Hit(AField& F,FHostile& B,unsigned Stamp,int Id,float Aim,bool& Used);
 void Tick(AField& F,float Dt);
 FString Status(const AField& F)const;
 void Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const;
private:
 bool Live(const AField& F)const;
 void Release(AField& F);
};
