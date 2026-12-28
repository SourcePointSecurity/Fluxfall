#pragma once
#include "CoreMinimal.h"
#include "DepartRules.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UTexture2D;

// Modal in two already-paused contexts. Opening this never signs a contract,
// advances a hunt, grants a sighting or changes a preferred upgrade.
struct FCaravanGuide
{
 enum class EPage : uint8 { Closed, Contract, Field };
 EPage Page=EPage::Closed;
 int32 Pick=0;
 bool Neutral=false,Stick=false;
 Departure::FGate Pull;

 bool Open()const{return Page!=EPage::Closed;}
 bool FromBoard(AField& F,APlayerController& PC);
 bool FromField(AField& F,APlayerController& PC);
 bool Input(AField& F,APlayerController& PC);
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
 static UTexture2D* Portrait(int32 Kind);
 static int32 Present(const AField& F);
 static bool District(const AField& F);

private:
 void Show(AField& F,APlayerController& PC,EPage From);
};
