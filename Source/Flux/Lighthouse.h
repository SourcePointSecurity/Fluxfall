#pragma once
#include "CoreMinimal.h"
#include "LighthouseRules.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
struct FLighthouse
{
 BeaconGuide::Guide Book;
 BeaconGuide::Journal Lessons;
 bool SettingsFence=false;
 void Begin(AField& F);
 bool Input(AField& F,APlayerController& PC);
 void Step(AField& F,float Dt);
 void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const;
 bool Tip(AFluxHUD& HUD,AField& F,UCanvas& Canvas,float Top=132)const;
};
