#pragma once
#include "CoreMinimal.h"
#include "CrewRules.h"
class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;

struct FCrewPanel
{
    bool Advanced=false;
    void Reset(){Advanced=false;}
    void Input(AField& F,APlayerController& PC,bool Accept);
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas) const;
};

namespace Crew
{
    FString Description(const FCast& S);
    bool CanCast(const AField& F);
    void Start(AField& F);
}
