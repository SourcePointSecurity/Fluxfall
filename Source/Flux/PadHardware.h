#pragma once
#if !UE_BUILD_SHIPPING
class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
namespace PadDiagnostic
{
 bool Selected();
 void Sample(AField& Field,APlayerController* PC);
 void Draw(AFluxHUD& HUD,UCanvas& Canvas);
}
#endif
