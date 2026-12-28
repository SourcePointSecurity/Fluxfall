#pragma once
#include "CoreMinimal.h"
#include "TitanBeamRules.h"
#include "Wildhunt.h"

class AField;
class USceneComponent;
class UMaterialInstanceDynamic;
class UAudioComponent;
struct FHostile;
namespace TitanBeam
{
struct FRig
{
    USceneComponent *Hull=nullptr,*Arm[2]={},*Fist[2]={},*Lamp[2]={},*Glass[2]={};
    TWeakObjectPtr<UMaterialInstanceDynamic> LEDs[3];
    TWeakObjectPtr<UAudioComponent> Voice;
    FHeat Heat;
    FVector ScanAt=FVector(1.e8),Goal=FVector::ZeroVector,Across=FVector::ZeroVector;
    FVector Source=FVector::ZeroVector,End=FVector::ZeroVector;
    float Age=0,Walk=0,Roll=0,Full=1,Space=1,Burn=0,Flinch=0,Clock=0,Flash=0;
    int Tone[3]={},Pieces=0,Triangles=0,Sections=0,Tells=0,Counters=0,Lines=0,Contacts=0,Clips=0,Slams=0,Fans=0;
    bool Alive=true,Lesson=false;
};
void Bind(AField& F,FHostile& B);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
void Update(AField& F,FHostile& B,float Dt);
void Wind(AField& F,FHostile& B);
void Fire(AField& F,FHostile& B);
void Overload(AField& F,FHostile& B);
void End(FHostile& B);
void Death(AField& F,FHostile& B);
bool Cut(AField& F,FHostile& B,int Slot);
bool Active(const FHostile& B);
FVector Lens(const FHostile& B,int I);
FVector Face(const FHostile& B);
Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
FString Hint(const FHostile& B);
void Show(AField& F,const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Strip);
}
void FluxTitanBeamTrial(AField& F,float Previous);
