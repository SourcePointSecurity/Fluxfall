#pragma once
#include "CoreMinimal.h"
#include "WakeRules.h"

class AField;
class UFluxSave;
class APlayerController;
class AFluxHUD;
class UCanvas;

struct FWake
{
 Wakecraft::FWindow Window;
 Wakecraft::FPointer Pointer;
 int Pick=1;
 int School=-1;
 FVector Origin=FVector::ZeroVector,Tip=FVector::ZeroVector;
 TWeakObjectPtr<AActor> Caught;
 float Paint=0,Notice=0;
 bool Left=false;
 FString Hint,Prize;
 static const TCHAR* Name(int Code);
 void Bind(const UFluxSave& P);
 bool Input(AField& F,APlayerController& PC,float Dt);
 void Draw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const;
 void Reward(AField& F,const Wakecraft::FGrant& Gift);
 void Cast(AField& F,int Id);
 void Dash(AField& F);
 void Tick(AField& F,float Dt);
 bool Stop(AField& F,FVector From,FVector To);
 FString Status(const AField& F,int Remaining)const;
private:
 bool Live(const AField& F)const;
 void Use(AField& F,FVector At);
};
