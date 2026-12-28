#pragma once
#include "CoreMinimal.h"
#include "CircuitRules.h"

class AField;
class UFluxSave;
class AFluxHUD;
class UCanvas;

struct FCircuit
{
    FString Header,Detail;
    int Region=-1;
    void Reset();
    void Land(AField& F,int Layout,int Target);
    bool Done(const AField& F,int Layout,int Target) const;
    void Step(AField& F);
    static void Repair(UFluxSave& P);
    static void Chart(AFluxHUD* HUD,UCanvas* Layer,AField& F,float C,float M,float U);
    static bool Badge(AFluxHUD* HUD,int R,float X,float Y,float Size,float U);
    static const TCHAR* Trade(int R);
};
