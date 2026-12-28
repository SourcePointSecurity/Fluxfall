#pragma once
#include "CoreMinimal.h"

class AField;
struct FHostile;

namespace BellKeeper
{
void Start(AField& F,FHostile& B);
void StepFight(AField& F,FHostile& B,float Dt);
void Change(AField& F,FHostile& B);
void Death(AField& F,FHostile& B);
bool BreakBell(AField& F,FHostile& B,int Slot);
const TCHAR* Hint(const FHostile& B);
void Telegraph(const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line);
}
