#pragma once
#include "CoreMinimal.h"
#include "ArmorRules.h"
#include "ArmorShop.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;

struct FFluxArmor : public UndertowPlate::FState
{
 FArmorShop Shop;
 FAttireCombat Kit;
 bool Active=false;
 int32 Row=0,Style=0;
 UndertowPlate::FQuote Offer;
 FString Notice,Receipt;
 static const TCHAR* Name(int32 Id);
 static const TCHAR* StyleName(int32 Id,int32 Pick);
 static FString Summary(const UFluxSave& P);
 static FLinearColor Tint(int32 Id);
 static UndertowPlate::FStats Stats(const UFluxSave& P);
 void Advance(AField& F);
 void Update(AField& F,float Dt);
 void Cue(AField& F,UndertowPlate::EEvent Reason,int32 Loaded=0);
 float Intercept(AField& F,float Incoming,bool Broken);
 void Open(AField& F);
 void Input(AField& F,APlayerController& PC,bool Accept,float Dt);
 void Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas) const;
 void Status(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const;
};
