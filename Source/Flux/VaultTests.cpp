#include "Progress.h"
#include "LootUI.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxVaultDrops,"Flux.Argent.Vault",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxVaultDrops::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();auto* Control=NewObject<UFluxSave>();
 P->CampaignSeed=Control->CampaignSeed=757;
 P->Level=Control->Level=999;
 P->Wave=Control->Wave=40;
 P->BeginTempest(false);Control->BeginTempest(false);
 TestTrue(TEXT("Empty history"),!P->Findings.At(0)&&!P->Findings.At(-1));
 int Duplicates=0;
 for(int I=0;I<72;++I){
  const auto Before=P->Rolls;
  const auto Mastery=P->GunXP;
  const int Cash=P->Alloy,Fragments=P->Sparks;
  const auto From=I%2?VaultTrail::ESource::Cache:VaultTrail::ESource::Foe;
  const int Id=P->RollLoot(I%2!=0,From);
  Control->Findings={};
  TestEqual(TEXT("Recording does not change selection"),Control->RollLoot(I%2!=0),Id);
  const auto* Line=P->Findings.At(0);
  if(!Line||!Before.IsValidIndex(Id))return false;
  const auto& A=Before[Id];const auto& B=P->Roll(Id);
  TestTrue(TEXT("Snapshot and wallet match"),Line->Id==Id&&Line->Sector==40&&Line->Source==From&&
   Line->Grade==A.Quality&&Line->NewGrade==B.Quality&&Line->A==A.FirstValue&&Line->B==A.SecondValue&&
   Line->NextA==B.FirstValue&&Line->NextB==B.SecondValue&&Line->XP==P->GunXP[Id]-Mastery[Id]&&
   Line->Alloy==P->Alloy-Cash&&Line->Sparks==P->Sparks-Fragments);
  if(!Line->Fresh)++Duplicates;
 }
 TestTrue(TEXT("Bounded newest-first ledger"),Duplicates>0&&P->Findings.Count==24&&!P->Findings.At(24)&&
  P->Findings.At(23)->Source==VaultTrail::ESource::Foe);
 const int Reward=P->Advance();
 TestTrue(TEXT("Receipt uses cleared sector"),P->Findings.At(0)->Sector==40&&P->Findings.At(0)->Id==Reward);
 TArray<uint8> Buffer;
 if(!UGameplayStatics::SaveGameToMemory(P,Buffer))return false;
 auto* Loaded=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Buffer));
 TestTrue(TEXT("Transient history, permanent collection"),Loaded&&Loaded->Findings.Count==0&&Loaded->Owned==P->Owned&&
  Loaded->GunXP==P->GunXP&&Loaded->LootSerial==P->LootSerial&&Loaded->Equipped==P->Equipped);
 TestTrue(TEXT("Legacy shortcuts"),MoveLootFilter(0,-1)==17&&MoveLootFilter(17,-1)==16&&MoveLootFilter(0,1)==1);
 TSet<int> Visited;
 int Focus=0;
 for(int Page=0;Page<VaultTrail::Pages;++Page){
  for(int Row=0;Row<VaultTrail::Rows(Page);++Row){
   for(int Col=0;Col<6;++Col){
    const int Key=VaultTrail::Move(Focus,Col,Row);
    if(!TestTrue(TEXT("Every page can be traversed in both directions"),
       VaultTrail::Page(Key)==Page&&VaultTrail::Local(Key)==Row*6+Col&&
       VaultTrail::Move(Key,-Col,-Row)==Focus))return false;
    Visited.Add(Key);
   }
  }
  Focus=VaultTrail::Turn(Focus,1);
 }
 TestTrue(TEXT("All filters and Recent reachable"),Focus==0&&Visited.Num()==VaultTrail::Cells&&LootGroupCount()==Arsenal::Groups);
 for(int I=0;I<LootGroupCount();++I)if(MoveLootFilter(MoveLootFilter(I,-1),1)!=I)return false;
 return true;
}
#endif
