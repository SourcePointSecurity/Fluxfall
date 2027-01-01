#include "ArsenalBook.h"
#include "Progress.h"
#include "AuroraRules.h"
#include "StrongholdRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
#include "Honors.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAuroraActions,"Flux.Aurora.Mechanics",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAuroraActions::RunTest(const FString&)
{
 using namespace AuroraBook;
 for(int Hz:{20,30,60,120,240}){
  const float Dt=1.f/Hz;
  FAction A;
  A.Sample(1);
  TestFalse(TEXT("Starting held cannot fire"),A.Request());
  A.Sample(0);
  for(int I=0;I<Hz/2;++I)A.Prepare(Fanlight,Dt,0,1,false);
  TestTrue(TEXT("Draw by aiming alone"),A.Ready&&A.Contact(Fanlight,false,false,false)&&!A.Request());
  A.Sample(1);A.Finish(Fanlight,.65f,true,true,false,false,false);
  A.Prepare(Fanlight,Dt,.6f,1,false);
  TestFalse(TEXT("Next bow needs a fresh draw"),A.Ready);
  A.ResetAction();A.Sample(0);A.Sample(1);
  A.Finish(Tapper,.45f,true,false,false,false,false);
  A.Sample(1);A.Prepare(Tapper,Dt,.3f,0,false);
  TestFalse(TEXT("Holding is regular fire"),A.Ready);
  A.Sample(0);A.Sample(1);A.Prepare(Tapper,Dt,.1f,0,false);
  TestTrue(TEXT("Fresh pump stores pressure"),A.Ready);
  A.Sample(0);A.Prepare(Tapper,Dt,0,0,false);
  TestTrue(TEXT("Pressure alone cannot fire"),A.Ready&&!A.Request());
  A.ResetAction();
  for(bool Twin:{false,true}){
   A.Sample(0);A.Sample(1);
   for(int J=0;J<9;++J)A.Finish(Stoker,.08f,false,false,false,false,false);
   A.Sample(0);A.Prepare(Stoker,Dt,.07f,0,Twin);
   TestTrue(TEXT("Amber release banks heat, never fires"),A.Ready&&!A.Request()&&A.Pulses==(Twin?2:1));
   A.Sample(1);
   A.Finish(Stoker,.08f,false,false,false,false,false);
   TestTrue(TEXT("Even a miss spends one pulse"),A.Pulses==int(Twin));
   A.ResetAction();
   TestTrue(TEXT("Menu cancel vents residual heat"),!A.Request()&&!A.Pulses&&!A.Heat);
  }
  A.Sample(0);A.Sample(1);
  for(int I=0;I<14;++I)A.Finish(Stoker,.08f,true,false,false,false,false);
  A.Sample(0);A.Prepare(Stoker,Dt,0,0,true);
  TestFalse(TEXT("White heat vents without a bank"),A.Pulses>0);
  A.ResetAction();A.Sample(0);A.Sample(1);
  for(bool Landed:{false,true}){
   A.Finish(Longspur,.50f,Landed,false,false,false,false);
   for(int I=1;I<=Hz/2;++I)A.Prepare(Longspur,Dt,.5f-I*Dt,1,false);
   TestTrue(TEXT("Aimed lever requires an earlier contact"),A.Ready==Landed);
  }
  A.ResetAction();A.Sample(0);A.Sample(1);
  for(bool Flight:{false,true}){
   int Cycle=Flight?2:4;
   for(int I=0;I<Cycle;++I){
    A.Prepare(Cicada,Dt,0,0,false);
    const bool Lock=A.Contact(Cicada,I>0,Flight,false);
    TestTrue(TEXT("Tracking counts one target, flyers twice"),Lock==(I==Cycle-1)&&!A.Contact(Cicada,false,Flight,false));
    A.Finish(Cicada,.09f,true,Lock,false,I>0,Flight);
   }
   TestFalse(TEXT("Lock restarts after triggering"),A.Notes>0);
  }
  A.Finish(Cicada,.09f,true,false,false,true,true);
  for(int I=0;I<Hz;++I)A.Prepare(Cicada,Dt,0,0,false);
  TestFalse(TEXT("Idle reset"),A.Contact(Cicada,true,true,false));
  A.Finish(Tine,.18f,true,false,true,false,false);A.Sample(0);
  TestTrue(TEXT("Committed second shot follows release"),A.Request()&&A.Contact(Tine,false,false,true));
  A.Finish(Tine,.18f,true,true,false,true,false);
  TestFalse(TEXT("No third shot"),A.Request());
  A.Finish(Tine,.18f,true,false,true,false,false);A.ResetAction();A.Sample(1);
  TestTrue(TEXT("Menu cancel cannot leak the follow-up"),!A.Pending&&!A.Request());
 }
 return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAuroraAwards,"Flux.Aurora.Rewards",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAuroraAwards::RunTest(const FString&)
{
 using namespace AuroraBook;
 auto Roundtrip=[](UFluxSave* Source)->UFluxSave*{
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(Source,Bytes))return nullptr;
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(Copy)Copy->Normalize();
  return Copy;
 };
 auto* P=NewObject<UFluxSave>();
 if(!TestTrue(TEXT("Catalog and receipt shape"),P->GunCount()==Arsenal::End&&End==AfterstormBook::First&&P->DungeonReceipts.Num()==3&&P->Gun(399).Unlock==968))return false;
 for(int Id=2;Id<400;++Id)P->Owned.Add(Id);
 P->Owned.Add(407);P->WornHonor=12;
 P->Rolls.SetNum(400);P->GunXP.SetNum(400);P->WeaponRanks.SetNum(6000);
 P->Rolls[399].Quality=9;P->Rolls[399].Favorite=true;P->Rolls[399].TemperHits=360;
 P->GunXP[399]=100000;P->Equipped=399;
 P=Roundtrip(P);
 if(!TestTrue(TEXT("Old collection badge and mastery survive, malformed tail fails closed"),P&&P->Owned.Num()==400&&
    !P->Owned.Contains(407)&&P->OriginalAwards==3&&P->WornHonor==12&&P->Equipped==399&&
    P->Roll(399).Favorite&&P->Roll(399).TemperHits==360&&P->GunXP[399]==100000&&P->Rarity(399)==9&&P->WeaponRanks.Num()==21000))return false;
 P=Roundtrip(P);
 if(!TestTrue(TEXT("Legacy badge migration is idempotent"),P&&P->WornHonor==12&&Heirloom::Inspect(*P).CanWear(9)))return false;
 for(int Mode:{0,2}){
  P=NewObject<UFluxSave>();P->JourneyId=Mode;
  for(int Z=0;Z<3;++Z){
   const int Id=Weapon(Z);P->Level=P->Gun(Id).Unlock-1;
   TestTrue(TEXT("Regular level gate"),!P->CanFind(Id)&&P->DungeonPay(Z,1,true)==INDEX_NONE);
   ++P->Level;TestTrue(TEXT("Regular eligibility"),P->CanFind(Id));
   P->Owned.Add(Id);
   P->GunXP[Id]=10*99*106-1;
   TestEqual(TEXT("Pre mastery"),P->DungeonStage(Z),1);
   ++P->GunXP[Id];TestEqual(TEXT("MK 100 unlock"),P->DungeonStage(Z),2);
  }
 }
 P=NewObject<UFluxSave>();P->JourneyId=1;P->Level=100000000;P->CampaignSeed=757;P->Wave=25;
 P->DungeonReceipts={-9,0,0,99};P->DungeonAscended=127;
 P->Normalize();
 TestTrue(TEXT("Malformed counters repaired"),P->DungeonReceipts.Num()==3&&!P->DungeonReceipts[0]&&!P->DungeonAscended);
 for(int Z=0;Z<3;++Z){
  const int Id=Weapon(Z);
  P->Requests.Pending=Id;P->Requests.Begin(*P,false);
  TestTrue(TEXT("No order or stronghold back door"),P->Requests.Pending<0&&!P->Requests.Cards.Contains(Id)&&
    !Driftbound::Book(*P,Driftbound::Collection,Id)&&!P->CanFind(Id));
  P->CaseSector=P->Wave;P->CaseFind=Id;
  P->RepairCase();TestTrue(TEXT("Reject stale indoor request"),P->CaseFind==INDEX_NONE);
  TestTrue(TEXT("No skipped award"),P->DungeonPay(Z,2,true)==INDEX_NONE&&P->DungeonReceipts[Z]==0);
 }
 for(int I=0;I<2200;++I){
  const int Id=P->RollLoot(I%3!=0);
  if(Id<0||Zone(Id)>=0)return TestTrue(TEXT("Blocked in both pools"),false);
 }
 for(int Id=0;Id<P->GunCount();++Id)
  if(P->Owned.Contains(Id)!=(Zone(Id)<0))return TestTrue(*FString::Printf(TEXT("Ordinary drop pool entry %d"),Id),false);
 if(!TestTrue(TEXT("All ordinary finds remain reachable"),P->Owned.Num()==P->GunCount()-AuroraBook::Vaults&&Driftbound::Scout(*P)<0&&
    !Heirloom::Inspect(*P).CanWear(12)))return false;
 for(int Z=0;Z<3;++Z){
  const int Id=Weapon(Z),Serial=P->LootSerial;
  if(!TestTrue(TEXT("First win and receipt"),P->DungeonPay(Z,1,true)==Id&&P->DungeonStage(Z)==1&&
    P->Rarity(Id)==6+Z&&P->Findings.At(0)&&P->Findings.At(0)->Source==VaultTrail::ESource::Dungeon&&P->Findings.At(0)->Fresh))return false;
  P->Rolls[Id].Favorite=true;P->Rolls[Id].TemperHits=360;
  if(!TestTrue(TEXT("Max temper choice"),P->SwapTemper(Id)))return false;
  const int XP=P->GunXP[Id],A=P->Roll(Id).Primary,B=P->Roll(Id).Secondary,Stock=P->Alloy;
  if(!TestTrue(TEXT("Replay rejected"),P->DungeonPay(Z,1,true)<0&&P->Alloy==Stock&&P->GunXP[Id]==XP))return false;
  if(!TestTrue(TEXT("Regular repeat and mastery repeat"),P->DungeonPay(Z,2,false)==Id&&P->DungeonStage(Z)==1&&P->Rarity(Id)==9&&
     P->DungeonPay(Z,3,true)==Id&&P->DungeonStage(Z)==2&&P->Rarity(Id)==10))return false;
  for(int N=4;N<=6;++N)TestEqual(TEXT("Additional repeat"),P->DungeonPay(Z,N,false),Id);
  P=Roundtrip(P);
  if(!TestTrue(TEXT("Permanent growth survives GVAS"),P&&P->DungeonStage(Z)==2&&P->DungeonReceipts[Z]==6&&P->CanFind(Id)&&
     P->Roll(Id).Favorite&&P->Roll(Id).Refract&&P->Roll(Id).TemperHits==360&&P->Rarity(Id)==11&&P->LootSerial==Serial&&
     P->Roll(Id).Primary==A&&P->Roll(Id).Secondary==B&&P->GunXP[Id]>XP&&P->DungeonPay(Z,6,true)<0))return false;
  P->FocusGun=Id;P->FocusProgress=2;P->GunXP[Id]=MAX_int32-1;
  TestTrue(TEXT("After discovery a duplicate can improve the gun"),P->RollLoot(true)==Id&&!P->LastWasNew&&P->GunXP[Id]==MAX_int32);
 }
 if(!TestTrue(TEXT("Complete Expedition collection"),P->Owned.Num()==P->GunCount()&&Heirloom::Inspect(*P).CanWear(12)&&Heirloom::Inspect(*P).CanWear(9)))return false;
 P->DungeonReceipts[0]=MAX_int32;
 TestTrue(TEXT("Maximum receipt is inert"),P->DungeonPay(0,MAX_int32,true)==INDEX_NONE);
 P->GunXP[0]=10*174*181;P->Rolls[0].Quality=9;P->Alloy=5050;
 TestTrue(TEXT("Two promotions and terminal cap"),P->Forge(0,8)&&P->Rarity(0)==10&&P->Forge(0,8)&&P->Rarity(0)==11&&!P->Alloy&&!P->Forge(0,8));
 return true;
}
#endif
