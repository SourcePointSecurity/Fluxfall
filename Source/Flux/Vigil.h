#pragma once
#include "CoreMinimal.h"
#include "VigilRules.h"

struct FHostile;
struct FVigilRecord;
class AField;
class APlayerController;
class UFluxSave;
class AFluxHUD;
class UCanvas;

struct FVigil
{
 void Reset(AField& F);
 void Bind(AField& F);
 bool Sign(AField& F);
 void Browse(AField& F,APlayerController& PC);
 int SelectedTier()const{return Tier;}
 bool Input(AField& F,APlayerController& PC);
 void Lead(AField& F);
 void Hit(AField& F,FHostile& B,float& Amount,bool Critical);
 void Down(AField& F,FHostile& B,bool Critical);
 void Spell(AField& F);
 void Tick(AField& F,float Dt);
 void Death(AField& F);
 void Finish(AField& F,int Prize=INDEX_NONE);
 void OpenWard(){if(Active&&Step==3)Interrupted=true;}
 void Desk(AFluxHUD& Board,const AField& F,UCanvas& C)const;
 void Hud(AFluxHUD& Board,const AField& F,UCanvas& C)const;
 void Results(AFluxHUD& Board,const AField& F,UCanvas& C)const;
 FString Preview()const;
 FString Task()const;
 static int Award(UFluxSave& P,int Prize,bool Countered,int& Gain,int& Metal,int& Spell);
 bool Active=false,Open=false,Interrupted=false,Captain=false;
 int32 Threat=0,Aid=0,Role=-1,Step=-1,Points=0,Grant=0,Coins=0,Lesson=0;
 ZenithRun::FPlate Plate;
private:
 int32 Tier=0,Booster=0;
 bool Center=false,Neutral=false,Warning=false,Shown=false,Done=false;
 float Window=-1,NextAid=0,Pulse=0;
 void Fence(AField& F,APlayerController& PC);
 bool Live(const AField& F)const;
 void Break(AField& F,FHostile& B);
};
