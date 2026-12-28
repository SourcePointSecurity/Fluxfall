#pragma once
#include "CoreMinimal.h"
#include "MaelRules.h"
#include "Wildhunt.h"
class AField;
struct FHostile;

namespace Maelstrom
{
bool CanStrafe(AField& F,const FHostile& B,FVector Step);
void Fit(AField& F,FHostile& B,float Dt);
void Wind(AField& F,FHostile& B);
void Fire(AField& F,FHostile& B);
void Update(AField& F,FHostile& B,float Dt);
void Change(AField& F,FHostile& B);
void Death(AField& F,FHostile& B);
bool Cut(AField& F,FHostile& B,int BodySlot);
void Spell(AField& F,FHostile& B,int School);
bool Active(const FHostile& B);
Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
FString Hint(const FHostile& B);
void Show(AField& F,const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line);
}
void FluxMaelstromTrial(AField& F,float Previous);
