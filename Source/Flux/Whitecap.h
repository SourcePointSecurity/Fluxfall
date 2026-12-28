#pragma once
#include "WhitecapRules.h"
#include "Longreach.h"

class AField;
class AFluxHUD;
class UCanvas;
class UCharacterMovementComponent;
struct FHostile;
namespace Whitecap
{
struct FWeather
{
    Longreach::FStation Gear;
    FRun Run;
    TWeakObjectPtr<UCharacterMovementComponent> Movement;
    float Friction=0,Decel=0,Brake=0,Peak=0;
    double Intro=0;
    int32 Lane=-1,Face=0;
    bool On()const{return Gear.Plan.Id>=0;}
    void Begin(AActor* Owner,Longreach::FPlan&& Plan,const TArray<Longreach::FPort>& Ribs);
    void Move(AField& F,float Dt,bool Sprint,bool Aiming,FVector Input);
    void Restore();
    void ResetMotion();
    float EnemyRate(UWorld* World,const FHostile& B)const;
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
    void Chart(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
};
}
Whitecap::FWeather* FluxWinter(UWorld* World);
bool FluxIceRoof(UWorld* World,FVector Position);
void FluxWhitecapTrial(AField& F,float Previous);
