#include "Progress.h"

void UFluxSave::RepairSluice()
{
 const int State=Canal::Read(Wave,SluiceWave,SluiceState);
 SluiceWave=State==Canal::Dry?0:Wave;
 SluiceState=State;
}

Canal::FQuote UFluxSave::ValveOffer(int Site)const
{
 using namespace Canal;
 if(!Open(Read(Wave,SluiceWave,SluiceState),Site))return {};
 FQuote Quote;Quote.Site=Site;Quote.Wave=Wave;
 if(Site==Inlet)return Quote;
 if(Site==Gilded){
  const int Id=Equipped;
  if(Id<0||Id>=GunCount()||!Owned.Contains(Id)||!GunXP.IsValidIndex(Id)||GunXP[Id]<0)return {};
  Quote.Id=Id;Quote.XP=GunXP[Id];Quote.MK=GunLevel(Id);
 }else{
  const int Id=SpellSlot(0);
  if(Id<0||Id>=SchoolCount||!Spellbooks.IsValidIndex(Id))return {};
  const auto& B=Spellbooks[Id];
  if(B.Experience<0||B.BookRank<0||B.Grade<0||B.Grade>3)return {};
  Quote.Id=Id;Quote.XP=B.Experience;Quote.MK=SpellMK(Id);
  Quote.Rank=B.BookRank;Quote.Grade=B.Grade;
 }
 Quote.Price(Alloy,Sparks,Tempest::SparkLimit);
 return Quote;
}

bool UFluxSave::TurnValve(const Canal::FQuote& Shown,bool Practice)
{
 if(Practice||!TempestCampaign||TempestWave!=Wave||TempestPaid>=Wave||!Shown.Valid()||
    !(Shown==ValveOffer(Shown.Site)))return false;
 SluiceWave=Wave;SluiceState=Shown.Site+1;
 if(Shown.Site==Canal::Inlet)return true;
 if(Shown.Site==Canal::Gilded)AwardMastery(Shown.Gain);
 else{
  auto& B=Spellbooks[Shown.Id];
  AwardSpellXP(Shown.Id,Shown.Gain);
  B.Grade=3;B.BookRank+=Shown.Pages;
  B.CatalystMask|=1<<4;
 }
 GrantAlloy(Shown.Alloy);
 Sparks+=Shown.Sparks;
 return true;
}
