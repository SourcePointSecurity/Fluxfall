#pragma once
#include "CoreMinimal.h"
#include "VocationRules.h"
#include "VocationMastery.h"
#include "Vocation.generated.h"

USTRUCT()
struct FFluxVocation
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) int32 Selected=INDEX_NONE;
 int32 PoweredId=INDEX_NONE; // runtime only, never serialized or inherited
 UPROPERTY(SaveGame) TArray<int64> Training;
 UPROPERTY(SaveGame) TArray<int32> Experience;
 UPROPERTY(SaveGame) TArray<int32> Focus;
 int32 FocusOf(int32 Id)const{
  return FluxClasses::Valid(Id)&&Focus.IsValidIndex(Id)?FluxClasses::CleanFocus(Code(Id),Focus[Id]):0;
 }
 int32 XP(int32 Id)const{return FluxClasses::Valid(Id)&&Experience.IsValidIndex(Id)?FluxMastery::Advance(Experience[Id],0):0;}
 int32 Mastery(int32 Id)const{return FluxMastery::Rank(XP(Id));}
 bool Gain(int32 Id,int32 Earned){
  if(!FluxClasses::Valid(Id)||Earned<=0)return false;
  Experience.SetNumZeroed(FluxClasses::Count);
  const int32 Old=Mastery(Id);
  Experience[Id]=FluxMastery::Advance(XP(Id),Earned);
  return Mastery(Id)>Old;
 }
 // In 1.2.0 the only saved role was Spec. A missing entry inherits it.
 int32 Active(int32 Spec)const{return FluxClasses::Effective(Selected,Spec);}
 int64 Code(int32 Id)const{return FluxClasses::Valid(Id)&&Training.IsValidIndex(Id)?Training[Id]:0;}
 void Repair(int32 Spec,int32 Level){
  // Early builds stored 23 classes. Highwater stored 96. Never turn a
  // stray role ID into a new class just because its number is now in use.
  const bool Original=Training.Num()<=FluxClasses::Original&&Experience.Num()<=FluxClasses::Original&&Focus.Num()<=FluxClasses::Original;
  const bool BeforeSea=Training.Num()<=FluxClasses::Helmsman&&Experience.Num()<=FluxClasses::Helmsman&&Focus.Num()<=FluxClasses::Helmsman;
  if((Original&&FluxClasses::Extended(Selected))||(BeforeSea&&Selected>=FluxClasses::Helmsman))Selected=INDEX_NONE;
  Selected=Active(Spec);PoweredId=INDEX_NONE;
  Training.SetNumZeroed(FluxClasses::Count);
  Experience.SetNumZeroed(FluxClasses::Count);
  Focus.SetNumZeroed(FluxClasses::Count);
  for(int Id=0;Id<FluxClasses::Count;++Id){
   Experience[Id]=XP(Id);
   Training[Id]=FluxClasses::Trim(Training[Id],FluxMastery::Budget(Level,Mastery(Id)),FluxClasses::EchoPoints(Mastery(Id)));
   Focus[Id]=FluxClasses::CleanFocus(Training[Id],Focus[Id]);
  }
 }
 bool Set(int32& Spec,int32 Level,int32 Id,int64 Value,int32 Pins=INDEX_NONE,bool Range=false){
  const int RankValue=Range?FluxMastery::MaxRank:Mastery(Id);
  if(!FluxClasses::Valid(Id)||!FluxClasses::Legal(Value,FluxMastery::Budget(Level,RankValue),FluxClasses::EchoPoints(RankValue)))return false;
  if(Pins!=INDEX_NONE&&FluxClasses::CleanFocus(Value,Pins)!=Pins)return false;
  Focus.SetNumZeroed(FluxClasses::Count);
  Focus[Id]=FluxClasses::CleanFocus(Value,Pins==INDEX_NONE?Focus[Id]:Pins);
  Training.SetNumZeroed(FluxClasses::Count);
  Training[Id]=Value;Spec=FluxClasses::Base(Id);Selected=Id;
  return true;
 }
};
