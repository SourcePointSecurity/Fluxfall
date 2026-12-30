#pragma once
#include "CoreMinimal.h"
#include "OperatorCardRules.h"

class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;

namespace OperatorCards
{
 FString Role(int Hero);
 FString Tip(int Hero);
 bool Watch(AField& F,APlayerController& PC,FSentinel& Trigger,int Hero,
            bool AtTitle,int Focus,bool Style=false);
 void Preview(AFluxHUD& HUD,UCanvas& Canvas,AField& F,int Hero,bool AtTitle);
}
