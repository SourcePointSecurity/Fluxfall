#include "StrongholdRules.h"
#include "WardenCrest.h"
#include "ReserveRules.h"
#include "WakeRules.h"
#include "WeaveRules.h"
#include "SummitRules.h"
#include "TandemLedger.h"
#include "Progress.h"
#include "SoundingRules.h"

void UFluxSave::TrekRepair()
{
 // A dormant record belongs only to its own journey. Never migrate it by
 // inferring mode or progress from campaign kills, account age or playtime.
 if(JourneyId==1){Driftbound::Repair(*this);ReserveStudy::Repair(*this);}
 WardenCrest::Repair(*this);
 SummitRules::Repair(*this);
 TandemRun::Repair(*this);
 Wakecraft::Repair(*this);
 LoomCode=SpellLoom::Worn(*this);
}

int32 UFluxSave::TrekPay(int32& Gain,int32& Metal,bool& Fresh)
{
 Gain=Metal=0;Fresh=false;
 if(JourneyId!=1||Wave<1||Driftbound::Step(Wave)!=3)return INDEX_NONE;
 TrekRepair();
 if(!Driftbound::Signed(*this)||TrekPaid>=TrekHall)return INDEX_NONE;

 int Id=TrekGun;
 const bool Scout=TrekLane==Driftbound::Collection;
 // Ordinary drops and held armory requests remain independent. If one delivered
 // this find early, choose another at the current level without consuming a roll.
 if(Scout&&Owned.Contains(Id)){
  const int Replacement=Driftbound::Scout(*this);
  if(Replacement>=0)Id=Replacement;
 }
 if(Id<0||Id>=GunCount()||!GunXP.IsValidIndex(Id)||!Rolls.IsValidIndex(Id))return INDEX_NONE;
 const bool Have=Owned.Contains(Id);
 if(!Have&&(!Scout||!CanFind(Id)))return INDEX_NONE;
 const int ReserveId=ReserveStudy::Read(*this);
 if(!Driftbound::Claim(*this))return INDEX_NONE;

 const int Seals=Driftbound::Count(TrekSeals);
 Wakecraft::Imprint(*this,Seals);
 auto Prepare=[this,Seals](int GunId){
  auto& Part=Rolls[GunId];
  Part.Quality=FMath::Max(Part.Quality,Driftbound::Grade(Level,Gun(GunId).Unlock,Seals));
  if(!Part.FirstValue&&!Part.SecondValue){
   const unsigned Tag=Driftbound::Mix(unsigned(CampaignSeed)^unsigned(GunId)*0xe96b5bbdu);
   Part.Primary=int(Tag%8u);
   Part.Secondary=(Part.Primary+1+int((Tag>>8)%7u))%8;
  }
 };
 // Preserve the named card's quality guarantee on early discovery. A
 // replacement carries the single payout of mastery and alloy. Do not
 // rebuild the original item's traits, even when it grew beyond the floor.
 if(Scout&&TrekGun!=Id&&Owned.Contains(TrekGun)&&Rolls.IsValidIndex(TrekGun)){
  auto& First=Rolls[TrekGun];
  const int Was=First.Quality,Left=First.FirstValue,Right=First.SecondValue;
  Prepare(TrekGun);
  const int Floor=3+2*First.Quality;
  First.FirstValue=FMath::Max(Left,Floor);
  First.SecondValue=FMath::Max(Right,Floor);
  if(Was!=First.Quality||Left!=First.FirstValue||Right!=First.SecondValue)
   Findings.Push({TrekGun,Wave,VaultTrail::ESource::Keep,false,false,Was,First.Quality,Left,Right,First.FirstValue,First.SecondValue,First.Primary,First.EffectiveSecondary()});
 }
 auto& R=Rolls[Id];
 const int Old=R.Quality,A=R.FirstValue,B=R.SecondValue,Stock=Alloy;
 Fresh=!Have;
 if(Fresh)Owned.Add(Id);
 // No forged part, engraving, researched alternate, mastery or favorite is reset.
 Prepare(Id);
 R.ItemLevel=FMath::Max(R.ItemLevel,Level);
 const int Limit=Sounding::Cap(R.Quality,Level);
 // Lift both traits gradually. Match existing roll limits and preserve
 // over-level legacy values during level repairs.
 auto Improve=[&](int OldValue){
  const int Floor=3+2*R.Quality;
  return FMath::Max(OldValue,FMath::Min(Limit,FMath::Max(Floor,OldValue+1+Seals)));
 };
 R.FirstValue=Improve(A);
 R.SecondValue=Improve(B);
 int32& Value=GunXP[Id];
 Gain=FMath::Min(Driftbound::XP(TrekLane,Seals),MAX_int32-Value);
 Value+=Gain;
 GrantAlloy(Driftbound::Alloy(Seals));Metal=Alloy-Stock;
 // At a complete level pool there is no missing model to grant. Teach
 // the two schools in use on clear as well, with the normal spell caps.
 if(Scout&&!Fresh){
  AwardSpellXP(SpellSlot(0),100);
  AwardSpellXP(SpellSlot(1),100);
 }
 Findings.Push({Id,Wave,VaultTrail::ESource::Keep,Fresh,false,Old,R.Quality,A,B,R.FirstValue,R.SecondValue,
  R.Primary,R.EffectiveSecondary(),Gain,Metal,0});
 if(ReserveId>=0){
  const int Extra=ReserveStudy::Grant(*this,ReserveId,Seals);
  const auto& Learner=Rolls[ReserveId];
  if(Extra>0)Findings.Push({ReserveId,Wave,VaultTrail::ESource::Keep,false,false,
   Learner.Quality,Learner.Quality,Learner.FirstValue,Learner.SecondValue,Learner.FirstValue,Learner.SecondValue,
   Learner.Primary,Learner.EffectiveSecondary(),Extra,0,0});
 }
 return Id;
}
