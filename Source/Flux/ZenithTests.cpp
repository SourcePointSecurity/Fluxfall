#include "Progress.h"
#include "ZenithRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxZenithTest,"Flux.Zenith.Ranks",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxZenithTest::RunTest(const FString&)
{
 using namespace Rankbook;
 auto Reload=[](UFluxSave* S)->UFluxSave*{
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(S,Bytes))return nullptr;
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(Copy)Copy->Normalize();
  return Copy;
 };
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;P->JourneyId=1;P->Level=120;P->Wave=37;P->TrekPaid=9;P->Kills=480;
 P->PeakWins={1,2,3};P->PeakStars={2,1,4};
 P->DungeonReceipts={2,2,2};P->DungeonAscended=7;
 for(int Z=0;Z<3;++Z)P->Owned.AddUnique(AuroraBook::Weapon(Z));
 P=Reload(P);
 if(!TestTrue(TEXT("Pre-board Expedition history catches up"),P&&P->ZenithRank==9&&P->ZenithPaid==0))return false;
 const auto Original=P->Owned;
 const auto Next=Offer(*P,1);
 if(!TestTrue(TEXT("Missing style chosen first"),Next.Fresh&&Next.NewFamily&&P->CanFind(Next.Id)))return false;
 for(int Other:{0,2}){
  P->JourneyId=Other;
  TestTrue(TEXT("Other profiles cannot claim"),!Redeem(*P,Next)&&History(*P).Rank==0);
 }
 P->JourneyId=1;P->PeakAt=P->Wave;
 TestFalse(TEXT("Active detour"),Redeem(*P,Next));
 P->PeakAt=0;P->TrekHall=Driftbound::Hall(P->Wave);P->TrekLane=1;
 TestFalse(TEXT("Signed route"),Redeem(*P,Next));
 P->TrekHall=P->TrekLane=0;
 FParcel Corrupt=Next;Corrupt.Id=AuroraBook::Sunspoke;
 TestFalse(TEXT("Cannot inject special IDs"),Redeem(*P,Corrupt));
 TestFalse(TEXT("Cannot redeem future rank"),Redeem(*P,Offer(*P,2)));
 TestTrue(TEXT("Blocked actions leave journal intact"),P->Owned==Original&&P->Findings.Count==0);
 for(int I=1;I<=9;++I){
  const FParcel Prize=Offer(*P,I);
  const int Before=P->Owned.Num(),Gun=P->Equipped;
  if(!TestTrue(TEXT("Valid prize in level and pool"),Prize.Fresh&&Prize.Id>=0&&AuroraBook::Zone(Prize.Id)<0&&P->Gun(Prize.Id).Unlock<=P->Level))return false;
  if(!TestTrue(TEXT("Grant once"),Redeem(*P,Prize)&&!Redeem(*P,Prize)))return false;
  const auto* Entry=P->Findings.At(0);
  TestTrue(TEXT("Vault receipt"),Entry&&Entry->Id==Prize.Id&&Entry->Source==VaultTrail::ESource::Rank&&Entry->XP==Prize.XP);
  P=Reload(P);
  if(!TestTrue(TEXT("Round trip preserves armory and cursor"),P&&P->Owned.Num()==Before+1&&P->Owned.Contains(Prize.Id)&&
   P->Equipped==Gun&&P->ZenithPaid==I&&!Redeem(*P,Prize)&&P->Roll(Prize.Id).Quality==Prize.Grade))return false;
 }
 TestTrue(TEXT("All claims preserve signatures and peaks"),P->DungeonAscended==7&&P->PeakWins[2]==3&&P->PeakStars[2]==4);
 auto* Full=NewObject<UFluxSave>();Full->JourneyId=1;Full->Kills=15;Full->Level=1000;
 Full->CampaignSeed=173;Full->Normalize();
 for(int Id=0;Id<Full->GunCount();++Id)if(AuroraBook::Zone(Id)<0)Full->Owned.AddUnique(Id);
 Full->Alloy=MAX_int32-1;Full->GunXP[0]=MAX_int32-4;
 auto& Gear=Full->Rolls[0];Gear.Quality=11;Gear.Primary=5;Gear.Secondary=7;
 Gear.FirstValue=Gear.SecondValue=30;Gear.Favorite=true;Gear.Frame=3;
 const auto Fallback=Offer(*Full,1);
 TestTrue(TEXT("Full pool respects unearned dungeon gear"),!Fallback.Fresh&&Fallback.Id==0&&Fallback.XP==4&&Fallback.Alloy==1);
 TestTrue(TEXT("Duplicate preserves better grade and customizations"),Redeem(*Full,Fallback)&&Gear.Favorite&&Gear.Frame==3&&
  Gear.Quality==11&&Gear.Secondary==7&&Gear.FirstValue==30&&Full->Alloy==MAX_int32&&Full->GunXP[0]==MAX_int32);
 Full->Rolls.Reset();Full->GunXP.Reset();Full->PeakWins.Reset();Full->DungeonReceipts.Reset();
 TestTrue(TEXT("Truncated arrays do not pay"),Offer(*Full,2).Id<0);
 Full->ZenithRank=MAX_int32;Full->ZenithPaid=-1;Full->Normalize();
 TestTrue(TEXT("Damaged settlement journal cannot reissue"),Full->ZenithRank==1&&Full->ZenithPaid==1&&
  !Redeem(*Full,Offer(*Full,1)));
 return true;
}
#endif
