#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonwellProfileTest,"Flux.Moonwell.Bonds",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FMoonwellProfileTest::RunTest(const FString&)
{
 using R=FLoadoutRules;
 FString Why;
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=771;
 P->EquipSpell(0,3);
 P->SpellLearn(3,0);
 const auto Original=P->Spell(3);
 auto Old=R::Capture(*P,0);
 Old.MoonCode=INDEX_NONE;
 TestTrue(TEXT("Legacy preset and classic root"),R::Valid(Old)&&P->SpellRank(3,0)==1&&
  Original.Form==0&&Original.Gift==0&&P->SelectWolf(0,0));
 TestFalse(TEXT("Locked gift cannot be installed"),P->SelectWolf(0,1));
 TestFalse(TEXT("Locked form cannot be installed"),P->SelectWolf(2,0));
 TestTrue(TEXT("No synthetic or unauthorized earn"),!P->FindWolf(15,false,false)&&!P->FindWolf(5,true,false)&&P->MoonBossWave==0);
 TestTrue(TEXT("Choose a first boss track"),P->TrackWolf(2)&&P->FindWolf(11,true,true)==2);
 TestTrue(TEXT("Track change cannot duplicate first boss"),P->TrackWolf(1)&&!P->FindWolf(11,true,true));
 TestTrue(TEXT("Second source on same wave"),P->FindWolf(15,false,true)==1&&!P->FindWolf(7,false,true)&&!P->FindWolf(3,false,true));
 P->Wave=2;
 TestTrue(TEXT("Boss backs up missing family"),P->FindWolf(7,false,true)==1&&P->FindWolf(21,true,true)==2);
 TestTrue(TEXT("Both roles open"),P->SelectWolf(1,0)&&P->SelectWolf(2,0));
 for(int N=0;N<5;++N)P->AwardSpellXP(3,20);
 TestTrue(TEXT("MK 3 opens classic gifts but hunts still required for other forms"),
  P->SpellMK(3)==3&&P->SelectWolf(0,2)&&!P->SelectWolf(2,1));
 for(int I=3;I<=4;++I){
  P->Wave=I;
  TestTrue(TEXT("Advance each track once"),P->FindWolf(7,false,true)==1&&P->FindWolf(17,false,true)==2);
 }
 TestTrue(TEXT("No leftover pin or duplicate"),!P->MoonTarget&&!P->FindWolf(5,true,true)&&!P->TrackWolf(1));
 for(int Form=0;Form<=2;++Form)for(int Gift=0;Gift<=2;++Gift){
  TestTrue(TEXT("Unlocked choice"),P->SelectWolf(Form,Gift));
  const auto Cast=P->Spell(3);
  TestTrue(TEXT("One school, immutable base stats"),Cast.Form==Form&&Cast.Gift==Gift&&Cast.Cooldown==Original.Cooldown&&
   Cast.Cost==Original.Cost&&P->SpellRank(3,0)==1&&P->SpellSlot(0)==3&&P->Spell(1).Form==0&&P->Spell(1).Gift==0);
 }
 const auto Hart=P->Spell(3);
 P->Presets[0]=R::Capture(*P,0);
 TestTrue(TEXT("Both choices stored"),P->Presets[0].MoonCode==8&&P->SelectWolf(1,1));
 TestTrue(TEXT("Legacy recall leaves current companion"),R::Commit(*P,Old,Why)&&P->WolfForm()==1&&P->WolfGift()==1);
 TestTrue(TEXT("Next cast only"),Hart.Form==2&&Hart.Gift==2&&P->Spell(3).Form==1);
 TArray<uint8> Data;
 if(!TestTrue(TEXT("Memory image"),UGameplayStatics::SaveGameToMemory(P,Data)))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!TestNotNull(TEXT("Restored image"),Q))return false;
 TestTrue(TEXT("Earned form and current gift survive"),Q->MoonShield==4&&Q->MoonHart==4&&Q->WolfForm()==1&&Q->WolfGift()==1);
 TestTrue(TEXT("Recalled companion and gift survive"),R::Commit(*Q,Q->Presets[0],Why)&&Q->WolfForm()==2&&Q->WolfGift()==2&&
  Q->SpellMK(3)==3&&Q->SpellRank(3,0)==1&&Q->MoonBossWave==Q->Wave&&Q->MoonHartWave==Q->Wave);
 auto Invalid=Q->Presets[0];Invalid.MoonCode=9;
 TestFalse(TEXT("Bad selection"),R::Valid(Invalid));
 Q->MoonShield=0;
 Invalid.MoonCode=3;
 TestTrue(TEXT("No free unlock via preset"),!R::Commit(*Q,Invalid,Why)&&!Why.IsEmpty()&&Q->WolfForm()==2&&Q->WolfGift()==2);
 Q->MoonHart=MAX_int32;Q->MoonChoice=-100;Q->MoonTarget=33;
 TestTrue(TEXT("Reject out-of-range counts and IDs"),Q->WolfForm()==0&&!Q->WolfGift()&&!Q->Bond().Track&&!Q->Bond().Own(2));
 return true;
}
#endif
