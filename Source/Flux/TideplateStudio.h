#pragma once

#include "CoreMinimal.h"
#include "TitleActions.h"
#include "TideplateSurface.h"

class AFluxHUD;
class APlayerController;
class UCanvas;

namespace Tideplate
{
constexpr FluxTitle::FRect StudioShift{49,176,214,32};
constexpr FluxTitle::FRect BenchShift{689,99,217,29};
constexpr FluxTitle::FRect Apply{978,542,247,42};
constexpr FluxTitle::FRect Tile(int Local){return {55.f+Local*294.f,597.f,285.f,83.f};}
bool Handle(AField& F,APlayerController& PC,int Gun);
bool Studio(AFluxHUD& HUD,AField& F,UCanvas& Canvas,int Gun,int Pick);
void Plaque(AFluxHUD& HUD,AField& F,UCanvas& Canvas,int Pick);
}
