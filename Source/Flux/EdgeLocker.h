#pragma once
#include "CoreMinimal.h"
#include "EdgeLaw.h"
#include "EdgeArtsRules.h"
#include "EdgeLocker.generated.h"

USTRUCT()
struct FFluxEdgeLocker
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) TArray<int32> Stock;
 UPROPERTY(SaveGame) TArray<int32> Tune;
 UPROPERTY(SaveGame) TArray<int32> XP;
 UPROPERTY(SaveGame) TArray<int32> Forms;
 UPROPERTY(SaveGame) TArray<int32> Techniques;
 UPROPERTY(SaveGame) int32 Equipped=0;
 UPROPERTY(SaveGame) int32 Layout=0;
 UPROPERTY(SaveGame) bool Repeat=true;
 void Repair();
 bool Owned(int Id)const{return EdgeLaw::Valid(Id)&&Stock.IsValidIndex(Id)&&Stock[Id]>0;}
 int Skill(int Family)const{return Forms.IsValidIndex(Family)?Forms[Family]:0;}
 int Marks(int Family)const{return XP.IsValidIndex(Family)?XP[Family]:0;}
 int Worn()const{return Owned(Equipped)?Equipped:0;}
 int Temper(int Id)const{return Tune.IsValidIndex(Id)?Tune[Id]:0;}
 int Copies(int Id)const{return Stock.IsValidIndex(Id)?Stock[Id]:0;}
 int Total()const;
 bool Equip(int Id);
 bool Recall(int Id,int Code,int Art=INDEX_NONE);
 int ArtChoice(int Family)const{
  return Techniques.IsValidIndex(Family)?EdgeArts::Repair(Techniques[Family],Marks(Family)):0;
 }
 bool SetArt(int Family,int Route);
 int Award(int Kills,int Level,int Seed,bool Major);
 bool Adapt(int Id,int& Alloy);
 bool Learn(int Family,int Node);
 bool Gain(int Id,int Amount);
 EdgeLaw::FStats Stats(int Id,int Level)const;
};
