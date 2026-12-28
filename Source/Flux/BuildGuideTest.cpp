#include "Progress.h"
#include "Loadout.h"
#include "UObject/UObjectGlobals.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBuildGuideTest,"Flux.Zenith.BuildGuide",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|
 EAutomationTestFlags::ProductFilter)
bool FFluxBuildGuideTest::RunTest(const FString&)
{
 using Rules=FLoadoutRules;
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;P->Wave=5;P->Level=60;P->Alloy=1765;P->Shards=9;P->TrekPaid=1;
 Rules::Repair(*P);
 for(int Other:{0,2}){
  P->JourneyId=Other;
  if(!TestFalse(TEXT("No draft outside Expedition"),BuildGuide::Allocate(*P,false,false)))return false;
 }
 P->JourneyId=1;
 for(int K=0;K<P->SchoolCount;++K)P->AwardSpellXP(K,3600);
 if(!TestTrue(TEXT("Guaranteed gear fixture"),P->DungeonPay(0,1,false)==407&&P->DungeonPay(1,1,false)==423&&
    P->DungeonPay(2,1,false)==439&&P->DungeonPay(0,2,true)==407))return false;
 P->Presets[0]=Rules::Capture(*P,0);
 const auto Saved=P->Presets[0];
 auto Assert=[&](bool OK,const TCHAR* What)->bool{if(!OK)AddError(FString(What));return OK;};
 FString Why;
 int Profiles=0;
 for(int Gun:{0,1,2,3,5,125,150,163,218,296,349,399,400,407,408,416,423,424,432,439,440}){
  P->Owned.AddUnique(Gun);P->Equipped=Gun;P->GunXP[Gun]=25000;
  for(int Spec=0;Spec<3;++Spec)for(bool Boss:{false,true}){
   P->Spec=Spec;
   const auto Live=Rules::Capture(*P,0);
   auto* Draft=Rules::Preview(*P,Live,Why);
   if(!Assert(Draft&&BuildGuide::Allocate(*Draft,Boss,false),TEXT("Current kit must allow a preview")))return false;
   const auto B=Rules::Capture(*Draft,0);
   auto* Check=Rules::Preview(*P,B,Why);
   const auto Plan=BuildGuide::Route(P->ArtFamily(Gun),Boss);
   if(!Assert(Check&&Check->Rank(57+Plan.Goal)&&Check->SpellSlot(0)==Plan.Left&&
      Check->SpellSlot(1)==Plan.Right&&Check->Points(0)==0&&Check->Points(15)==0&&Check->Points(45)==0&&
      Check->SpellPoints(Plan.Left)==0&&Check->SpellPoints(Plan.Right)==0,TEXT("All assigned nodes must replay in menu order")))return false;
   if(!Assert(Rules::Same(Live,Rules::Capture(*P,0))&&Rules::Same(B,Rules::Capture(*Check,0)),TEXT("Draft is isolated and deterministic")))return false;
   ++Profiles;
  }
 }
 TestEqual(TEXT("Representative drafts"),Profiles,126);
 P->Equipped=407;P->Spec=0;
 P->Rolls[407].Favorite=true;
 P->Learn(1);P->Learn(32);P->Learn(46);P->SpellLearn(7,2);
 const auto Inventory=P->Owned;const auto XP=P->GunXP;const auto Receipts=P->DungeonReceipts;
 const auto Old=P->Alloy;
 auto* Draft=Rules::Preview(*P,Rules::Capture(*P,0),Why);
 if(!Draft||!BuildGuide::Allocate(*Draft,true,false))return false;
 auto B=Rules::Capture(*Draft,0);
 if(!TestTrue(TEXT("Explicit apply succeeds"),Rules::Commit(*P,B,Why)))return false;
 TestTrue(TEXT("Fills never remove learned points or override doctrine"),P->Rank(1)&&P->Rank(32)&&P->Rank(46)&&P->SpellRank(7,2));
 TestTrue(TEXT("No transfer, spend or loss of signature"),P->Equipped==407&&P->Alloy==Old&&P->Owned==Inventory&&P->GunXP==XP&&
  P->DungeonStage(0)==2&&P->DungeonReceipts==Receipts&&P->Roll(407).Favorite&&Rules::Same(P->Presets[0],Saved));
 Draft=Rules::Preview(*P,B,Why);
 if(!Draft||!BuildGuide::Allocate(*Draft,false,false))return false;
 TestTrue(TEXT("Retain a previously selected capstone"),Draft->Rank(59)==1&&Draft->Rank(57)==0);
 if(!BuildGuide::Allocate(*Draft,false,true))return false;
 TestTrue(TEXT("Weapon reroute is restricted to the draft"),Draft->Rank(57)==1&&P->Rank(59)==1&&P->Rank(57)==0);
 B.Ranks[Rules::Art]=255;
 TestTrue(TEXT("Invalid rank cannot commit"),!Rules::Commit(*P,B,Why)&&P->Rank(59)==1);
 TArray<uint8> Data;
 if(!UGameplayStatics::SaveGameToMemory(P,Data))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 TestTrue(TEXT("Stored builds survive a memory round trip"),Q&&Q->Presets.IsValidIndex(0)&&Rules::Same(Saved,Q->Presets[0])&&
  Q->Rank(59)==1&&Q->Roll(407).Favorite&&Q->DungeonStage(0)==2);
 return true;
}
#endif
