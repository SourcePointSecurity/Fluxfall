#pragma once
#include "CoreMinimal.h"
#include "CourtRules.h"

class AField;
class AActor;
class UProceduralMeshComponent;
struct FHostile;

namespace FoldedCourt
{
struct FRig;
struct FMember
{
    int32 Kind=0,Breaks=0;
    float Tell=0,Strike=0,Broken=0,Ward=0,Trace=0;
    bool Casting=false,Linked=false;
    TWeakObjectPtr<AActor> Patient,GuardedBy;
    TSharedPtr<FRig> Rig;
    TWeakObjectPtr<UProceduralMeshComponent> Tape;
    FVector Origin=FVector::ZeroVector,Axis=FVector::ForwardVector;
};
bool Recruit(AField& F,FHostile& B,int32 Override);
bool Bind(AField& F,FHostile& B);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
FVector Face(const FHostile& B);
FVector Tip(const FHostile& B,int Side=0);
bool Paint(AField& F,FHostile& B);
void Down(AField& F,FHostile& B);
bool MayTell(const AField& F,const FHostile& B);
void Start(AField& F,FHostile& B);
void Cue(AField& F,FHostile& B,float Before);
void Step(AField& F,FHostile& B,float Dt);
void Attack(AField& F,FHostile& B);
bool Cut(AField& F,FHostile& B,int32 Slot);
float Ward(AField& F,FHostile& B,float Power,bool Crit);
const TCHAR* Name(int32 Kind);
const TCHAR* Signal(const FHostile& B);
}
