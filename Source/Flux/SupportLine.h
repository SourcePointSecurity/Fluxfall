#pragma once
#include "CoreMinimal.h"
#include "FlankRules.h"

class AField;
class AActor;
struct FHostile;

struct FFlankAction
{
    TWeakObjectPtr<AActor> Patient;
    FVector Spacing=FVector::ZeroVector;
    int Marks=0;
    bool Forecast=false,Repair=false,Seen=false;
};
struct FSupportLine
{
    FlankRules::FGate Gate;
    TWeakObjectPtr<AActor> Lead,Yield;
    FVector Goal=FVector::ZeroVector;
    float Until=0,Probe=0,Audio=0,Spacing=0,Hold=0;
    bool Enabled=false,Working=false,Pressed=false,Threat=false,Pending=false;
    int32 Links=0,Freed=0,Aborted=0,Denied=0,Hazards=0,Steps=0,Marked=0,Heals=0,Released=0;
    void Reset(AField& F);
    void Tick(AField& F,float Dt);
    bool Allow(AField& F,const FHostile& B)const;
    void Begin(AField& F,FHostile& B);
    bool Release(AField& F,FHostile& B);
    bool Post(AField& F,const FHostile& B,FVector& Route,float& Rate);
    bool Safe(AField& F,const FHostile& B,FVector Step);
    void Draw(AField& F,TFunctionRef<void(FVector,FVector,int,double)> Line)const;
private:
    void Pair(AField& F,FHostile& B);
    void Clear(AField& F,bool Lost);
};
void FluxFlankTrial(AField& F,float Previous);
