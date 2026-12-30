#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "LootUI.h"
#include "Finish.h"
#include "Campaign.h"
#include "Kismet/GameplayStatics.h"
#include "SoundingRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxLodestarLootTest,"Flux.Lodestar.Arsenal.Catalog",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxLodestarLootTest::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();
 if(!TestTrue(TEXT("Append-only roster"),P->GunCount()==1120&&P->Gun(271).Unlock==720&&
    P->Gun(335).Unlock==900&&LootGroupCount()==137&&P->Owned.Num()==2))return false;
 const TCHAR* Files[]={TEXT("sundog"),TEXT("chasm"),TEXT("bellvine"),TEXT("krait")};
 const int Arts[]={0,1,2,0};
 for(int Id=2;Id<1120;++Id)P->Owned.AddUnique(Id);
 for(int Id=272;Id<336;Id++){
  const int F=(Id-272)/16;
  const auto& G=P->Gun(Id);
  if(!TestTrue(TEXT("Element and weapon art identity"),G.Model==39+F&&P->ArtFamily(Id)==Arts[F]&&
     FString(Enamel::Model(G.Model))==Files[F]&&G.Pellets==(F==1?8:1)&&
     (Id%16?G.Unlock>P->Gun(Id-1).Unlock:G.Unlock==4+4*F)&&P->CanTemper(Id)&&!P->GlassGun(Id)&&
     P->DPSFor(Id)>100&&P->DPSFor(Id)<650&&*P->WeaponBehavior(Id)))return false;
 }
 for(int Sort=0;Sort<5;Sort++)for(int Filter=29;Filter<=33;Filter++){
  TSet<int32> Seen;
  int Cursor=MoveLoot(P,-1,Sort,Filter,0);
  for(int I=0;I<(Filter==29?64:16);I++){
   if(!P->Owned.IsValidIndex(Cursor))return false;
   const int Id=P->Owned[Cursor];
   if(!StarKit::Gun(Id)||Seen.Contains(Id)||(Filter>29&&P->Gun(Id).Model!=Filter+9))return false;
   Seen.Add(Id);
   const int Next=MoveLoot(P,Cursor,Sort,Filter,1);
   if(MoveLoot(P,Next,Sort,Filter,-1)!=Cursor)return false;
   Cursor=Next;
  }
  TestEqual(TEXT("Filter covers all variants once"),Seen.Num(),Filter==29?64:16);
 }
 P->Level=900;P->Wave=318;P->CampaignSeed=757;P->Owned.SetNum(272);
 P->Equipped=271;P->Rolls[271].Favorite=true;P->Rolls[271].TemperHits=360;
 P->Rolls[271].Refract=true;P->Rolls[271].Quality=7;P->GunXP[271]=170180;
 P->FocusGun=271;P->FocusProgress=2;
 P->GunXP.SetNum(272);P->Rolls.SetNum(272);P->WeaponRanks.SetNum(272*15);P->Skins.SetNum(272);
 TArray<uint8> Data;
 if(!UGameplayStatics::SaveGameToMemory(P,Data))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!Q)return false;
 Q->Normalize();
 TestTrue(TEXT("Old save has no free gear and intact mastery"),Q->Equipped==271&&Q->Rarity(271)==7&&
  Q->GunXP[271]==170180&&Q->Roll(271).Favorite&&Q->Roll(271).Refract&&Q->FocusProgress==2&&
  Q->GunXP.Num()==1120&&Q->Rolls.Num()==1120&&Q->Owned.Num()==272&&Q->WeaponRanks.Num()==1120*15&&
  Q->Skins.Num()==1120&&!Q->Roll(335).FirstValue&&!Q->Roll(335).Refract);
 Q->Owned.Add(335);Q->Equip(335);
 auto& R=Q->Rolls[335];R.Quality=7;R.TemperHits=59;R.Primary=1;R.Secondary=3;R.FirstValue=18;R.SecondValue=17;
 Q->Alloy=2550;Q->GunXP[335]=38939;
 TestFalse(TEXT("Zenith MK threshold not yet met"),Q->Forge(335,8));
 Q->GunXP[335]=38940;
 TestTrue(TEXT("Zenith at MK 60"),Q->Forge(335,8)&&Q->Rarity(335)==8&&Q->Alloy==1450&&!Q->Forge(335,8));
 Q->GunXP[335]=85440;
 TestTrue(TEXT("Polaris at MK 90"),Q->Forge(335,8)&&Q->Rarity(335)==9&&Q->Alloy==0&&!Q->Forge(335,8));
 R.SecondValue=R.FirstValue=26;
 TestTrue(TEXT("Polaris alternate and calibration ceilings"),Tempest::Options(R.TempestGear())!=0&&
    Sounding::Cap(8,300)==24&&Sounding::Cap(9,500)==26&&Tempest::Options({true,9,1,3,27})==0);
 TestFalse(TEXT("Locked below 60 contacts"),Q->SwapTemper(335));
 R.TemperHits=60;
 TestTrue(TEXT("Switch unlocked unpaired"),Q->SwapTemper(335)&&Q->Offense().Refract&&!Q->Offense().Matched);
 R.LearnedTraits=Tempest::Bit(2);R.ActiveTrait=2;
 const auto Frozen=Q->Offense();
 TestTrue(TEXT("Effective Workshop alternate grants one bonus"),Frozen.Matched&&Q->ConduitText(335).Contains(TEXT("0.56")));
 R.ActiveTrait=-1;
 TestTrue(TEXT("Delayed snapshot stable after switch"),Frozen.Matched&&!Q->Offense().Matched);
 R.ActiveTrait=2;Q->Rolls[320].TemperHits=360;Q->Rolls[320].Refract=true;
 Data.Reset();
 if(!UGameplayStatics::SaveGameToMemory(Q,Data))return false;
 auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!Copy)return false;
 Copy->Normalize();
 TestTrue(TEXT("Stable maximum, no unowned switch"),Copy->Roll(335).SecondValue==26&&Copy->Rarity(335)==9&&
     Copy->Offense().Matched&&Copy->Offense().Refract&&!Copy->Roll(320).Refract&&Copy->TemperRank(320)==0);
 for(int Seed=1;Seed<=32;Seed++){
  auto* Sim=NewObject<UFluxSave>();Sim->CampaignSeed=Seed;
  for(int Wave=1;Wave<=25;Wave++){
   const bool Boss=FluxRun::NextBoss(Seed,Wave)==Wave;
   const int Budget=Boss?1:8+FMath::Min(52,2*Wave);
   for(int K=0;K<Budget;K++)Sim->Kill();
  }
  for(int Family=0;Family<4;++Family)
   if(!Sim->Owned.ContainsByPredicate([Family](int Id){return StarKit::Family(Id)==Family;}))return false;
 }
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxLodestarContactTest,"Flux.Lodestar.Arsenal.Conduit",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxLodestarContactTest::RunTest(const FString&)
{
 for(int Id=272;Id<336;Id++){
  const int Slot=StarKit::School(Id);
  if(Slot<0||Slot>=4)return false;
  int Hits=59;
  float Mana=5,Ready=0,Timers[]={2.f,2.f,2.f,2.f};
  KilnGrowth::FContact C{Id,Id,2,true,true,true,true,true,1.f,true,true};
  KilnGrowth::FShot S;
  TestTrue(TEXT("Rank up uses fired rank"),S.Resolve(C,Hits,Mana,80,Ready,Timers)&&Hits==60&&Mana==7&&Timers[Slot]==2);
  C.SnapshotRank=3;C.Time=3;
  for(int Mask=0;Mask<4;Mask++){
   C.Active=Mask!=0;C.Live=Mask!=1;C.Campaign=Mask!=2;C.SnapshotId=Mask==3?Id-1:Id;
   KilnGrowth::FShot Rejected;
   Rejected.Resolve(C,Hits,Mana,80,Ready,Timers);
   if(Rejected.Paid||Timers[Slot]!=2||Hits!=61)return false;
  }
  C.SnapshotId=Id;C.Linked=false;
  KilnGrowth::FShot Volley;
  Volley.Resolve(C,Hits,Mana,80,Ready,Timers);
  C.Linked=true;
  for(int K=0;K<12;K++)Volley.Resolve(C,Hits,Mana,80,Ready,Timers);
  TestTrue(TEXT("One contact and cooldown per volley"),Hits==62&&Mana==7&&Ready==4.25f&&
      FMath::IsNearlyEqual(Timers[Slot],1.44f)&&Timers[(Slot+1)%4]==2);
  C.Time=5;Timers[Slot]=0;
  KilnGrowth::FShot Cold;
  Cold.Resolve(C,Hits,Mana,80,Ready,Timers);
  TestTrue(TEXT("Unavailable school preserves cooldown gate"),!Cold.Paid&&Ready==4.25f&&Mana==7);
 }
 return true;
}
#endif
