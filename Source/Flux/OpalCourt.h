#pragma once
#include "CoreMinimal.h"
#include "SummitAct.h"

class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;
namespace OpalCourt
{
struct FRig
{
    SummitAct::FPose Pose;
    UProceduralMeshComponent* Part[12]={};
    TWeakObjectPtr<UMaterialInstanceDynamic> Eye;
    int32 Color=-1,Volley=0;
    float Echo=0;
};
bool Bind(AField& F,FHostile& B,int32 Requested);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
void Raise(AField& F,FHostile& B);
void Attack(AField& F,FHostile& B);
void Advance(AField& F,FHostile& B,float Dt);
void Pounce(AField& F,FHostile& B,float Dt);
void Hurt(AField& F,FHostile& B,bool Crit);
FVector Eye(const FHostile& B);
}
