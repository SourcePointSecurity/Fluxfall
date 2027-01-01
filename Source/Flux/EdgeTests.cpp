#include "EdgeFight.h"
#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxEdgeTest,"Flux.Melee.Locker",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxEdgeTest::RunTest(const FString&)
{
 using namespace EdgeLaw;
 UFluxSave* Save=NewObject<UFluxSave>();
 FFluxEdgeLocker& B=Save->Edges;
 if(!TestEqual(TEXT("One free weapon per family"),B.Total(),Families))return false;
 TSet<FString> Unique;
 TSet<int> Traits;
 for(int Item=0;Item<Count;++Item){
  if(!TestTrue(TEXT("Starter ownership"),B.Owned(Item)==Starter(Item)))return false;
  Unique.Add(EdgeText::Name(Item));Traits.Add(Perk(Item));
  const auto Naked=B.Stats(Item,1);
  const auto Full=Sheet(Item,1200,MaxTune,11,MaxXP,0);
  if(!(Naked.Power>0&&Full.Power>Naked.Power&&Naked.Seconds>.16f&&Naked.Reach>175&&Naked.Degrees>0&&Naked.Degrees<90&&
   Full.Targets>=1&&Full.Crit>=7&&Full.Crit<100))return TestTrue(TEXT("Non-degenerate weapon stats"),false);
 }
 TestEqual(TEXT("Unique names"),Unique.Num(),Count);
 TestEqual(TEXT("All perk rules reachable"),Traits.Num(),Variants);
 int Cash=17;
 TestFalse(TEXT("Unowned item cannot be equipped"),B.Equip(1));
 TestFalse(TEXT("Unowned item cannot be tuned"),B.Adapt(1,Cash));
 TestFalse(TEXT("Reject overspending"),B.Adapt(0,Cash));
 TestEqual(TEXT("No debit on failure"),Cash,17);
 TestTrue(TEXT("Starter point"),B.Learn(0,0)&&!B.Learn(0,0));
 TestTrue(TEXT("Second point from landing hits"),B.Gain(0,12)&&!B.Learn(0,1)&&B.Learn(0,0));
 TestTrue(TEXT("Third point unlocks second row"),B.Gain(0,20)&&B.Learn(0,1));
 TestTrue(TEXT("Separate family"),B.Skill(1)==0&&B.Marks(1)==0);
 TestFalse(TEXT("Import above budget"),B.Recall(0,2+8));
 for(int K=1;K<=3100;K++){
  const int Found=B.Award(K,5,33,false);
  if(Found>=0&&(!Drop(K)||Lock(Found)>5))return TestTrue(TEXT("Stable early loot gates"),false);
 }
 TestEqual(TEXT("At level five, two styles per family"),B.Total(),2*Families);
 for(int K=1;K<=Count;++K)B.Award(K,1200,33,true);
 TestEqual(TEXT("New items take priority"),B.Total(),Count);
 TestTrue(TEXT("Last item selectable"),B.Equip(Count-1));
 Cash=10000;
 for(int K=0;K<MaxTune;K++){
  const int Before=Cash;
  if(!TestTrue(TEXT("Exact Alloy debit"),B.Adapt(Count-1,Cash)&&Cash==Before-Cost(K)))return false;
 }
 TestFalse(TEXT("No sixth rank"),B.Adapt(Count-1,Cash));
 for(int F=0;F<Families;++F){
  B.Gain(F*12,MAX_int32);
  B.Forms[F]=0;
  for(int Pick:{0,1,2,3,4,5,6,7,8,9})for(int T=0;T<2;++T)B.Learn(F,Pick);
  if(!(Legal(B.Skill(F))&&Spent(B.Skill(F))==LastRank&&!B.Learn(F,10)))return TestTrue(TEXT("Two capstones within finite budget"),false);
 }
 TestTrue(TEXT("Normal stick attacks"),Action(0,false,false,true,false,false,false,false,false)==Strike);
 TestTrue(TEXT("Preserve Quickdraw"),Action(0,true,false,true,false,false,false,false,false)==Wheel);
 TestTrue(TEXT("Aimed click overrides wheel"),Action(0,true,true,true,false,false,false,false,false)==Strike);
 TestTrue(TEXT("Stick and D-pad swap"),Action(1,false,false,true,false,false,false,false,false)==EdgeLaw::Crew&&Action(1,false,false,false,true,false,false,false,false)==Strike);
 TestTrue(TEXT("Bumper and Nova swap"),Action(2,false,false,false,false,true,false,false,false)==Strike&&Action(2,false,false,true,false,false,false,false,false)==Nova);
 TestTrue(TEXT("Preserve aimed spell"),Action(2,false,true,false,false,true,false,false,false)==None);
 TestTrue(TEXT("Always reach locker"),Action(1,true,true,false,true,false,false,false,false)==Locker);
 const int M=Save->GunXP[Save->Equipped];
 Save->Kill(true);
 TestEqual(TEXT("No free gun mastery on a melee kill"),Save->GunXP[Save->Equipped],M);
 B.Layout=2;B.Repeat=false;
 const FFluxPreset Preset=FLoadoutRules::Capture(*Save,2);
 TArray<uint8> Bytes;
 if(!UGameplayStatics::SaveGameToMemory(Save,Bytes))return TestTrue(TEXT("Encode profile"),false);
 UFluxSave* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!Copy)return TestTrue(TEXT("Decode profile"),false);
 Copy->Normalize();
 auto& C=Copy->Edges;
 TestTrue(TEXT("Normalized save roundtrip"),C.Total()==Count&&C.Stock==B.Stock&&C.Tune==B.Tune&&C.Forms==B.Forms&&
  C.Marks(7)==MaxXP&&C.Marks(11)==MaxXP&&C.Layout==2&&!C.Repeat&&C.Worn()==Count-1);
 C.Equip(24);
 TestTrue(TEXT("Restore preset"),C.Recall(Preset.EdgeId,Preset.EdgeCode)&&C.Worn()==Count-1);
 // A complete 24-family locker retains its last paid fork and fitted gear.
 C.Stock.SetNum(288);C.Tune.SetNum(288);C.Forms.SetNum(24);C.XP.SetNum(24);C.Techniques.SetNum(24);
 C.Equipped=287;C.Tune[287]=5;C.XP[23]=MaxXP;C.Techniques[23]=127;C.Repair();C.Repair();
 TestTrue(TEXT("All 288 previously collected weapons survive a double migration"),C.Total()==294&&C.Worn()==287&&
   C.Temper(287)==5&&C.Marks(23)==MaxXP&&C.ArtChoice(23)==127&&C.Skill(23)==B.Skill(23));
 for(int Kind=24;Kind<Families;++Kind)
  TestTrue(TEXT("Only the six starter models are added"),C.Owned(Kind*Variants)&&
   !C.Owned(Kind*Variants+1)&&!C.Skill(Kind)&&!C.Marks(Kind)&&!C.ArtChoice(Kind));
 // Twelve-family lockers keep the last paid fork and tuned blade.
 C.Stock.SetNum(144);C.Tune.SetNum(144);C.Forms.SetNum(12);C.XP.SetNum(12);C.Techniques.SetNum(12);
 C.Equipped=143;C.Tune[143]=4;C.Techniques[11]=23;C.Repair();
 TestTrue(TEXT("Keep the twelfth family across migration"),C.Total()==144+(Families-12)&&C.Worn()==143&&
   C.Temper(143)==4&&C.Marks(11)==MaxXP&&C.ArtChoice(11)==23&&C.Skill(11)==B.Skill(11));
 for(int Kind=12;Kind<Families;++Kind)
  TestTrue(TEXT("A returning player gets exactly one starter per new family"),C.Owned(Kind*Variants)&&
   !C.Owned(Kind*Variants+1)&&!C.Skill(Kind)&&!C.Marks(Kind)&&!C.ArtChoice(Kind));
 // Simulate a complete old locker. New families start empty apart from
 // their free sample while legacy tempering, mastery and gear stay put.
 C.Stock.SetNum(96);C.Tune.SetNum(96);C.Forms.SetNum(8);C.XP.SetNum(8);C.Techniques.SetNum(8);
 C.Equipped=95;C.Tune[95]=4;C.Techniques[7]=19;C.Repair();
 TestTrue(TEXT("Append all later families to an old locker"),C.Total()==96+(Families-8)&&C.Worn()==95&&C.Temper(95)==4&&
   C.Marks(7)==MaxXP&&C.ArtChoice(7)==19&&C.Skill(7)==B.Skill(7));
 for(int Kind=8;Kind<Families;++Kind)
  TestTrue(TEXT("Each added starter is available and untrained"),C.Owned(Kind*Variants)&&!C.Owned(Kind*Variants+1)&&
   !C.Skill(Kind)&&!C.Marks(Kind)&&!C.ArtChoice(Kind));
 C.Stock.Init(-1,Count+16);C.Tune.Init(300,19);C.XP.Init(-4,7);C.Forms.Init(0xffffff,8);C.Equipped=4096;C.Layout=-1;C.Repair();
 TestTrue(TEXT("Malformed data repaired"),C.Total()==Families&&C.Temper(0)==MaxTune&&C.Temper(1)==0&&C.Worn()==0&&C.Layout==0&&!C.Marks(0)&&!C.Skill(0));
 return true;
}
#endif
