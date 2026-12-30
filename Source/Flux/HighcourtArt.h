#pragma once

#include "CoreMinimal.h"

class AField;
class UTexture2D;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FHostile;

namespace HighcourtArt
{
// Components belong to the hostile's actor. They survive the transition
// to a wreck and cannot keep a despawned actor or finish alive.
struct FRig
{
    static constexpr int Capacity=40;
    TWeakObjectPtr<UProceduralMeshComponent> Mesh[Capacity];
    TWeakObjectPtr<UMaterialInstanceDynamic> Light[2];
    TWeakObjectPtr<UTexture2D> Stock,Die;
    int Id=INDEX_NONE,Parts=0,Triangles=0,Sections=0;
    int Last[2]={INDEX_NONE,INDEX_NONE};
    // Probe budget and directional obstruction response. Left, right,
    // overhead and aft panels fold independently away from nearby solids.
    int Queries=0,Folds=0,Side=0;
    float Cover[4]{},Goal[4]{},Signal[5]{};
    float LastAge=-1.f,Next=0.f,Started=0.f;
    double Rotor=0.;
    bool Finished=false;
    bool Bound() const;
};

// Fit after the host rig is bound. Pose once per simulation step after
// its transforms are final. Tell, Open and Surge span 0..1, Phase 0..2.
TSharedPtr<FRig> Fit(AField& F,FHostile& B,int Id);
void Pose(AField& F,FHostile& B,FRig& Rig,float Tell,float Open,float Surge,int Phase);
}
