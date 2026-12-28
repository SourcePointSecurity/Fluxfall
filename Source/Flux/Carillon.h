#pragma once
#include "CoreMinimal.h"
#include "CarillonScore.h"
#include "Wildhunt.h"

class AField;
class AActor;
struct FHostile;
class USceneComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace Carillon
{
UMaterialInstanceDynamic* Load(UProceduralMeshComponent* Mesh,const TCHAR* Name);

// Unique to a live clock. Carried over to the existing wreck actor for
// the collapse. Components remain owned by that actor, never by the HUD.
struct FRig
{
    USceneComponent *Hull=nullptr,*Spire=nullptr,*Crown=nullptr,*Pendulum=nullptr,*Plate=nullptr;
    USceneComponent *Bell[3]={},*Arm[2]={},*Leg[4]={},*Foot[4]={};
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[5];
    int Last[5]={-1,-1,-1,-1,-1};
    FPhrase Phrase;
    FScore Score;
    float Full=1,Passage=1,Age=0,Step=0,Recoil=0,Shift=0,Wave=0,Recent=0;
    double Dial=120.,Origin=120.,Travel=0.;
    FVector Examined=FVector(1.e8),AimPoint=FVector::ZeroVector;
    int Pieces=0,Triangles=0,Sections=0,Stage=0,Rung=0,Breaks=0;
    int Tells=0,Launches=0,Bolts=0,Zones=0,Obstructed=0;
    bool Locked=false,Alive=true;
};

void Bind(AField& F,FHostile& B);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
void Wind(AField& F,FHostile& B);
void Track(AField& F,FHostile& B);
void Fire(AField& F,FHostile& B);
void Change(AField& F,FHostile& B);
bool Ring(AField& F,FHostile& B);
void Death(AField& F,FHostile& B);
void Fall(AField& F,AActor* Body,FRig& R,float Time,float Dt);
bool Active(const FHostile& B);
FVector Aim(const FHostile& B);
FVector Socket(const FHostile& B,int Index);
FVector Hammer(const FHostile& B,int Hand);
FVector Bob(const FHostile& B);
Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
void Telegraph(AField& F,const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line);
FString Hint(const FHostile& B);
}
void FluxCarillonTrial(AField& F,float Previous);
