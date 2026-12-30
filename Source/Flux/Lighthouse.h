#pragma once
#include "CoreMinimal.h"
#include "LighthouseRules.h"
#include "VocationDesk.h"
#include "GunLegacyDesk.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
struct FLighthouse
{
 BeaconGuide::Guide Book;
 BeaconGuide::Journal Lessons;
 bool SettingsFence=false;
 int Browse=0,Ability=0,Foe=0;
 GunLegacy::FStick Sheets;
 // The title guide has no draft, player slot, or apply/cancel path.
 // Reuse the class player's controls and icon atlas on a private desk.
 FClassDesk Inspector;
 void OpenAction(AField& F,int Row,bool Skill=false);
 void BrowseInput(AField& F,APlayerController& PC);
 void Gallery(AFluxHUD& H,AField& F,UCanvas& Canvas)const;
 void Start(AField& F,APlayerController& PC);
 void Begin(AField& F);
 bool Input(AField& F,APlayerController& PC);
 void Step(AField& F,float Dt);
 void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const;
 bool Tip(AFluxHUD& HUD,AField& F,UCanvas& Canvas,float Top=132)const;
};
