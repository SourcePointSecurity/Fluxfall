#pragma once
#include "CoreMinimal.h"
#include "RescueRules.h"
#include "RescueRoute.h"

class AField;
class AFluxHUD;
class UCanvas;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;

// Campaign state stays on the profile. This object only owns the current room.
struct FRescue
{
    void Reset(AField& F);
    void Down(AField& F,const FHostile& B);
    void Step(AField& F,float Dt);
    void Draw(AFluxHUD& H,const AField& F,UCanvas& Canvas)const;

    DeadLetter::FRun Run;
    DeadLetter::FTrack Track;
    FVector At=FVector::ZeroVector;
    FVector Dish()const{return At+FVector(0,0,Run.State==DeadLetter::EState::Window?76.:54.);}
    TWeakObjectPtr<AActor> Body;
    bool Linked=false,InReach=false,Visible=false,Enough=false;
private:
    int32 Room=0;
    float Stride=0,Fold=0,Heading=0,Spin=0;
    bool Heard=false;
    TWeakObjectPtr<UProceduralMeshComponent> Parts[11];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[2];
    TWeakObjectPtr<AActor> Counted[2];
    bool Deploy(AField& F);
    void Pose(AField& F,float Dt);
    void Release();
};

void FluxRescueTrial(AField& F,float Previous);
