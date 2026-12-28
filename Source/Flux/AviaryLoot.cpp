#include "AviaryLoot.h"
#include "AirGate.h"
#include "Field.h"
#include "MoonsailRules.h"

namespace AviaryLoot
{
namespace
{
 // Loot and the highest claimed court advance in the same profile write.
 // Keep regular warden stamps, kill tasks, chapter rolls and boss relics separate.
 bool Pay(UFluxSave& P,float Seconds,int32 Breaks,FCourtGift& Out)
 {
  if(P.ReadOnly()||!Moonsail::Card(P.JourneyId,P.Wave)||P.MoonsailWave>=P.Wave||
     !Driftbound::Signed(P)||!FMath::IsFinite(Seconds)||Seconds<0||Breaks<0)return false;
  FCourtGift G;
  G.Seconds=Seconds;
  G.Breaks=Breaks;
  G.Bonus=Moonsail::Bonus(Seconds,Breaks);
  const int32 OldAlloy=P.Alloy,OldLevel=P.Level;
  const auto Origin=G.Bonus?VaultTrail::ESource::Suncrest:VaultTrail::ESource::MoonCourt;
  G.Weapon=P.RollLoot(true,Origin);
  if(G.Weapon<0)return false;
  P.MoonsailWave=P.Wave;
  G.Grade=P.Rarity(G.Weapon);
  const auto* Receipt=P.Findings.At(0);
  G.Fresh=Receipt&&Receipt->Id==G.Weapon&&Receipt->Fresh;
  G.XP=G.Bonus?100:60;
  P.XP+=G.XP; // Always smaller than one level, even on a fresh profile.
  if(P.XP>=P.NextXP()){
   P.XP-=P.NextXP();
   P.Level=FMath::Min(100000000,P.Level+1);
  }
  G.Promotion=P.Level>OldLevel;
  const int32 Before=P.GunXP[P.Equipped];
  P.AwardMastery(G.Bonus?340:180);
  G.Mastery=P.GunXP[P.Equipped]-Before;
  P.GrantAlloy(G.Bonus?125:75);
  G.Sparks=P.GrantStudySparks(G.Bonus?4:2)+(Receipt?Receipt->Sparks:0);
  G.Alloy=P.Alloy-OldAlloy;
  Out=G;
  return true;
 }
}

bool Claimed(const AField& F)
{
 return F.P&&Moonsail::Card(F.P->JourneyId,F.P->Wave)&&F.P->MoonsailWave>=F.P->Wave;
}

void Claim(AField& F,float Seconds,int32 Breaks)
{
 if(!F.P||!F.Aviary.Active()||!F.Aviary.Won||F.Aviary.Failed||F.Practice||F.Proof.Active||
    F.Story||F.Aviary.Room!=F.P->Wave||F.HP<=0||F.Dead||F.Clear||F.Showcase)return;
 if(!Pay(*F.P,Seconds,Breaks,F.AirGate.Gift))return;
 auto& P=*F.P;
 if(FieldPet::Valid(P.PetSlot)&&P.PetXP.IsValidIndex(P.PetSlot-1)){
  const int32 XP=P.PetXP[P.PetSlot-1];
  F.Pets.Credit(F,true);
  F.AirGate.Gift.Bond=P.PetXP[P.PetSlot-1]-XP;
 }
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Continuity.h"
#include "Misc/AutomationTest.h"
namespace AviaryLoot
{
class FGifts final:public FFluxStorage
{
 TArray<uint8> Slots[2];
public:
 int32 Journey()const override{return 1;}
 EFluxRead Read(int32 I,TArray<uint8>& Bytes)override
 {
  if(I<0||I>=2)return EFluxRead::Unreadable;
  Bytes=Slots[I];return Bytes.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
 }
 bool Write(int32 I,const TArray<uint8>& Bytes)override
 {
  if(I<0||I>=2)return false;
  Slots[I]=Bytes;return true;
 }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGiftBoundaryTest,"Flux.Moonsail.Prize",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FGiftBoundaryTest::RunTest(const FString&)
{
 int32 Fresh=0,Duplicates=0,Bonuses=0,Ordinary=0;
 for(int32 I=0;I<72;++I){
  FGifts Bank;
  auto* P=FFluxContinuity::Load(Bank);
  if(!P||P->JourneyId!=1||P->ReadOnly())return false;
  P->Wave=8;
  P->CampaignSeed=200+I;P->Level=I<48?10:300;P->TrekPaid=1;
  const int32 Equipped=P->Equipped;
  FCourtGift Gift;
  if(!TestFalse(TEXT("Unbooked cannot claim"),Pay(*P,10,7,Gift)))return false;
  if(!Driftbound::Book(*P,Driftbound::Temper,0))return false;
  P->TrekSeals=7;
  if(!TestFalse(TEXT("No invalid seconds"),Pay(*P,-1,0,Gift))||
     !TestFalse(TEXT("No invalid breaks"),Pay(*P,12,-1,Gift)))return false;
  // A starter guarantees a discovery. Alternate with a complete legal collection to test duplicates deterministically.
  if(I&1)for(int32 Id=0;Id<P->GunCount();++Id)if(P->CanFind(Id))P->Owned.AddUnique(Id);
  P->XP=P->NextXP()-5;
  if(I>=48){
   P->GunXP[Equipped]=MAX_int32-3;
   P->Alloy=MAX_int32-2;
  }
  const int32 Before=P->Level;
  const bool Time=I%3==1,Interrupt=I%3==2;
  if(!TestTrue(TEXT("Paid on card"),Pay(*P,Time?25.f:25.001f,Interrupt?4:3,Gift)))return false;
  const bool Extra=Time||Interrupt;
  const auto* R=P->Findings.At(0);
  if(!TestTrue(TEXT("Bonus rule"),Gift.Bonus==Extra&&R&&R->Id==Gift.Weapon&&
    R->Source==(Extra?VaultTrail::ESource::Suncrest:VaultTrail::ESource::MoonCourt)))return false;
  if(!TestTrue(TEXT("Grade and permanent weapon"),P->Owned.Contains(Gift.Weapon)&&
    P->Roll(Gift.Weapon).Quality>=(Extra?4:3)&&R->NewGrade==P->Roll(Gift.Weapon).Quality&&R->Fresh==Gift.Fresh))return false;
  if(!TestTrue(TEXT("One XP remainder"),P->Level==Before+1&&P->XP==(Extra?95:55)&&Gift.Promotion))return false;
  if(!TestTrue(TEXT("Warden intact"),P->MoonsailWave==8&&P->BossKills==0&&P->EliteRewardWave==0&&P->Wave==8&&
    P->TrekSeals==7&&P->LastRewardedBossWave==0&&P->Shards==0&&P->Equipped==Equipped&&Driftbound::Signed(*P)))return false;
  if(!TestTrue(TEXT("Rewards saturate"),I<48?(Gift.Alloy>=(Extra?125:75)&&Gift.Mastery==(Extra?340:180)):
     (P->Alloy==MAX_int32&&Gift.Alloy==2&&P->GunXP[Equipped]==MAX_int32&&Gift.Mastery<=3)))return false;
  const int32 Count=P->Findings.Count;
  const int32 Alloy=P->Alloy;
  FCourtGift Denied;
  if(!TestTrue(TEXT("Repeat denied"),!Pay(*P,3,10,Denied)&&Denied.Weapon<0&&P->Alloy==Alloy&&P->Findings.Count==Count))return false;
  if(!FFluxContinuity::Store(*P,Bank))return false;
  auto* Q=FFluxContinuity::Load(Bank);
  if(!TestTrue(TEXT("Reload paid"),Q&&Q->MoonsailWave==8&&Q->Owned.Contains(Gift.Weapon)&&
    Q->Roll(Gift.Weapon).Quality==R->NewGrade&&!Pay(*Q,3,10,Denied)))return false;
  Gift.Fresh?++Fresh:++Duplicates;
  Extra?++Bonuses:++Ordinary;
 }
 UE_LOG(LogTemp,Display,TEXT("Moonsail prize fresh=%d copies=%d bonus=%d normal=%d"),Fresh,Duplicates,Bonuses,Ordinary);
 return TestTrue(TEXT("Both paths"),Bonuses==48&&Ordinary==24&&Fresh==36&&Duplicates==36);
}
}
#endif
