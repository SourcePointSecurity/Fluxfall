#pragma once
#include "FluxGlass.h"
#include "LensRecipe.h"

namespace FluxGlass
{
static_assert(Count==Sniper);
FDesign Read(const AField& F);
bool Draw(AField& F,AFluxHUD& HUD,UCanvas& Canvas,const FluxOptics::FReticle& Aim,int Group,float Degrees,double Seconds);
float Meter(AField& F);
}
