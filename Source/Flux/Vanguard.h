#pragma once
#include "CoreMinimal.h"
#include "VanguardRules.h"

class AField;
class AActor;
struct FHostile;

namespace Vanguard
{
struct FUnit
{
    int32 Kind=0,Breaks=0,Casts=0,Hits=0,Heals=0,Fizzles=0;
    float Broken=0,Run=0,Life=0,MaxLife=0,HalfWidth=0;
    int32 Rank=0; // Cosmetic rig and attack tuning for Expedition lieutenants.
    bool Telling=false,Mending=false,Bolts=false;
    FVector From{},To{},Left{},Right{},Previous{};
    TWeakObjectPtr<AActor> Patient;
};
bool Attach(AField& F,FHostile& B,int Override);
void Hurt(AField& F,FHostile& B,bool Crit);
void Down(AField& F,FHostile& B);
bool Permit(const AField& F,const FHostile& B);
void Begin(AField& F,FHostile& B);
void Pre(AField& F,FHostile& B,float Dt);
void Step(AField& F,FHostile& B,float Dt);
void Animate(AField& F,FHostile& B,float Dt,float Speed);
}
