#pragma once
#include "CoreMinimal.h"
#include "WindstepRules.h"
class AField;

// A single press/release pair. The class motion ends on landing or any
// takeover, never by writing directly to character location or gravity.
struct FWindstep
{
 Windstep::FInAir State;
 double StartZ=0.;
 float Since=-1,Last=-1;
 int Launches=0,Landings=0;
 bool Cut=false;
 void Suspend();
 void Move(AField& F,float Dt,bool JumpStart,bool Tap,bool Held,bool Other,FVector Wish);
 bool Hint()const{return !Cut&&State.Ready();}
};
void FluxWindstepTrial(AField& F,float Previous);
