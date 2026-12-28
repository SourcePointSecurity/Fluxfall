#include "PetLaurel.h"
#include "Field.h"
#include "AudioFX.h"

FString PetLaurel::Description(int Pet,int Idx,int Grade)
{
 if(!FieldPet::Valid(Pet)||!Choice(Idx)||Grade<1)return TEXT("Complete a pair to activate");
 const auto& Perk=Gift(Pet,Idx);
 const float Value=Perk.Step*FieldPet::Clamp(Grade,1,5);
 const int Whole=FMath::RoundToInt(Value);
 using S=FieldPet::EStat;
 switch(Perk.Effect){
 case S::Cure:return FString::Printf(TEXT("Restore %d%% HP"),Whole);
 case S::Nova:return FString::Printf(TEXT("Cut Nova wait by %.1fs"),Value);
 case S::Mend:return FString::Printf(TEXT("Cut Heal wait by %.1fs"),Value);
 case S::Evade:return FString::Printf(TEXT("Cut Evade wait by %.1fs"),Value);
 case S::Duration:return FString::Printf(TEXT("Mark lasts %.1fs longer"),Value);
 case S::Mana:return FString::Printf(TEXT("Restore %d mana"),Whole);
 case S::Screen:return FString::Printf(TEXT("Clear %d %s"),Whole,Whole==1?TEXT("bolt"):TEXT("bolts"));
 case S::Guard:return FString::Printf(TEXT("Add %d%% HP to shield floor"),Whole);
 case S::Rounds:return FString::Printf(TEXT("Refill %d%% of magazine"),Whole);
 default:return {};
 }
}

void FPetTeam::Medal(AField& F)
{
 // Called immediately before EliteRewardWave is advanced, inside the same
 // payout and save path. Reserve pets, training and side bosses never pay.
 if(!Playing(F)||F.Story||F.Showcase||F.Vigil.Active||F.Aviary.Active()||Decorated||
   !PetLaurel::Award(*F.P,Id,Contacts))return;
 Decorated=true;
 const int Count=PetLaurel::Medals(*F.P,Id);
 if(PetLaurel::Tier(Count)>PetLaurel::Tier(Count-1)){
  Joy=.92f;
  FluxWorldSound(F.GetWorld(),Voice(Id,3),Source(F),.30f,2200);
 }
}

FString FPetTeam::MedalText(const AField& F)const
{
 if(!Decorated||!F.P||!FieldPet::Valid(Id))return {};
 const int Count=PetLaurel::Medals(*F.P,Id),Tier=PetLaurel::Tier(Count);
 return FString::Printf(TEXT("%s    /    Medal %d of %d    /    Pair rank %d"),
  ANSI_TO_TCHAR(FieldPet::Card(Id).Name),Count,PetLaurel::Limit,Tier);
}
