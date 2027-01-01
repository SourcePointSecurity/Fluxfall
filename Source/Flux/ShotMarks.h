#pragma once
#include "Technique.h"
#include "KilnGrowth.h"

// Trigger-wide state. Piercing bolts retain all one-use flags between
// sequential sweeps. Direction, body slot and local prism magnitude belong
// to the current point of impact, not to the carried marks.
struct FFluxShotMarks
{
 int PrecisionPaid=0;
 bool Returned=false,Cracked=false;
 bool RelicUsed=false,PathUsed=false;
 FTechnique::FShot LensHit;
 bool BenchPaid=false;
 bool LegacyUsed=false;
 bool MeritUsed=false;
 bool PrismUsed=false;
 bool BrandUsed=false;
 float BrandBoost=1.f;
 bool RecordedEcho=false,MoonTried=false;
 bool StitchUsed=false;
 bool FurnaceUsed=false;
 bool SigilUsed=false;
 bool LoomUsed=false,PatternUsed=false,InlayUsed=false;
 KilnGrowth::FShot TemperCredit;
};
