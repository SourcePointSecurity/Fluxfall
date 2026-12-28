#pragma once
#include "CoreMinimal.h"

struct FHostile;
class AField;
class USceneComponent;

namespace StormWarden {
 void Silence(FHostile& B);
 void Mount(int32 Type,int32 Slot,USceneComponent& Part);
 bool Pose(AField& F,FHostile& B,float Dt,float Windup,float Recoil,float Travel,float Bank);
 float Impact(AField& F,FHostile& B,bool Crit,bool& Counted,const FVector& Incoming=FVector::ZeroVector);
 void Attack(AField& F,FHostile& B);
}

