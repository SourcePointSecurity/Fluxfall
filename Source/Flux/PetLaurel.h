#pragma once
#include "PetTraits.h"
#include "JourneyRules.h"
#if defined(UE_BUILD_SHIPPING)
#include "CoreMinimal.h"
#endif

// Medals are owned by the companion on this journey. The learned finishers
// determine the pair each time an assist begins. A preset is only a shortcut.
namespace PetLaurel
{
 constexpr int Goals[5]={1,8,20,48,100};
 constexpr int Limit=Goals[4];
 constexpr int Tier(int Awards)
 {
  int K=0;
  for(int N:Goals)K+=Awards>=N;
  return K;
 }
 template<class Profile> int Medals(const Profile& P,int Pet)
 {
  return FieldPet::Valid(Pet)&&P.PetMedals.IsValidIndex(Pet-1)?
    FieldPet::Clamp(P.PetMedals[Pet-1],0,Limit):0;
 }
 template<class Profile> void Repair(Profile& P)
 {
  P.PetMedals.SetNumZeroed(FieldPet::Count);
  for(int Pet=1;Pet<=FieldPet::Count;Pet++)P.PetMedals[Pet-1]=Medals(P,Pet);
 }
 template<class Profile> bool Award(Profile& P,int Pet,int Contacts)
 {
  if(!FieldPet::Valid(Pet)||P.PetSlot!=Pet||Contacts<=0||P.Wave<1||
   P.EliteRewardWave>=P.Wave||!FluxJourney::Valid(P.JourneyId)||P.ReadOnly()||Medals(P,Pet)>=Limit)return false;
  Repair(P);
  ++P.PetMedals[Pet-1];
  return true;
 }
 struct FGift
 {
  const char *Name,*Unit;
  FieldPet::EStat Effect;
  float Step;
 };
 using EGiftEffect=FieldPet::EStat;
 constexpr FGift Pairs[]={
  {"Warm hearth","% heal",EGiftEffect::Cure,1.f},
  {"Earth drum","s off Nova",EGiftEffect::Nova,.30f},
  {"Fault line","s longer mark",EGiftEffect::Duration,.30f},
  {"Spark trap","bolts removed",EGiftEffect::Screen,1.f},
  {"Heat transfer","mana",EGiftEffect::Mana,3.f},
  {"Field patch","s off Heal",EGiftEffect::Mend,.30f},
  {"Healing rain","bolts removed",EGiftEffect::Screen,1.f},
  {"Flood tide","% shield",EGiftEffect::Guard,2.f},
  {"Waterwheel","% magazine",EGiftEffect::Rounds,3.f},
  {"Crosswind","s off Evade",EGiftEffect::Evade,.20f},
  {"Swift return","% magazine",EGiftEffect::Rounds,3.f},
  {"Headwind","mana",EGiftEffect::Mana,3.f},
  {"Static bloom","s longer mark",EGiftEffect::Duration,.30f},
  {"Live circuit","% heal",EGiftEffect::Cure,1.f},
  {"Thunder step","% shield",EGiftEffect::Guard,2.f},
  {"Snowslide","s off Evade",EGiftEffect::Evade,.24f},
  {"Cold front","bolts removed",EGiftEffect::Screen,1.f},
  {"Winter cache","% magazine",EGiftEffect::Rounds,3.f},
  {"Warm coals","% heal",EGiftEffect::Cure,1.f},
  {"Molten heart","s off Heal",EGiftEffect::Mend,.3f},
  {"Hot spring","mana",EGiftEffect::Mana,3.f},
  {"Rip tide","s longer mark",EGiftEffect::Duration,.35f},
  {"Salt lantern","% shield",EGiftEffect::Guard,2.f},
  {"Shore break","s off Evade",EGiftEffect::Evade,.22f},
  {"Stone wheel","% magazine",EGiftEffect::Rounds,3.f},
  {"Crag walk","s off Nova",EGiftEffect::Nova,.32f},
  {"Lodestone","s longer mark",EGiftEffect::Duration,.32f},
  {"Afterglow","mana",EGiftEffect::Mana,3.f},
  {"Dust cloud","bolts removed",EGiftEffect::Screen,1.f},
  {"Night watch","s off Heal",EGiftEffect::Mend,.33f},
  // Nacre
  {"Mother pearl","mana",EGiftEffect::Mana,3.f},
  {"Surge break","s off Evade",EGiftEffect::Evade,.22f},
  {"Harbor light","% heal",EGiftEffect::Cure,1.f},
  // Ora
  {"Still bay","% shield",EGiftEffect::Guard,2.f},
  {"Lens array","% magazine",EGiftEffect::Rounds,3.f},
  {"Moonrise","bolts removed",EGiftEffect::Screen,1.f},
  // Skip
  {"Hidden stock","% magazine",EGiftEffect::Rounds,3.f},
  {"Ice pouch","s off Heal",EGiftEffect::Mend,.32f},
  {"Escape raft","% shield",EGiftEffect::Guard,2.f},
  // Rasp
  {"Razor wake","s longer mark",EGiftEffect::Duration,.33f},
  {"Warm blood","% heal",EGiftEffect::Cure,1.f},
  {"Frenzy","s off Nova",EGiftEffect::Nova,.30f},
  // Chit
  {"Lock plate","bolts removed",EGiftEffect::Screen,1.f},
  {"Tap dance","s off Evade",EGiftEffect::Evade,.22f},
  {"Sidewinder","% magazine",EGiftEffect::Rounds,3.f},
  // Flit
  {"Blue beacon","s longer mark",EGiftEffect::Duration,.33f},
  {"Wing beat","mana",EGiftEffect::Mana,3.f},
  {"Short flight","s off Evade",EGiftEffect::Evade,.22f},
  // Pogo
  {"Sonic boom","s off Nova",EGiftEffect::Nova,.30f},
  {"Mirror cell","% shield",EGiftEffect::Guard,2.f},
  {"Deep bell","bolts removed",EGiftEffect::Screen,1.f},
  // Coil
  {"Drift net","mana",EGiftEffect::Mana,3.f},
  {"Vapor layer","bolts removed",EGiftEffect::Screen,1.f},
  {"Vortex","s off Heal",EGiftEffect::Mend,.32f},
  // Burr
  {"Sun ash","% heal",EGiftEffect::Cure,1.f},
  {"Fire line","% shield",EGiftEffect::Guard,2.f},
  {"Basalt core","mana",EGiftEffect::Mana,3.f},
  // Silt
  {"Salt bridge","% magazine",EGiftEffect::Rounds,3.f},
  {"Far buoy","s off Evade",EGiftEffect::Evade,.22f},
  {"Surge coil","s off Nova",EGiftEffect::Nova,.30f}
 };
 static_assert(sizeof(Pairs)/sizeof(*Pairs)==FieldPet::Count*FieldPet::Trees);
 constexpr bool Choice(int Idx){return Idx>=0&&Idx<3;}
 constexpr const FGift& Gift(int Pet,int Idx)
 {
  return Pairs[FieldPet::Valid(Pet)&&Choice(Idx)?3*(Pet-1)+Idx:0];
 }
 constexpr int Route(int Code)
 {
  // Invalid bit patterns and under-funded layouts never activate a perk.
  if(FieldPet::Spent(Code)!=12||FieldPet::Canon(Code,12)!=Code)return -1;
  for(int I=0;I<3;++I)
   if(FieldPet::Rank(Code,I*5+4)&&FieldPet::Rank(Code,(I+1)%3*5+4))return I;
  return -1;
 }
 constexpr int Plan(int Pet,int Idx,int Bond)
 {
  if(!FieldPet::Valid(Pet)||!Choice(Idx))return 0;
  // Preferred fork depends on the partner and the complementary tree.
  // Finish each column in order. A partial plan can be reapplied later.
  constexpr int Side[][3]={{1,2,1},{2,1,2},{1,1,2},{2,2,1},{1,2,2},
   {2,1,1},{2,1,2},{1,2,1},{1,2,2},{2,1,1},
   {1,1,2},{2,1,2},{1,2,1},{1,2,2},{2,2,1},
   {2,1,1},{1,2,2},{1,1,2},{2,1,2},{2,2,1}};
  static_assert(sizeof(Side)/sizeof(*Side)==FieldPet::Count);
  int Code=0;
  for(int N=0;N<2;++N){
   const int Tree=(Idx+N)%3;
   const int Fork=N?3-Side[Pet-1][Tree]:Side[Pet-1][Tree];
   constexpr int Layout[]={0,0,-1,-1,3,4};
   for(int Row:Layout)Code=FieldPet::Upgrade(Code,Bond,Tree*5+(Row<0?Fork:Row));
  }
  return Code;
 }
 constexpr int Apply(FieldPet::FAction& Action,int Pet,int Code,int Awards)
 {
  const int Idx=Route(Code),Strength=Tier(Awards);
  if(!FieldPet::Valid(Pet)||Idx<0||Strength==0)return -1;
  const auto& Perk=Gift(Pet,Idx);
  Action.Add(Perk.Effect,Perk.Step*Strength);
  return Idx;
 }
#if defined(UE_BUILD_SHIPPING)
 FString Description(int Pet,int Idx,int Grade);
#endif
}
