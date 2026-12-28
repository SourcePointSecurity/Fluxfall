#pragma once
#include "CoreMinimal.h"
#include "StitchRules.h"

class AField;
class AFluxHUD;
class UCanvas;
struct FHostile;
struct FVolley;

// A sector-local state machine. The persistent unlock is always recovered
// from the equipped weapon's existing Precision rank.
struct FThreadField
{
 Crossstitch::FClock Time;
 TWeakObjectPtr<AActor> First,Slowed[Crossstitch::Limit];
 FVector A=FVector::ZeroVector,B=FVector::ZeroVector;
 uint32 Session=0;
 int Gun=-1;
 float Paint=0,Feedback=0,Quiet=0;
 bool Introduced=false,Explained=false;
 void Reset(){*this=FThreadField{};}
 void Tick(AField& F,float Dt);
 void Hit(AField& F,FHostile& Target,int Id,uint32 Trigger);
 float Pace(AField& F,const FHostile& Target,float Factor);
 bool Intercept(AField& F,const FVolley& Round,FVector End,FVector Player);
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas,bool Compact) const;
#if !UE_BUILD_SHIPPING
 int Lines=0,Cuts=0;
#endif
};
