#pragma once
#include "TrainingRules.h"
class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;

struct FTrainingDesk : ForgeOrder::FOrder
{
    bool Input(AField& F,APlayerController& PC,bool Accept);
    void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
};
