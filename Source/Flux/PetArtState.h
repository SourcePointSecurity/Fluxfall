#pragma once
#include "CoreMinimal.h"
#include "BondArts.h"
class AActor;

struct FPetArtState
{
 FieldPet::Arts::FClock Meter;
 FieldPet::Arts::FPlan Plan;
 TWeakObjectPtr<AActor> Subject;
 TArray<TWeakObjectPtr<AActor>,TInlineAllocator<4>> Visited;
 FVector Point=FVector::ZeroVector,Last=FVector::ZeroVector;
 double Time=0,Retry=0,Confirmed=-1;
 float Cue=0,ChargeCue=0,Power=0;
 int Gun=INDEX_NONE,Next=0,Releases=0,Beats=0,Hits=0;
 bool Paid=false;
 bool Active()const{return FieldPet::Valid(Plan.Id);}
 bool Winding()const{return Active()&&!Paid;}
 bool Aiming()const{return Paid&&Plan.Id==FieldPet::Cirrus&&!Next&&Confirmed<0;}
 double Life()const{
  return Plan.Id==FieldPet::Cirrus&&Confirmed>=0?Confirmed+.51:Plan.Life();
 }
 void Stop()
 {
  Subject.Reset();Visited.Reset();
  Plan={};Time=0;Confirmed=-1;Power=0;Next=0;
  Paid=false;Retry=.22;
 }
};
