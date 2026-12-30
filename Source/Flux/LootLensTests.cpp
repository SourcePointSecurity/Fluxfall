#include "Progress.h"
#include "LootLens.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootPrioritiesTest,"Flux.Highwater.LootPriorities",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FLootPrioritiesTest::RunTest(const FString&)
{
 using namespace FluxLootLens;
 using Source=VaultTrail::ESource;
 for(int Route=Firearm;Route<=Two;++Route){
  auto* A=NewObject<UFluxSave>();auto* B=NewObject<UFluxSave>();
  for(auto* P:{A,B}){
   P->CampaignSeed=757;P->Level=48;P->Wave=17;
   P->BeginTempest(false);P->Normalize();
   P->EquipSpell(0,0);P->EquipSpell(1,1);P->FocusGun=P->Equipped;
  }
  if(!TestTrue(TEXT("Old saves start with all notices and no training"),A->Priorities.Read().Same(FPolicy{})&&!A->Priorities.Credit))return false;
  const int Target=Subject(*A,Route);
  if(!TestTrue(TEXT("Valid beneficiary and profile"),Target>=0&&A->Priorities.Write({Quiet,255,4,Route})))return false;
  int Paid=0,Credit=0,Awards=0,Notes=0;
  for(int N=0;N<272;++N){
   const bool Elite=N%8==5;
   const auto From=Elite?Source::Cache:N%5==4?Source::Sector:Source::Foe;
   const int Left=A->RollLoot(Elite,From);
   const int Right=B->RollLoot(Elite,From);
   if(!TestTrue(TEXT("Same IDs, permanent inventories and currency"),
    Left==Right&&Left>=0&&A->Owned==B->Owned&&A->Alloy==B->Alloy&&A->Sparks==B->Sparks&&A->FocusProgress==B->FocusProgress))return false;
   const auto* Item=A->Findings.At(0);const auto* Control=B->Findings.At(0);
   if(!TestTrue(TEXT("Same receipt before the training award"),
    Item&&Control&&Item->Fresh==Control->Fresh&&Item->Source==Control->Source&&Item->XP==Control->XP&&
    Item->Primary==Control->Primary&&Item->Secondary==Control->Secondary&&Item->NextA==Control->NextA&&
    Item->NextB==Control->NextB&&Item->NewGrade==Control->NewGrade&&Item->Alloy==Control->Alloy&&
    Item->RollNo==Control->RollNo&&!Control->Training&&!Control->Steps))return false;
   if(From==Source::Foe&&!Item->Fresh&&!Item->Ordered){
    const int Step=Improved(*Item)?1:2;
    ++Notes;Credit+=Step;
    const int BonusXP=Credit>=4?Bonus[Route]:0;
    if(BonusXP){Paid+=BonusXP;++Awards;Credit-=4;}
    if(!TestTrue(TEXT("Exact training counter and grant"),Item->Steps==Step&&Item->After==Credit&&Item->Teacher==Route&&
       Item->Subject==Target&&Item->Training==BonusXP&&A->Priorities.Credit==Credit&&A->Priorities.Awards==Awards))return false;
    auto Again=*Item;Again.Teacher=Again.Training=Again.Steps=0;
    Share(*A,Again);
    if(!TestTrue(TEXT("Cannot cash a second copy of a receipt"),!Again.Teacher&&!Again.Steps&&!Again.Training&&
        A->Priorities.Credit==Credit&&A->Priorities.Awards==Awards))return false;
   }else if(!TestTrue(TEXT("Other sources and first copies award nothing"),
       !Item->Training&&!Item->Teacher&&!Item->Steps&&A->Priorities.Credit==Credit&&A->Priorities.Awards==Awards))return false;
  }
  if(!TestTrue(TEXT("Multiple payouts per route"),Notes>12&&Awards>=3))return false;
  for(int I=0;I<A->GunCount();++I)
   if(!TestEqual(TEXT("Held gun bonus stays on the recipient"),A->GunXP[I]-B->GunXP[I],Route==Firearm&&I==Target?Paid:0))return false;
  for(int I=0;I<A->SchoolCount;++I)
   if(!TestEqual(TEXT("Spell XP only goes to the chosen slot"),A->SpellCareerXP(I)-B->SpellCareerXP(I),Route>=One&&I==Target?Paid:0))return false;
  for(int I=0;I<A->Edges.XP.Num();++I)
   if(!TestEqual(TEXT("Melee XP belongs to the worn family"),A->Edges.Marks(I)-B->Edges.Marks(I),Route==Edge&&I==EdgeLaw::Family(Target)?Paid:0))return false;
  TArray<uint8> Buffer;
  if(!TestTrue(TEXT("Archive to memory"),UGameplayStatics::SaveGameToMemory(A,Buffer)))return false;
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Buffer));
  if(!TestTrue(TEXT("Load from memory"),Copy!=nullptr))return false;
  Copy->Normalize();
  if(!TestTrue(TEXT("Settings and credits persist, receipt list stays temporary"),
    Copy->Priorities.Read().Same(A->Priorities.Read())&&Copy->Priorities.Credit==Credit&&Copy->Priorities.Awards==Awards&&
    Copy->Priorities.LastCredit==A->Priorities.LastCredit&&!Copy->Findings.Count))return false;
  Copy->Priorities.Reasons=1283;Copy->Priorities.Grade=-17;Copy->Priorities.Route=82;
  Copy->Priorities.Display=INT_MIN;Copy->Priorities.Credit=INT_MAX;Copy->Priorities.LastCredit=-6;
  Copy->Normalize();
  if(!TestTrue(TEXT("Malformed values fail open, no bonus"),
    Copy->Priorities.Read().Same(FPolicy{})&&!Copy->Priorities.Credit&&!Copy->Priorities.LastCredit))return false;
 }
 return true;
}
#endif
