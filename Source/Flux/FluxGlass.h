#pragma once
#include "CoreMinimal.h"

class AField;
class AFluxHUD;
class UCanvas;
class UFluxSave;

// IDs are independent. Zero keeps the receiver's standard setting.
namespace FluxGlass
{
inline constexpr int Count=8;
const TCHAR* Name(int Id);
const TCHAR* Description(int Id);
const TCHAR* Reticle(int Id);
const TCHAR* Tint(int Id);
int Selected(const UFluxSave& P,int Gun);
int Pattern(const UFluxSave& P,int Gun);
int Color(const UFluxSave& P,int Gun);
#if !UE_BUILD_SHIPPING
bool TrialFit(UFluxSave& P,int Gun,int Optic,int ReticleId,int TintId);
#endif
void Preview(AFluxHUD& HUD,UCanvas& Canvas,int Preset,int ReticleId,int TintId,FVector2D Center,float Radius);
}
