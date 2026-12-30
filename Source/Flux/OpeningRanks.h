#pragma once
#include "CoreMinimal.h"
#include "SiegeRules.h"
#include "ConvoyGiantRules.h"
#include "SaltVowRules.h"
#include "Pressureworks.h"

class AField;

// Only standard districts opt into this schedule. Bespoke encounters,
// practice, wardens and Swarm each keep a separate director.
struct FOpeningRanks
{
 static constexpr int32 Regulars(int32 Wave)
 {
  const int32 W=Wave<1?1:Wave>26?26:Wave;
  return 8+2*W+(W<9?9-W:0);
 }
 static constexpr int32 Cap(int32 Wave)
 {
  return Wave<5?10:Wave<12?6+Wave:18;
 }
 static constexpr float Interval(int32 Wave)
 {
  const float Old=1.34f-.055f*float(Wave);
  return Wave<=8?.53f+.041f*float(Wave):Old>.36f?Old:.36f;
 }
 FluxSiege::FSchedule Siege;
 ConvoyGiants::FVisit Giants;
 SaltVow::FVisit Vow;
 Pressureworks::FRun Pressure;
 bool Active=false;
 int32 Issued=0,Placed=0,LastShell=0;
 void Begin(AField& Field);
 void Add(AField& Field);
};
