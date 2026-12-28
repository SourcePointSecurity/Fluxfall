#pragma once
#include "CoreMinimal.h"
#include "PatternLaw.h"
#include "CaravanArsenal.h"
class AField;
class AFluxHUD;
class UCanvas;
class UFluxSave;
class APlayerController;
struct FHostile;

struct FWeaponPatterns
{
 PatternLaw::FBoard Board;
 PatternLaw::FPress Press;
 FCaravanArsenal Arsenal;
 TWeakObjectPtr<AActor> First,Previous,Last;
 FVector Origin=FVector::ZeroVector;
 float Power=0,Feedback=0,Pulse=0;
 int Fires=0,Bounces=0,Blocks=0,Steps=0;
 FString Message,Note;

 static const TCHAR* Name(int Die);
 static FString Hint(const UFluxSave& P,int Id);
 static FLinearColor Ink(int Die);
 void Equip(const AField& F,bool Room=false);
 bool Live(const AField& F)const;
 void Hit(AField& F,FHostile& Target,unsigned Stamp,int Id,bool& Used,float Sight,float Distance,bool Special);
 void Tick(AField& F,float Dt);
 bool Stop(AField& F,FVector End);
 void Bounce(AField& F);
 FString Status()const;
 void Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const;
};
