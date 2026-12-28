#pragma once
#include "CoreMinimal.h"
#include "AudioFX.h"
#include "GyreRules.h"
class AField;

struct FGalleryFlight
{
 FFluxRoomLoop Air;
 Updraft::FJump Line;
 int Site=-1,Mask=0,Wave=0;
 float Cadence=1.4f,Last=-1.f;
 bool Eligible=false;
 bool Visible() const{return Site>=0&&Eligible;}
 void Begin(AField& F);
 void Step(AField& F,float Dt,bool JumpStart);
 void Pay(AField& F,int Index,const FVector& Position);
 FString Status()const;
};
void FluxGyreTrial(AField& F,float Previous);
