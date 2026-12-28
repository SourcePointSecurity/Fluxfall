#pragma once
#include "CoreMinimal.h"
#include "CaravanRules.h"
#include "CaravanVisual.h"

class AField;
struct FHostile;

namespace Caravan
{
bool Recruit(AField& F,FHostile& B,int Override);
bool MayTell(const AField& F,const FHostile& B);
void Start(AField& F,FHostile& B);
void Step(AField& F,FHostile& B,float Dt);
void Cue(AField& F,FHostile& B,float Before);
void Attack(AField& F,FHostile& B);
void Wound(AField& F,FHostile& B,float Damage,bool Crit);
void Intro(AField& F);
FString Claim(AField& F,const FUnit& Unit);
FString Header(const AField& F,const FHostile& B);
const TCHAR* Prompt(const FHostile& B,bool Paid);
}
