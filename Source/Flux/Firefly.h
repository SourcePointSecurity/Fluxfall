#pragma once
#include "CoreMinimal.h"
#include "FireflyRules.h"

class AField;
class AFluxHUD;
class UCanvas;
struct FHostile;
namespace FireflyView { struct FRig; }

struct FFirefly
{
 Crew::FCast Kit;
 FireflyRules::FScore Score;
 TSharedPtr<FireflyView::FRig> Rig;
 FVector Fox=FVector::ZeroVector;
 float Facing=0,Stride=0,Glow=0,Elapsed=0;
 int32 Diverted=0,Hits=0,Level=1;
 float Granted=0,Restored=0;
 bool Active()const{return Running;}
 bool Window()const{return Running&&FireflyRules::FScore::Inside(Kit,Elapsed,true);}
 int32 Notes()const{return Score.Count;}
 bool CanPlace(AField& F);
 bool Recall(AField& F);
 void Begin(AField& F);
 void Consider(AField& F,FHostile& B);
 void Contact(AField& F,float Launched,bool Crit);
 void Update(AField& F,float Dt);
 void Reset(AField& F);
 void Draw(AFluxHUD&,AField&,UCanvas&)const;
private:
 bool Running=false,Stopped=false;
 float Result=0,DivertSound=0;
 FVector Forward=FVector::ZeroVector;
 void Release(AField& F,bool Manual);
 void Pose(AField& F,float Speed);
};
#if !UE_BUILD_SHIPPING
void FluxFireflyTrial(AField&,float);
#endif
