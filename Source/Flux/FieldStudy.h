#pragma once
#include "CoreMinimal.h"
#include "FieldcraftCore.h"
#include "FieldStudy.generated.h"

USTRUCT()
struct FFieldStudy
{
 GENERATED_BODY()
 // Zero is the original reload. No old profile opts in automatically.
 UPROPERTY(SaveGame) int32 Active=0;
 UPROPERTY(SaveGame) FIntVector Lessons=FIntVector::ZeroValue;
 UPROPERTY(SaveGame) FIntVector Branches=FIntVector::ZeroValue;
 UPROPERTY(SaveGame) bool Steady=false;
 int Marks(int Page,bool Loan=false)const{
  using namespace FluxFieldcraft;
  return School(Page)?Loan?Cap:Safe(Lessons[Page]):0;
 }
 int Bits(int Page,bool Loan=false)const{
  return FluxFieldcraft::School(Page)?FluxFieldcraft::Plan(Branches[Page],Marks(Page,Loan)):0;
 }
 int Word(bool Loan=false)const{
  return Active>0&&Active<=3?FluxFieldcraft::Code(Active-1,Bits(Active-1,Loan)):0;
 }
 void Repair(){
  for(int I=0;I<FluxFieldcraft::Schools;++I){
   Lessons[I]=Marks(I);Branches[I]=Bits(I);
  }
  Active=FMath::Clamp(Active,0,3)==Active?Active:0;
 }
 bool CanUse(int Value,bool Loan=false)const{
  return FluxFieldcraft::Reachable(Value,Marks(FluxFieldcraft::PageOf(Value),Loan));
 }
 bool Choose(int Value,bool Loan=false){
  if(!CanUse(Value,Loan))return false;
  const int Page=FluxFieldcraft::PageOf(Value);
  Active=Page+1;
  if(Page>=0)Branches[Page]=FluxFieldcraft::BitsOf(Value);
  return true;
 }
 int Earn(int Page,int Points){
  if(!FluxFieldcraft::School(Page)||Active!=Page+1||Points<1||Points>2)return 0;
  const int Old=Marks(Page);
  Lessons[Page]=FluxFieldcraft::Gain(Old,Points);
  return Lessons[Page]-Old;
 }
};
