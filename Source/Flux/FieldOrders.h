#pragma once
#include "CoreMinimal.h"
#include "FieldOrdersRules.h"

class AField;
class AActor;
class AFluxHUD;
class UCanvas;
struct FHostile;

// Actor identity survives swap-removal. No references into F.Bots cross a frame.
struct FFieldOrders
{
    struct FMember
    {
        TWeakObjectPtr<AActor> Actor;
        FVector Goal=FVector::ZeroVector;
        FieldOrders::ETask Task=FieldOrders::ETask::Hold;
        bool Planned=false,Shaded=false;
        float Probe=0,Blocked=0;
    };
    FieldOrders::FMachine State;
    FMember Team[FieldOrders::Capacity];
    FVector Forward=FVector::ForwardVector,Right=FVector::RightVector;
    FVector OfficerAt=FVector::ZeroVector,LastKnown=FVector::ZeroVector;
    bool Enabled=false,HoldFire=false;
    float Award=0;
    int32 Calls=0,Breaks=0,Starts=0,Denied=0,Moves=0,Concealed=0;
    void Reset(AField& F);
    void Tick(AField& F,float Dt);
    void Down(AField& F,const FHostile& B);
    bool TryTell(AField& F,FHostile& B);
    bool Release(AField& F,FHostile& B);
    bool Route(AField& F,const FHostile& B,FVector& Direction,float& Speed)const;
    bool Safe(AField& F,const FHostile& B,FVector Step,float Dt);
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
    int32 Slot(const FHostile& B)const;
private:
    void Scout(AField& F);
    void Resolve(AField& F);
    void Plan(AField& F,FHostile& B,int32 I,float Dt);
};
void FluxLongreachTrial(AField& F,float Previous);
