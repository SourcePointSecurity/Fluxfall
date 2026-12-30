#pragma once
#include "VaultRules.h"
#include "Honors.h"
#include "LootLens.h"
class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
struct FVaultDesk
{
 VaultTrail::FGesture Gesture;
 Heirloom::FRecord Honors;
 FluxLootLens::FBoard Lens;
 int Medal=0;
 int Counts[VaultTrail::Cells]{};
 int Cell=0,Selection=0,Remembered=0;
 bool Active=false,Timeline=false,WaitRelease=false;
 void Reset();
 void Restore(AField& F);
 bool Handle(AField& F,APlayerController& PC,float Dt,bool Accept);
 void Draw(AFluxHUD& HUD,AField& F,UCanvas& Sheet)const;
};
