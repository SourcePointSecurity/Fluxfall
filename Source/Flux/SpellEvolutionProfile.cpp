#include "SpellEvolutionSwitch.h"
#if FLUX_SPELL_EVOLUTIONS && WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "Loadout.h"
#include "SpellEvolutionRules.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxEvolutionProfile,"Flux.Spells.EvolutionProfile",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxEvolutionProfile::RunTest(const FString&)
{
 namespace E=SpellEvo;
 using Kits=FLoadoutRules;
 static_assert(Kits::Entries==77&&Kits::Version==1);
 auto Image=[](UFluxSave* P){
  TArray<uint8> Bytes;
  UGameplayStatics::SaveGameToMemory(P,Bytes);return Bytes;
 };
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=914;P->Wave=4;P->Normalize();
 if(!TestTrue(TEXT("Transient profile only"),P->GetOuter()==GetTransientPackage()&&!P->ReadOnly()&&
  !P->SaveRevision()&&P->Spellbooks.Num()==8&&P->Presets.Num()==4))return false;
 TestTrue(TEXT("Refuse invalid IDs"),!P->SetEvolution(-1,0)&&!P->SetEvolution(8,1)&&
  P->EvolutionCode(99)==0&&P->EvolutionMK(999)==0);
 const auto Basic=Kits::Capture(*P,0);
 TestTrue(TEXT("Old school defaults to base"),Basic.EvolveA==0&&Basic.EvolveB==0&&
  FFluxSpellRecord{}.Evolution==0&&FFluxPreset{}.EvolveA==-1&&FFluxPreset{}.EvolveB==-1);
 int Paths[8]{};
 int XP[8]{};
 for(int Id=0;Id<E::Schools;++Id){
  auto& B=P->Spellbooks[Id];B.Experience=0;B.Evolution=0;
  P->SpellReset(Id);
  if(!TestTrue(TEXT("Existing first point works"),P->SpellLearn(Id,Id%3)))return false;
  for(int MK:E::Thresholds){
   const int Delta=E::MinXP(MK)-B.Experience;
   P->AwardSpellXP(Id,Delta-1);
   TestTrue(TEXT("Next evolution point blocked 1 XP before threshold"),E::Next(P->EvolutionMK(Id))==MK);
   P->AwardSpellXP(Id,1);
   TestTrue(TEXT("Milestone follows existing school XP"),P->SpellMK(Id)==MK&&P->SpellProgress(Id)==0&&
    P->EvolutionMK(Id)==MK&&E::Budget(MK)==E::Budget(MK-1)+1);
   if(MK==3){
    TestTrue(TEXT("First form affordable"),P->SetEvolution(Id,1));
    TestFalse(TEXT("Reject free higher rank"),P->SetEvolution(Id,2));
   }
  }
  const int Packed=E::Place(E::Place(E::Place(0,0,Id%2,3),1,(Id/2)%2,2),2,(Id/4)%2,2);
  const auto Stored=B.Ranks;const auto OldMK=P->SpellMK(Id);const auto Stat=P->Spell(Id);
  const auto Cost=P->SpellPoints(Id);
  TestTrue(TEXT("Store all three rows"),P->SetEvolution(Id,Packed)&&P->EvolutionCode(Id)==Packed);
  TestTrue(TEXT("Old point count, rank table and base cast do not change"),
   Stored==B.Ranks&&OldMK==P->SpellMK(Id)&&Cost==P->SpellPoints(Id)&&Cost==11&&
   Stat.Cost==P->Spell(Id).Cost&&Stat.Damage==P->Spell(Id).Damage&&Stat.Cooldown==P->Spell(Id).Cooldown);
  TestTrue(TEXT("Prevent overspend"),!P->SetEvolution(Id,E::Place(Packed,2,0,3))&&P->EvolutionCode(Id)==Packed);
  TestTrue(TEXT("Base tree reset preserves evolution"),P->SpellReset(Id)&&P->EvolutionCode(Id)==Packed&&P->SpellPoints(Id)==12);
  TestTrue(TEXT("Evolution reset retains mastery"),P->SetEvolution(Id,0)&&P->SpellMK(Id)==OldMK&&P->SpellPoints(Id)==12);
  P->SetEvolution(Id,Packed);
  Paths[Id]=Packed;XP[Id]=B.Experience;
 }
 P->EquipSpell(0,1);P->EquipSpell(1,6);
 const auto Saved=Kits::Capture(*P,1);
 if(!TestTrue(TEXT("Capture selected books only"),Saved.EvolveA==Paths[1]&&Saved.EvolveB==Paths[6]&&Kits::Valid(Saved)))return false;
 P->Presets[1]=Saved;
 const auto Data=Image(P);
 auto* Restored=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!TestNotNull(TEXT("Real SaveGame in-memory round trip"),Restored))return false;
 Restored->Normalize();
 for(int I=0;I<E::Schools;++I)
  TestTrue(TEXT("All eight choices and school experience survive normalization"),
   Restored->EvolutionCode(I)==Paths[I]&&Restored->Spellbooks[I].Experience==XP[I]);
 TestTrue(TEXT("Recall list persists"),Kits::Same(Saved,Restored->Presets[1]));
 FString Reason;
 Restored->SetEvolution(1,0);Restored->SetEvolution(6,0);
 const auto Empty=Kits::Capture(*Restored,1);
 if(!TestTrue(TEXT("A different evolution changes comparison"),!Kits::Same(Empty,Saved)))return false;
 const auto Prior=Image(Restored);
 auto* Readback=Kits::Preview(*Restored,Saved,Reason);
 if(!TestTrue(TEXT("Preview is separate and keeps XP"),Readback&&Readback->EvolutionCode(1)==Paths[1]&&
    Readback->EvolutionCode(6)==Paths[6]&&Image(Restored)==Prior))return false;
 if(!TestTrue(TEXT("Apply both paths from one preset"),Kits::Commit(*Restored,Saved,Reason)&&
    Restored->EvolutionCode(1)==Paths[1]&&Restored->EvolutionCode(6)==Paths[6]&&
    Restored->EvolutionCode(4)==Paths[4]&&Restored->Spellbooks[6].Experience==XP[6]))return false;
 auto Legacy=Empty;
 Legacy.EvolveA=Legacy.EvolveB=INDEX_NONE;
 TestTrue(TEXT("V1 without evolution keys does not erase them"),Kits::Valid(Legacy)&&Kits::Commit(*Restored,Legacy,Reason)&&
  Restored->EvolutionCode(1)==Paths[1]&&Restored->EvolutionCode(6)==Paths[6]);
 TestTrue(TEXT("A modern explicit zero can clear the form"),Kits::Commit(*Restored,Empty,Reason)&&
  !Restored->EvolutionCode(1)&&!Restored->EvolutionCode(6));
 Restored->Spellbooks[1].Experience=100;
 const auto Guard=Image(Restored);
 TestTrue(TEXT("No partial recall of an unaffordable sibling"),!Kits::Commit(*Restored,Saved,Reason)&&
  !Reason.IsEmpty()&&Image(Restored)==Guard);
 auto Damaged=Saved;Damaged.EvolveB=7;
 TestTrue(TEXT("Damaged slot rejected intact"),!Kits::Valid(Damaged)&&!Kits::Commit(*Restored,Damaged,Reason)&&Image(Restored)==Guard);
 Restored->SessionLocked=true;
 TestFalse(TEXT("Protected profile cannot train"),Restored->SetEvolution(1,1));
 Restored->SessionLocked=false;
 Restored->Spellbooks[1].Evolution=Paths[1];
 Restored->Spellbooks[2].Evolution=7;
 Restored->Spellbooks[3].Evolution=-1;
 Restored->NormalizeSpells();
 TestTrue(TEXT("Sanitize malformed words and trim valid branches to XP"),
  Restored->Spellbooks[1].Evolution==E::Clean(Paths[1],3)&&Restored->Spellbooks[2].Evolution==0&&
  Restored->Spellbooks[3].Evolution==0);
 Restored->Bench.Loan=true;
 TestTrue(TEXT("Full loan, zero XP fabrication"),Restored->EvolutionMK(1)==18&&Restored->SetEvolution(1,Paths[1])&&
  Restored->SpellMK(1)==3&&Restored->Spellbooks[1].Experience==100);
 Restored->Bench.Loan=false;
 Restored->NormalizeSpells();
 TestTrue(TEXT("Training limit restored outside the loan"),E::Spent(Restored->EvolutionCode(1))==1);
 return true;
}
#endif
