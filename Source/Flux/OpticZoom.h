#pragma once
#include "CoreMinimal.h"
#include "OpticRules.h"

class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;

struct FOpticZoom
{
    FluxOptics::FPower Ring;
    float View=94.f;
    double Gain=1;
    bool Allow=false;
    void Equip(int32 Family);
    void Step(AField& F,APlayerController& PC,int32 Family,float Degrees,float Dt,bool Held);
    FluxOptics::FReticle Read(const AField& F,AFluxHUD& HUD,UCanvas& Canvas)const;
    void Shade(const AField& F,UCanvas& Canvas,const FluxOptics::FReticle& Aim)const;
    void Draw(AField& F,AFluxHUD& HUD,UCanvas& Canvas,const FluxOptics::FReticle& Aim)const;
};
