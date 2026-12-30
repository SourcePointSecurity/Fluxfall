#pragma once
#include "CoreMinimal.h"
#include "PathCatalog.h"

class AActor;
class AField;
struct FHostile;

// A cast is a short-lived record of the chosen action. It has no ownership
// of world components, no independent timers and no profile persistence.
// Actor identity survives hit reactions, deaths and compacted enemy arrays.
struct FPathAction
{
 using FTarget=TWeakObjectPtr<AActor>;
 using FList=TArray<FTarget,TInlineAllocator<6>>;
 int Hero=INDEX_NONE;
 int Pulses=0,Remaining=0,Hits=0,Blocks=0;
 float Started=0,Duration=0,NextFX=0,Last=0,Power=0;
 FVector From=FVector::ZeroVector,At=FVector::ZeroVector;
 FVector Heading=FVector::ForwardVector,Across=FVector::RightVector;
 FVector Low=FVector::ZeroVector,High=FVector::ZeroVector;
 FTarget Main;
 FList Seen,Returned;
 bool Charged=false,StartedReturn=false;
 bool OperatorAlternate=false;
 bool Playing(int H,float Now)const{return Hero==H&&Duration>0&&Started<=Now&&Now<Started+Duration;}
 // Build may reject a blocked or missing target. Only Start can spend it.
 bool Build(AField& F,int H,const FVector& Site,bool HadShell,bool NetCaught,FString& Why);
 void Start(AField& F);
 void Step(AField& F);
 void Distract(AField& F,FHostile& B);
 float Exposure(const AField& F,const FHostile& B,int Operator)const;
private:
 bool Affect(AField& F,AActor* Target,float Scale,bool Returning=false);
 void Ring(AField& F,double Inner,double Outer,int Cap,float Factor);
 void Sweep(AField& F,const FVector& Begin,const FVector& End,double Radius,int Cap,float Factor,bool Returning=false);
 void Branch(AField& F);
 void Screen(AField& F);
 void Draw(AField& F,float Seconds);
 void OperatorImpact(AField& F,FHostile& B);
 void OperatorStroke(AField& F,const FVector& Hand);
};

