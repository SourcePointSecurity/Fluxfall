#pragma once
#include "CoreMinimal.h"
#include "GlassMarshalRules.h"
#include "Wildhunt.h"

class AField;
struct FHostile;
namespace ConvoyGiants {struct FRig;}
namespace GlassMarshal
{
bool Assemble(FHostile& B);
void Animate(AField& F,FHostile& B,float Dt,float Speed);
Wildhunt::FBodySample Sample(const FHostile& B,int Index);
void Reset(ConvoyGiants::FRig& R);
void Display(ConvoyGiants::FRig& R);
void Begin(AField& F,FHostile& B);
void Advance(AField& F,FHostile& B);
void Release(AField& F,FHostile& B);
float Hit(AField& F,FHostile& B,float Damage,bool Critical,bool Primed);
FString Prompt(const FHostile& B);
}

