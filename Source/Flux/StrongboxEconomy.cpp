#include "Progress.h"
#include "SalvageRules.h"

void UFluxSave::RepairCase()
{
 if(CaseSector!=Wave||Wave<GalleryCase::First){CaseSector=0;CaseFind=INDEX_NONE;}
 else if(!GalleryCase::Active(CaseSector,Wave,CaseFind,GunCount()))CaseFind=GalleryCase::Claimed;
 else if(!CanFind(CaseFind)){CaseSector=0;CaseFind=INDEX_NONE;}
}
bool UFluxSave::PrepareCase(bool Practice)
{
 if(Practice||!TempestCampaign||TempestWave!=Wave||TempestPaid>=Wave||
    Wave<GalleryCase::First||!CampaignSeed||!Owned.Contains(Equipped))return false;
 if(CaseSector==Wave)return GalleryCase::Active(CaseSector,Wave,CaseFind,GunCount());
 GalleryCase::FPick Best;
 const unsigned Key=GalleryCase::Seed(CampaignSeed,Wave);
 TSet<int32> Models;
 for(int Id:Owned)Models.Add(Gun(Id).Model);
 for(int Id=0;Id<GunCount();Id++){
  if(!CanFind(Id)||!Rolls.IsValidIndex(Id)||!GunXP.IsValidIndex(Id))continue;
  Best.Consider(Id,Key,GalleryCase::Bucket(Owned.Contains(Id),Models.Contains(Gun(Id).Model),
    Roll(Id).Favorite,Id==Equipped,Requests.Pending==Id));
 }
 if(Best.Id<0)return false;
 CaseSector=Wave;CaseFind=Best.Id;
 return true;
}
GalleryCase::FQuote UFluxSave::CaseOffer(int Side)const
{
 GalleryCase::FQuote Q;
 if(!GalleryCase::Active(CaseSector,Wave,CaseFind,GunCount())||Side<0||Side>1||
    !TempestCampaign||TempestWave!=Wave||TempestPaid>=Wave||!Owned.Contains(Equipped))return Q;
 const int Id=Side?Equipped:CaseFind;
 const bool Own=Owned.Contains(Id);
 if(!Rolls.IsValidIndex(Id)||!GunXP.IsValidIndex(Id)||!CanFind(Id))return Q;
 const auto& R=Rolls[Id];
 Q.Wave=Wave;Q.Slot=Side;Q.Id=Id;Q.Held=Equipped;Q.Level=Level;Q.Owned=Own;
 Q.Before={R.Quality,R.Primary,R.Secondary,R.FirstValue,R.SecondValue,R.ItemLevel,GunXP[Id],Alloy};
 Q.After=GalleryCase::Price(Q.Before,GalleryCase::Seed(CampaignSeed,Wave)^unsigned(Id),Side,Level,Own,FluxRequests::Floor(Gun(Id).Unlock));
 Q.Effective=Own&&R.FirstValue?R.EffectiveSecondary():Q.After.Secondary;
 return Q;
}
static void FluxCaseApply(FFluxRoll& R,const GalleryCase::FValues& V)
{
 R.Quality=V.Grade;R.Primary=V.Primary;R.Secondary=V.Secondary;
 R.FirstValue=V.A;R.SecondValue=V.B;R.ItemLevel=V.Item;
}
bool UFluxSave::CollectCase(const GalleryCase::FQuote& Q,bool Practice)
{
 if(Practice||!Q.Valid()||!Q.Same(CaseOffer(Q.Slot)))return false;
 // Each side spends the same single claim. A pending elite request and
 // the normal loot stream stay independent even when their IDs match.
 CaseFind=GalleryCase::Claimed;
 HonorClaims|=2;
 if(!Q.Owned)Owned.Add(Q.Id);
 const auto Before=Rolls[Q.Id];
 auto& R=Rolls[Q.Id];FluxCaseApply(R,Q.After);
 Findings.Push({Q.Id,Wave,VaultTrail::ESource::Case,!Q.Owned,false,Before.Quality,R.Quality,
  Before.FirstValue,Before.SecondValue,R.FirstValue,R.SecondValue,R.Primary,R.EffectiveSecondary(),
  Q.After.XP-GunXP[Q.Id],Q.After.Alloy-Alloy});
 R.Serial=LootSerial;
 GunXP[Q.Id]=Q.After.XP;Alloy=Q.After.Alloy;
 return true;
}

FString UFluxSave::DropDetail(int Id)const
{
 if(Id<0||Id!=LastCaseDrop||!Rolls.IsValidIndex(Id)||!Owned.Contains(Id))return {};
 if(LastWasNew){
  const float Old=FMath::Max(.001f,DPSFor(Equipped));
  const float Value=DPSFor(Id);
  return FString::Printf(TEXT("%.0f base DPS   /   %.0f held   /   %d rounds"),Value,Old,MagazineFor(Id));
 }
 const auto& R=Roll(Id);
 const int Delta=R.FirstValue-LastCaseA,Extra=R.SecondValue-LastCaseB;
 if(R.Quality>LastCaseGrade)return FString::Printf(TEXT("Rarity up   /   %s"),*AffixText(Id,false));
 if(Delta||Extra)return FString::Printf(TEXT("%s   /   %s"),Delta&&Extra?TEXT("Both improved"):TEXT("Improved"),*AffixText(Id,Extra>Delta));
 const int Gain=LastCaseXP;
 return FString::Printf(TEXT("Duplicate   /   +%d alloy   +%d mastery XP"),LastCaseAlloy,Gain);
}
