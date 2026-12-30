#pragma once
#include "CoreMinimal.h"
#include "Prizewind.h"
#include "BossPactRules.h"
#include "StormWard.h"
#include "StormPennants.h"
#include "Broadside.h"

class AField;
class AActor;
class AFluxHUD;
class UCanvas;
struct FZone;
struct FHostile;

struct FBossPact
{
 TWeakObjectPtr<AActor> Target;
 BossPact::FScore Score;
 Prizewind::FMachine Prize;
 StormWard::FGuard Guard;
 FStormPennants Pennants;
 FBroadside Flank;
 bool Electric=false,Main=false,Warden=false,Paid=false,Defeated=false;
 float EndTime=0,ReadyAt=0,ShowUntil=0,LastCrit=-1;
 int32 MarkId=0,Grade=0;
 FString Report,Call,DropLine;
 void Begin(AField& F,FHostile& Boss);
 void Tick(AField& F,float Dt);
 void Hit(AField& F,const FHostile& Boss,bool Critical);
 void Knockout(AField& F,const FHostile& Boss);
 void Hurt(int32 Id);
 bool Live(int32 Id)const{return Score.Live&&Id==MarkId;}
 int32 Reward(AField& F,int32 SourceGun);
 bool Prompt(const AField& F)const;
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
 static bool Eligible(const AField& F);
private:
 bool Warn(AField& F,FHostile& B);
 void Resolve(AField& F,bool Stopped);
};
