#include "FieldPrizes.h"
#include "Field.h"
#include "AudioFX.h"

namespace FieldPrizes
{
 // Only a single interrupted mask and a paid stamp need to survive a retry.
 // A stamp with more than one bit is treated as spent. Bad data may never
 // turn a previously paid district into a second claim.
 static bool Pair(int Bits){return (Bits&(Bits-1))!=0;}
 void Repair(UFluxSave& P)
 {
  if(P.JourneyId<0||P.JourneyId>1||P.CourtStamp<6||P.Wave<6){
   P.CourtStamp=P.CourtBits=0;
  }else{
   if(P.CourtStamp>P.Wave||P.CourtBits<0||P.CourtBits>15)P.CourtBits=15;
   P.CourtStamp=FMath::Min(P.Wave,P.CourtStamp);
  }
  if(P.JourneyId!=1||P.Wave<5||P.SpillwayWave<5)P.SpillwayWave=0;
  else P.SpillwayWave=FMath::Min(P.Wave,P.SpillwayWave);
 }
 bool Room(const AField& F)
 {
  if(!F.P||F.Practice||F.Proof.Active||F.Proof.Leaving||F.Story||F.Showcase||
     !F.Ready||F.Dead||F.HP<=0||F.Clear||F.Wait>0||F.Menu||F.HasBoss||!F.BossPending||
     F.Dungeon.Active()||F.Summit.Active()||F.Vigil.Active||F.Estuary.Active()||F.Opera.Active()||
     F.Passage.Active()||F.Redoubt.Active()||F.Lantern.Active()||F.Aviary.Active())return false;
  if(F.P->JourneyId==0)return true;
  return F.P->JourneyId==1&&F.Trek.Mode(F)&&!F.Trek.Pending&&F.Trek.Room==F.P->Wave;
 }
 static bool Supported(const UFluxSave& P)
 {
  if(P.ReadOnly()||P.JourneyId<0||P.JourneyId>1||P.Wave<5||!P.GunXP.IsValidIndex(P.Equipped)||
     !P.Owned.Contains(P.Equipped)||P.Rolls.Num()!=P.GunCount()||P.GunXP.Num()!=P.GunCount())return false;
  return P.JourneyId==0||(Driftbound::Signed(P)&&P.Wave%4!=0&&P.TrekPaid<P.TrekHall);
 }
 bool Grant(UFluxSave& P,bool Race,int Score,FAward& Award)
 {
  if(!Supported(P))return false;
  const bool Signed=P.JourneyId==1;
  if(Race){
   if(!Signed||Score<2||Score>3||P.SpillwayWave>=P.Wave)return false;
  }else if(Score<=0||Score>15||!Pair(Score)||Pair(Score&(Score-1))||P.CourtStamp!=P.Wave||P.CourtBits!=Score)return false;
  // Respect collection restrictions, permanent trait pairs, order queue and focus.
  // Starting with a single grade roll avoids manufacturing a second discovery.
  const bool Perfect=Race&&Score==3;
  const int Step=P.Wave>=256?3:P.Wave>=96?2:P.Wave>=24?1:0;
  const int Floor=Race?2+Step+int(Perfect):2+Step+int(Signed);
  const int Before=P.Alloy,Gun=P.GunXP[P.Equipped];
  FAward Result;
  Result.Id=P.RollLoot(true,Race?VaultTrail::ESource::Sliprace:VaultTrail::ESource::Masks,Floor);
  if(Result.Id<0)return false;
  if(Race)P.SpillwayWave=P.Wave;
  else P.CourtBits=15;
  Result.Study=Race?(Perfect?84:36):Signed?60:40;
  P.GrantAlloy(Race?(Perfect?40:18):Signed?35:22);
  P.AwardMastery(Race?(Perfect?180:70):Signed?120:90);
  for(int N=0;N<2;++N){
   const int Id=P.SpellSlot(N);
   if(Id>=0&&Id<UFluxSave::SchoolCount&&(!N||P.SpellSlot(0)!=Id))P.AwardSpellXP(Id,Result.Study);
  }
  if(FieldPet::Valid(P.PetSlot)){
   FieldPet::Repair(P);
   int32& XP=P.PetXP[P.PetSlot-1];
   const int Start=XP;
   XP=FieldPet::Award(XP,Perfect?24:Race?10:16);
   Result.Bond=XP-Start;
   if(FieldPet::Level(XP)>FieldPet::Level(Start))Result.NewBond=FieldPet::Level(XP);
  }
  Result.Alloy=P.Alloy-Before;
  Result.Mastery=P.GunXP[P.Equipped]-Gun;
  Award=Result;
  return true;
 }
 void Announce(AField& F,const FAward& A,FVector At,const FString& Header)
 {
  if(A.NewBond){
   F.Pets.LastLevel=A.NewBond;F.Pets.Toast=3.6f;F.Pets.Joy=.78f;
  }
  F.Prize(A.Id,At);
  F.ToastTime=FMath::Max(3.f,F.ToastTime);
  F.Brands.Notice=Header;
  F.Brands.Detail=FString::Printf(TEXT("+%d mastery     +%d per spell     +%d alloy"),A.Mastery,A.Study,A.Alloy);
  if(A.Bond)F.Brands.Detail+=FString::Printf(TEXT("     +%d bond"),A.Bond);
  F.Brands.NoticeUntil=F.Age+3.8f;
 }
 static bool Advance(UFluxSave& P,int Kind,int Breaks,FAward& Award)
 {
  if(!Supported(P)||P.Wave<6||Kind<1||Kind>4||Breaks<=0||P.CourtStamp>P.Wave)return false;
  const int Old=P.CourtStamp==P.Wave?P.CourtBits:0;
  const int Bit=1<<(Kind-1);
  if(Old<0||Old>15||Pair(Old)||(Old&Bit))return false;
  P.CourtStamp=P.Wave;
  P.CourtBits=Old|Bit;
  if(!Old){Award={};return true;}
  if(Grant(P,false,P.CourtBits,Award))return true;
  P.CourtBits=Old;
  return false;
 }
 void Mask(AField& F,int Kind,int Breaks,FVector At)
 {
  if(!Room(F)||At.ContainsNaN())return;
  FAward Win;
  if(!Advance(*F.P,Kind,Breaks,Win))return;
  if(Win.Id<0){
   if(F.Brands.NoticeUntil<=F.Age){
    F.Brands.Notice=TEXT("BROKEN MASK    /    1 OF 2");
    F.Brands.Detail=TEXT("Break a different mask during its attack, then defeat the wearer.");
    F.Brands.NoticeUntil=F.Age+3.35f;
   }
   FluxSoundAtGain(F.GetWorld(),926,.62f);
  }else{
   Announce(F,Win,At,TEXT("TWO MASKS    /    COURT BOUNTY"));
   FluxSoundAtGain(F.GetWorld(),927,.61f);
  }
  // The standard death transaction commits the mask alongside the kill.
  F.SavePending=true;
 }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Continuity.h"
#include "Misc/AutomationTest.h"

namespace FieldPrizes
{
 struct FStore final:FFluxStorage
 {
  TArray<uint8> Slots[2];int Mode=0;
  int32 Journey()const override{return Mode;}
  EFluxRead Read(int32 Id,TArray<uint8>& Bytes)override{
   if(Id<0||Id>1)return EFluxRead::Unreadable;
   Bytes=Slots[Id];return Bytes.Num()?EFluxRead::Present:EFluxRead::Missing;
  }
  bool Write(int32 Id,const TArray<uint8>& Bytes)override{
   if(Id<0||Id>1)return false;
   Slots[Id]=Bytes;return Slots[Id].Num()>0;
  }
 };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxFieldPrizes,"Flux.Expedition.SidePrizes",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxFieldPrizes::RunTest(const FString&)
{
 using namespace FieldPrizes;
 int Restores=0,Claims=0,Precise=0,Lessons=0;
 for(int Mode=0;Mode<3;++Mode)for(int Full=0;Full<=1;++Full){
  FStore File;File.Mode=Mode;
  auto* P=FFluxContinuity::Load(File);
  if(!P||P->ReadOnly())return false;
  P->CampaignSeed=757+Mode;P->Level=Full?951:9;
  if(Full)for(int Id=0;Id<P->GunCount();++Id)if(P->CanFind(Id))P->Owned.AddUnique(Id);
  const auto Retry=[&](){
   if(!FFluxContinuity::Store(*P,File))return false;
   P=FFluxContinuity::Load(File);++Restores;return P&&!P->ReadOnly()&&P->JourneyId==Mode;
  };
  P->Wave=4;
  FAward Prize;
  if(Advance(*P,2,1,Prize)||Grant(*P,true,3,Prize))return false;
  constexpr int Stages[]={6,7,9,11,13,17,23,25,33,67,95,97,129,201,255,257,401,1023};
  for(int N=0;N<int(UE_ARRAY_COUNT(Stages));++N){
   P->Wave=Stages[N];
   const int K=1+N%4,Other=1+(N+1)%4;
   const int OldKills=P->Kills,OldXP=P->XP;
   if(Mode==2){
    if(Advance(*P,K,1,Prize)||Grant(*P,true,2,Prize))return false;
    continue;
   }
   if(Mode==1&&!Driftbound::Signed(*P)){
    if(Advance(*P,K,1,Prize)||Grant(*P,true,2,Prize)||!Driftbound::Book(*P,Driftbound::Temper,P->Equipped))return false;
   }
   P->PetSlot=N%6;FieldPet::Repair(*P);
   const auto Stage=P->Wave;
   const auto Pet=P->PetSlot;
   const auto Before=P->PetXP;
   const bool Last=N==int(UE_ARRAY_COUNT(Stages))-1;
   if(Last){P->Alloy=MAX_int32-9;P->GunXP[P->Equipped]=MAX_int32-10;}
   const auto Study=[&](){
    const int Id=P->SpellSlot(0),Rank=P->SpellMK(Id);
    return P->SpellProgress(Id)+10*(Rank-1)*(Rank+2);
   };
   const int Equipped=P->Equipped,Mastery=P->GunXP[Equipped],Kills=P->Kills,Spells=Study();
   if(!TestTrue(TEXT("first break is a stamp, no loot"),!Advance(*P,0,1,Prize)&&!Advance(*P,K,0,Prize)&&
      Advance(*P,K,1,Prize)&&Prize.Id<0&&P->CourtStamp==P->Wave&&P->CourtBits==(1<<(K-1))&&P->GunXP[Equipped]==Mastery))return false;
   if(!Retry()||Advance(*P,K,3,Prize)||P->Wave!=Stage||P->PetXP!=Before)return false;
   if(!TestTrue(TEXT("distinct masks bank one prize on retry"),Advance(*P,Other,1,Prize)&&P->CourtBits==15&&P->Owned.Contains(Prize.Id)&&
      P->Equipped==Equipped&&P->Kills==Kills&&P->XP==OldXP&&P->Findings.At(0)&&P->Findings.At(0)->Source==VaultTrail::ESource::Masks&&
      P->Rarity(Prize.Id)>=2+int(Mode==1)+(Stage>=256?3:Stage>=96?2:Stage>=24?1:0)&&
      (Last||Prize.Mastery>=(Mode==1?120:90))&&P->GunXP[Equipped]>=Mastery&&
      Study()==Spells+Prize.Study&&(!Pet||Prize.Bond==16)&&(!Full||!P->Findings.At(0)->Fresh)))return false;
   ++Claims;
   const auto Saved=P->GunXP;const auto Money=P->Alloy;
   for(int I=1;I<=4;++I)if(Advance(*P,I,8,Prize))return false;
   if(Grant(*P,false,15,Prize)||!Retry()||P->Kills!=OldKills||P->CourtBits!=15||P->GunXP!=Saved||P->Alloy!=Money)return false;
   const int Clean=N%2+2;
   if(Mode==0){if(Grant(*P,true,Clean,Prize))return false;continue;}
   if(Grant(*P,true,1,Prize)||Grant(*P,true,4,Prize))return false;
   if(!TestTrue(TEXT("slalom bank 2/3 or 3/3"),Grant(*P,true,Clean,Prize)&&P->SpillwayWave==P->Wave&&
     P->Findings.At(0)&&P->Findings.At(0)->Source==VaultTrail::ESource::Sliprace&&
     P->Rarity(Prize.Id)>=2+int(Clean==3)+(Stage>=256?3:Stage>=96?2:Stage>=24?1:0)&&
     (Last||Prize.Mastery>=(Clean==3?180:70))&&P->PetSlot==Pet&&(!Pet||Prize.Bond==(Clean==3?24:10))))return false;
   ++Lessons;Precise+=Clean==3;
   const auto NewGuns=P->GunXP;const int Alloy=P->Alloy;
   if(!Retry()||Grant(*P,true,3,Prize)||P->GunXP!=NewGuns||P->Alloy!=Alloy||P->Kills!=OldKills||P->XP!=OldXP)return false;
  }
 }
 UE_LOG(LogTemp,Display,TEXT("Side prizes PASS masks=%d races=%d perfect=%d restores=%d"),Claims,Lessons,Precise,Restores);
 return Claims==72&&Lessons==36&&Precise==18&&Restores==180;
}
#endif
