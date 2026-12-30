#pragma once
#include "CoreMinimal.h"
#include "HighcourtRules.h"
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UFluxSave;
struct FHostile;
namespace HighcourtArt{struct FRig;}
namespace Highcourt
{
struct FFight
{
    FClock Run;
    FStencil Mark;
    FVector Aim=FVector::ZeroVector,Origin=FVector::ZeroVector;
    FVector Forward=FVector::ForwardVector,Side=FVector::RightVector;
    TWeakObjectPtr<UProceduralMeshComponent> Paint;
    TWeakObjectPtr<UMaterialInstanceDynamic> Ink;
    TWeakObjectPtr<UMaterialInstanceDynamic> Bed;
    TSharedPtr<HighcourtArt::FRig> Rig;
    float Flash=0,Trail=0,TurnTime=0,Engaged=0;
    int Obstructed=0,Missed=0,Opened=0,Impacts=0,Draws=0,Parts=0;
    bool Inside(FVector Here)const;
};
int Select(const AField& F);
FString Title(int Id);
FString Name(const AField& F);
FString Name(const FHostile& B);
FString Counter(int Id);
const TCHAR* Call(EStrike Strike);
FString Instruction(const FHostile& B);
bool Exclusive(const FHostile& B);
float Meter(const FHostile& B);
FLinearColor Tone(int Id);
bool Bind(AField& F,FHostile& B,int Id);
void Deploy(AField& F,FHostile& B);
void Pose(AField& F,FHostile& B);
void Strike(FHostile& B,float Lost,bool Crit);
void Advance(AField& F,FHostile& B,float Dt);
void Death(AField& F,FHostile& B);
void Award(AField& F,const FHostile& B,bool First);
int Collect(UFluxSave& Save,int Id,bool Medal);
int Medals(const UFluxSave& Save);
void DrawStamp(AField& F,FHostile& B);
void Release(AField& F,FHostile& B,bool Broken);
void Pulse(AField& F,FHostile& B,float Dt);
}
