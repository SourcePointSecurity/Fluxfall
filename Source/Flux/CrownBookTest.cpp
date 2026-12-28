#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Loadout.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCrownBookTest,"Flux.Crown.Spells",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxCrownBookTest::RunTest(const FString&)
{
 using R=FLoadoutRules;
 auto Copy=[](UFluxSave* Profile)->UFluxSave*{
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(Profile,Bytes))return nullptr;
  return Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 };
 auto* Old=NewObject<UFluxSave>();
 Old->Wave=7;Old->CampaignSeed=700;Old->Normalize();
 Old->EquipSpell(0,3);Old->EquipSpell(1,2);
 for(int K=0;K<4;++K){
  auto& B=Old->Spellbooks[K];B.Experience=1540;B.HuntSteps=K<3?4:0;B.Grade=3;B.BookRank=48+K;
  B.CatalystMask=31;B.ActiveCatalyst=K+1;
  for(int I:{0,1,2,3,4,5,4,7})Old->SpellLearn(K,I);
 }
 Old->RitualSlot=3;Old->Presets[0]=R::Capture(*Old,8);
 Old->Spellbooks.SetNum(4);
 auto* P=Copy(Old);
 if(!TestNotNull(TEXT("Old image"),P))return false;
 P->Normalize();
 if(!TestEqual(TEXT("Append all missing records"),P->Spellbooks.Num(),UFluxSave::SchoolCount))return false;
 FString Why;
 TestTrue(TEXT("Old preset still applies"),R::Same(Old->Presets[0],P->Presets[0])&&R::Preview(*P,P->Presets[0],Why)!=nullptr);
 TestTrue(TEXT("Original pair and Pack Bell"),P->SpellSlot(0)==3&&P->SpellSlot(1)==2&&P->Spell(3).Focused);
 for(int K=0;K<4;++K)
  TestTrue(TEXT("Existing ranks, catalysts, title and tome"),P->Spell(K).Execute&&P->SpellRank(K,67)==1&&
    P->Catalyst(K)==K+1&&P->TomeRank(K)==48+K&&P->SpellMK(K)==12);
 for(int K:{4,5}){
  const int Target=K==4?16:8;
  TestTrue(TEXT("Fresh school"),P->SpellPoints(K)==1&&!P->RitualOwned(K)&&P->TomeGrade(K)==0);
  TestTrue(TEXT("Track only before earned"),P->RitualAction(K,false,false)&&P->RitualSlot==K-1&&P->Spell(K-1).Focused&&!P->Spell(K).Focused);
  TestTrue(TEXT("Practice and duplicate stamp"),P->RitualCredit(Target,false,true)<0&&
   P->RitualCredit(Target,false,false)==K&&P->RitualProgress(K)==2&&P->RitualCredit(Target,false,false)<0);
  ++P->Wave;P->EliteRewardWave=P->Wave;
  TestTrue(TEXT("Boss fallback once, natural still valid"),P->RitualCredit(5,true,false)==K&&
   P->RitualCredit(5,true,false)<0&&P->RitualProgress(K)==3&&P->RitualCredit(Target,false,false)==K);
  const auto Plain=P->Spell(K);
  TestTrue(TEXT("Focus changes behavior and costs power"),P->RitualAction(K,false,false)&&P->Spell(K).Focused&&
   P->Spell(K).Damage<Plain.Damage&&(K==4?P->Spell(K).Pull>Plain.Pull:P->Spell(K).Interval<Plain.Interval));
  ++P->Wave;
  P->AwardSpellXP(K,1540);
  for(int I:{60,61,62,63,64,65,64})P->SpellLearn(K,I);
  TestTrue(TEXT("Capstone index and mutually exclusive modes"),P->SpellLearn(K,66)&&!P->SpellLearn(K,67)&&P->Spell(K).Mode==1&&
    P->SpellRefund(K,66)&&P->SpellLearn(K,67)&&P->Spell(K).Mode==2);
 }
 P->EquipSpell(0,4);P->EquipSpell(1,5);P->Presets[1]=R::Capture(*P,10);
 auto* Q=Copy(P);
 if(!TestNotNull(TEXT("Expanded image"),Q))return false;
 Q->Normalize();
 TestTrue(TEXT("Undertide and Moon Gate roundtrip"),Q->RitualSlot==5&&Q->SpellSlot(0)==4&&Q->SpellSlot(1)==5&&
  Q->Spell(4).Mode==2&&Q->Spell(5).Budget==12&&Q->Spell(5).Focused);
 TestTrue(TEXT("Swap old then new without losing focus or progress"),R::Commit(*Q,Q->Presets[0],Why)&&Q->Spell(3).Focused&&
  R::Commit(*Q,Q->Presets[1],Why)&&Q->Spell(5).Focused&&Q->Spell(3).Execute&&Q->Spell(4).Mode==2);
 Q->Spellbooks[4].ActiveCatalyst=4;Q->Spellbooks[4].CatalystMask=31;Q->Spellbooks[4].Ranks.Reset();
 Q->Spellbooks[5].Ranks.Init(255,35);Q->EquippedSpells={5,5,2};Q->Normalize();
 TestTrue(TEXT("Corrupt slots and ranks recovered"),Q->SpellSlot(0)==5&&Q->SpellSlot(1)==0&&Q->SpellSlot(2)<0&&
  Q->SpellPoints(4)==12&&Q->SpellPoints(5)>=0&&Q->Spellbooks[5].Ranks.Num()==9);
 auto Bad=Q->Presets[1];Bad.CoreA=4;
 TestTrue(TEXT("No forged Starshard"),!Q->CatalystOwned(4,4)&&!Q->Catalyst(4)&&!R::Preview(*Q,Bad,Why));
 Q->Spellbooks.Reset();Q->EquippedSpells={-5,100};Q->RitualTarget=42;Q->Normalize();
 TestTrue(TEXT("Absent legacy book data"),Q->Spellbooks.Num()==UFluxSave::SchoolCount&&Q->SpellSlot(0)==0&&Q->SpellSlot(1)==1&&Q->RitualSlot<0&&Q->RitualTarget<0);
 return true;
}
#endif
