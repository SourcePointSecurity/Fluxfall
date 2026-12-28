#pragma once
#include "CoreMinimal.h"
#include "JourneyRules.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;

struct FJourneyHub
{
    FluxJourney::FPicker Screen;
    FString Notice;
    static const TCHAR* Title(int32 Mode);
    bool Input(AField& F,APlayerController& PC,bool Confirm,float Dt);
    void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const;
private:
    void Begin(AField& F);
    bool Choose(AField& F);
    void Close(AField& F,APlayerController& PC);
    UFluxSave* Preview(AField& F,int32 Mode);
};
