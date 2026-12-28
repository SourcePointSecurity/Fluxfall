#pragma once
#include "CoreMinimal.h"
#include "Arena.h"
#include "BreadcrumbPath.h"

class AField;
class AFluxHUD;
class UCanvas;

struct FBreadcrumbs
{
    enum class EFocus : uint8 { Auto, First, Second, Strongbox, Off };
    enum class EGoal : uint8 { None, Relay, Start, GateA, GateB, Finish, Survey, Chest, Enemy, Valve };
    EFocus Mode=EFocus::Auto;
    EGoal Goal=EGoal::None;
    FBreadcrumbPath Path,Other;
    FVector Destination=FVector::ZeroVector;
    float Refresh=0,Hidden=0,Steady=0;
    bool Classic=false,Obstructed=false;
    void Reset();
    void Cycle(AField& F);
    void Tick(AField& F,float Dt,bool Force=false);
    bool Guided(FVector Target)const;
    bool Visible(const AField& F)const;
    void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas,bool Chart)const;
};
void FluxBreadcrumbTrial(AField& F,float Previous);
