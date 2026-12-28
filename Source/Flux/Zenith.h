#pragma once
#include "CoreMinimal.h"
#include "ZenithRules.h"
class AFluxHUD;
class UCanvas;
class APlayerController;
class UFluxSave;
class AField;

struct FZenith
{
 bool Open=false;
 int Row=1;
 void Reset(){*this=FZenith{};}
 void Browse(AField& F,APlayerController& PC);
 bool Input(AField& F,APlayerController& PC);
 bool Draw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const;
 static FString Hint(const UFluxSave& P);
private:
 static bool Junction(const AField& F);
 void Inspect(const UFluxSave& P,int Number);
 void Fence(AField& F,APlayerController& PC);
 Rankbook::FStick Stick;
 Rankbook::FParcel Preview;
 bool Neutral=false,Received=false,Changed=false;
};
