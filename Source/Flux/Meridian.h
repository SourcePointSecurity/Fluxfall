#pragma once
#include "CoreMinimal.h"

class AActor;
class AField;
struct FHostile;

// One major or district boss can be active. The high-energy turn
// is always tied to an actor rather than a reusable array index.
struct FMeridian
{
 enum class EPhase:uint8 { Rest, Ranging, Sweep };
 EPhase Phase=EPhase::Rest;
 TWeakObjectPtr<AActor> Pilot;
 FVector Origin=FVector::ZeroVector,Axis=FVector::ForwardVector;
 int32 Bearing=1;
 float Remaining=0;
 bool Hit=false;
 int32 Dodged=0, Caught=0, Collapses=0;
 static constexpr float SweepTime=.93f;
 static constexpr float Reach=2650.f;
 static constexpr float Angle=34.f;
 void Cancel();
 void Wind(AField& F,FHostile& B);
 void Fire(AField& F,FHostile& B);
 void Update(AField& F,float Dt);
 float HitScale(AField& F,FHostile& B,bool Critical,bool& Tally);
 bool Sweeping(const FHostile& B)const;
 FVector Along(double AngleDegrees)const;
 FVector Edge(AField& F,double Turn)const;
 static bool Glint(const FHostile& B);
};

