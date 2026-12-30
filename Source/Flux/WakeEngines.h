#pragma once
#include "CoreMinimal.h"
#include "WakeEngineRules.h"
#include "Wildhunt.h"

class AField;
struct FHostile;
namespace ConvoyGiants {struct FRig;struct FVisit;}
namespace WakeEngines
{
struct FRoute
{
    FVector Origin=FVector::ZeroVector,Destination=FVector::ZeroVector,Point=FVector::ZeroVector;
    FVector Bow=FVector::ZeroVector;
    float Rise=0;
    bool Good=false,Spent=false,Returned=false;
};
struct FDavit
{
    FTravel Travel;
    FRoute Routes[MaxShells];
    int Salvaged=0,Deflected=0,Collisions=0,Hits=0,Launched=0,Fired=0,Missed=0;
    float Echo=0,Wheel=0;
    bool Armed=false;
};
bool Assemble(FHostile& B,bool Crane);
void Animate(AField& F,FHostile& B,float Dt,float Speed);
void Reset(ConvoyGiants::FRig& R);
Wildhunt::FBodySample Sample(const FHostile& B,int I);
void Begin(AField& F,FHostile& B);
void Release(AField& F,FHostile& B);
void Advance(AField& F,FHostile& B,float Dt);
float Contact(AField& F,FHostile& B,float Amount,bool Critical,bool Primed);
bool Deflect(AField& F,FVector Origin,FVector Aim,float ReachCM);
float Indicator(const FHostile& B);
FString Prompt(const FHostile& B);
FString Receipt(const ConvoyGiants::FVisit& V);
}
