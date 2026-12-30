#pragma once
#include "CoreMinimal.h"
#include "ImpactMotion.h"
#include "RailSoles.h"

class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FHostile;
struct FWreck;

namespace ImpactRig
{
struct FFall
{
    ImpactMotion::FStart Start;
    RailSoles::FGrade FeetSurface;
    TWeakObjectPtr<UProceduralMeshComponent> Part[12];
    TWeakObjectPtr<UMaterialInstanceDynamic> Signal;
    TWeakObjectPtr<UProceduralMeshComponent> Implement;
    SightlineMotion::FJoint Grasp;
    FLinearColor Initial=FLinearColor::Black;
    FVector FloorPivot=FVector::ZeroVector;
    FQuat ActorYaw=FQuat::Identity,Plane=FQuat::Identity,Stance=FQuat::Identity;
    float Hip=85,Shift=0,Air=0,Climb=0;
    int32 Level=8;
    bool Tilt=false,Seam=false,Settled=false;
};
bool Classic();
void React(const AField& F,FHostile& B,float Amount,bool Critical);
TSharedPtr<FFall> Capture(const AField& F,const FHostile& B,bool Critical);
void Step(FWreck& W);
}
