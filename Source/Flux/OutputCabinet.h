#pragma once
#include "CabinetRules.h"

class AFluxHUD;
class UCanvas;
class APlayerController;
struct FOutputCabinet : OutputDesk::FBoard
{
    FOutputSettings BeforeRange;
    float ReceiptUntil=0,PreviewUntil=0;
    bool Returned=false;
    void Init(AField& F);
    void Input(AField& F,APlayerController& PC,bool Accept);
    void Restore(AField& F);
    void Draw(AFluxHUD& HUD,const AField& F,UCanvas* Canvas) const;
};
