#pragma once
#include "CoreMinimal.h"
#include "RecastRules.h"

class AField;
class UProceduralMeshComponent;

// One paid opportunity and at most one follow-up in flight per equipped slot.
struct FSpellRecast
{
    SpellRecast::FOffer Offer;
    SpellRecast::FMove Move;
    int32 Releases=0,Beats=0,Hits=0,Drains=0;
    int32 Pieces()const;
    void Paid(AField& F,int Slot,int School,float Strength);
    bool Attempt(AField& F,int Slot);
    void Tick(AField& F,int Slot,float Delta);
    void Clear();

private:
    using FMesh=TWeakObjectPtr<UProceduralMeshComponent>;
    FMesh Art[7];
    FVector Eye{},Right{},Point{},Height{},Heading{},Target{};
    TArray<TWeakObjectPtr<AActor>> Seen;
    double Age=0.;
    int32 Step=0,Count=0,Harvest=0;
    bool Aim(AField& F,int Id);
    FVector Fan(AField& F,double Fraction,double Side)const;
    FVector Disk(AField& F,double Fraction)const;
    void Start(AField& F);
    void Show(AField& F);
    void End();
    void Pulse(AField& F);
    void Zone(AField& F,FVector From,FVector To,double Radius,bool Unique);
    void Turret(AField& F);
    bool Hit(AField& F,int Index,FVector At);
};
