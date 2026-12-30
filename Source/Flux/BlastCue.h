#pragma once
#include "CoreMinimal.h"
class AField;
struct FZone;

namespace FluxContact
{
 bool GroundPath(AField*,FVector From,FVector To);
 bool BlastReaches(AField*,const FZone&,FVector Here);
 // One choice for the HUD and the input replay, always timed to the
 // earliest reachable impact. An exit is optional, never a guessed side.
 struct FBlastCue
 {
  float Life=-1.f;
  bool Ranks=false;
  FVector Step=FVector::ZeroVector;
 };
 bool ClearLane(AField&,FVector From,FVector To);
 FBlastCue BlastCue(AField&,FVector Here);
 bool Crossing(const AField&);
}
