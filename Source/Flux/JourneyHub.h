#pragma once
#include "CoreMinimal.h"
#include "JourneyRules.h"

namespace JourneyArt
{
    // Keep pointer targets stable while the selected artwork animates.
    static constexpr float Width=224,Stride=238;
    static constexpr float X(int32 Id){return 52.f+Stride*Id;}
}

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;

struct FJourneyHub
{
    FluxJourney::FPicker Screen;
    FString Notice;
    bool StickReady=false;
    int32 GateDirection=0;
    float GateRepeat=0;
    bool DeletePrompt=false;
    float DeleteReady=0;
    void DrawGate(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const;
    static const TCHAR* Title(int32 Mode);
    bool Input(AField& F,APlayerController& PC,bool Confirm,float Dt);
    void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const;
private:
    friend class AField;
    void Begin(AField& F);
    bool Choose(AField& F);
    void Close(AField& F,APlayerController& PC);
    UFluxSave* Preview(AField& F,int32 Mode);
};
