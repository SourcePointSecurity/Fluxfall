#pragma once

#include "CoreMinimal.h"
#include "BreakshoreFaunaRules.h"

class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FHostile;
namespace Wildhunt {struct FBodySample;}
namespace FluxLife {struct FFrame;}

namespace BreakshoreFauna
{
enum EPart : int {
    Core,Face,Eye,Tail,LeftWing,RightWing,LeftFin,RightFin,
    LeftFoot,RightFoot,LeftClaw,RightClaw,Parts
};
struct FRig
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh[Parts];
    TWeakObjectPtr<UMaterialInstanceDynamic> Light;
    FTransform Local[Parts];
    FVector Axis=FVector::ForwardVector;
    FVector Pin[4]{};
    int Species=0,Triangles=0,Releases=0,Hits=0,Breaks=0,Mask=0,Beat=0;
    bool Low=false,Armed=false;
};
bool Bind(FHostile& B,int Id,int Paint,bool Low);
void Pose(FHostile& B,const FluxLife::FFrame& Frame);
FVector Body(const FHostile& B);
FVector Lens(const FHostile& B);
FVector Port(const FHostile& B,int Side);
Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
void Think(AField& F,FHostile& B,float Dt);
void Follow(const AField& F,const FHostile& B,bool Pursuing,FVector& Heading,float& Rate);
void Tell(AField& F,FHostile& B);
void AimLine(AField& F,FHostile& B,float Before);
void Attack(AField& F,FHostile& B);
bool Charge(AField& F,FHostile& B,float Dt);
float Hit(AField& F,FHostile& B,float Amount,bool Crit);
void Scatter(AField& F,const FHostile& B);
}
