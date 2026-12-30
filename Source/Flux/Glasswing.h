#pragma once
#include "CoreMinimal.h"
#include "GlasswingRules.h"
#include "Wildhunt.h"

class AField;
struct FHostile;
struct FProofSetup;
namespace Glasswing
{
struct FFlight
{
 FCycle Cast;
 FVector End[2]={FVector::ZeroVector,FVector::ZeroVector};
 FVector Axis=FVector::ForwardVector;
 float Spread=0,Altitude=0,Offer=0,Slump=0,Peak=0;
 int PracticeIndex=-1;
 bool Practice=false,Compact=false;
};
inline const TCHAR* Name(int K){return K==Bell?TEXT("BELLWING"):TEXT("GLASSWING");}
inline const TCHAR* Hint(int K){return K==Bell?TEXT("HIT IRIS / TWIN RINGS"):TEXT("HIT IRIS / CROSSBOLT");}
bool Recruit(AField& F,FHostile& B,float Stock);
bool Practice(AField& F,FHostile& B,int K);
void Drill(AField& F,FHostile& B,float Dt,double Clock);
void Prepare(AField& F,FHostile& B,float Dt);
void Animate(AField& F,FHostile& B,float Dt,float Speed);
void Tell(AField& F,FHostile& B);
void Release(AField& F,FHostile& B);
Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
float Hit(AField& F,FHostile& B,float Damage,bool Crit);
void Death(AField& F,FHostile& B);
bool BonusPart(const AField& F,const FHostile& B);
FString Progress(const FHostile& B,bool Started,bool Complete);
}
