#pragma once
#include "CoreMinimal.h"
#include "ShellBeastRules.h"
#include "Wildhunt.h"
#include "Glasswing.h"
#include "SaltVow.h"

class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FHostile;
namespace ShellBeasts
{
struct FRig
{
    FShell State;
    TSharedPtr<Glasswing::FFlight> Wings;
    TSharedPtr<SaltVow::FState> Vow;
    TWeakObjectPtr<UProceduralMeshComponent> Part[22];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamp[10];
    float Cycle=0,Filter=0,Decide=0,Light=-10;
    int Preview=0;
    bool Cracked=false;
};
bool Recruit(AField& F,FHostile& B,int Override,float StockHP);
void Prepare(AField& F,FHostile& B,float Dt);
void Tell(AField& F,FHostile& B);
void Attack(AField& F,FHostile& B);
void Animate(AField& F,FHostile& B,float Dt,float Pace);
float Hit(AField& F,FHostile& B,float Damage,bool Crit);
void Death(AField& F,FHostile& B);
Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
inline const TCHAR* Name(int Family){
    if(SaltVow::Kind(Family))return SaltVow::Name(Family);
    return Glasswing::Kind(Family)?Glasswing::Name(Family):Family==KilnCrab?TEXT("KILN CRAB"):TEXT("NEEDLETAIL");
}
inline const TCHAR* Hint(const FShell& S){
    if(!S.Telling)return TEXT("EXPOSED  /  +35% DAMAGE");
    if(SaltVow::Kind(S.Family))return SaltVow::Hint(S.Family,S.Tight);
    return Glasswing::Kind(S.Family)?Glasswing::Hint(S.Family):
        S.Family==KilnCrab?TEXT("SHOOT BOILER / FAN"):TEXT("HIT SPINE / TWIN SHOT");
}
}

