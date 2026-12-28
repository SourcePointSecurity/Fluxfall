#pragma once
#include "CoreMinimal.h"
#include "CrewRules.h"
#include "SunRules.h"

class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

struct FHelio
{
    Crew::FCast Kit;
    FVector Anchor=FVector::ZeroVector,Edge=FVector::ZeroVector,Front=FVector::ZeroVector;
    FVector Prev=FVector::ZeroVector;
    float Half=0,Elapsed=0,Flash=0,Notice=0,Frame=0;
    int Level=1,Charges=0,Pulses=0,Hits=0;
    bool Running=false,Perfect=false,Crossed=false;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Parts;
    TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Lamps;

    bool Active() const {return Running;}
    bool CanPlace(AField& F);
    void Begin(AField& F);
    void Update(AField& F,float Dt);
    void Reset(AField& F);
    bool Parry(AField& F,FVector At,FVector Origin,FVector Velocity);
    FString Status() const;
private:
    void Finish(AField& F);
    void Build(AField& F);
    void Pose(AField& F);
    void Strike(AField& F,bool Wave);
    void Cross(AField& F);
};
