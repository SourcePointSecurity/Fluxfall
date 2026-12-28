#include "Hero.h"
#include "Loadout.h"
#include "PathRules.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSolsticeProfileTest,"Flux.Solstice.Builds.Profile",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSolsticeProfileTest::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();
 P->Level=80;P->Shards=P->BossKills=9;P->CampaignSeed=757;
 for(int H=0;H<14;H++){
  P->Hero=H;P->HeroPaths[H]=H%2?13:26;
  for(int I=0;I<6;I++)Crew::Learn(P,I);
  for(int I=0;I<3;I++)Crew::Select(P,I*2+H%2);
 }
 P->Presets[0]=FLoadoutRules::Capture(*P,0);
 P->HeroRanks.SetNum(84);P->HeroChoices.SetNum(42);P->HeroPaths.SetNum(14);
 const auto R=P->HeroRanks,C=P->HeroChoices,L=P->HeroPaths;
 P->Normalize();
 if(!TestTrue(TEXT("Append two operators"),P->HeroRanks.Num()==Crew::RankSlots&&P->HeroChoices.Num()==Crew::ChoiceSlots&&P->HeroPaths.Num()==Crew::Count))return false;
 for(int I=0;I<Crew::RankSlots;++I)TestEqual(TEXT("Rank indices"),P->HeroRanks[I],I<84?R[I]:0);
 for(int I=0;I<Crew::ChoiceSlots;++I)TestEqual(TEXT("Mode indices"),P->HeroChoices[I],I<42?C[I]:0);
 for(int I=0;I<Crew::Count;++I)TestEqual(TEXT("Path indices"),P->HeroPaths[I],I<14?L[I]:0);
 for(int H:{Crew::Kora,Crew::Vale}){
  P->Hero=H;
  TestTrue(TEXT("Independent budget"),Crew::Points(P)==9&&!Crew::Learn(P,4)&&!Crew::Build(P).Mode);
  for(int I:{0,1,2,3,4,5,0,2,3})TestTrue(TEXT("Valid spend"),Crew::Learn(P,I));
  TestFalse(TEXT("No overspending"),Crew::Learn(P,1));
  for(int I:{1,2,4})TestTrue(TEXT("Set three choices"),Crew::Select(P,I));
  P->HeroPaths[H]=H==Crew::Kora?26:13;
  P->Presets[H-13]=FLoadoutRules::Capture(*P,H-13);
  const auto Active=Crew::Build(P);
  Crew::Select(P,5);
  const auto New=Crew::Build(P);
  TestTrue(TEXT("Immutable activation"),Active.Mode==1&&New.Mode==2&&Active.Cooldown==18&&Active.Resource==2&&Active.Stance==1);
  if(H==Crew::Kora){
   TestTrue(TEXT("Single counter and sweep limits"),Active.Targets==1&&New.Targets==8&&
    Active.Capacity==1&&New.Capacity==5&&Active.Duration<New.Duration&&Active.Mark<Active.Duration&&
    Active.SunDamage(80,0,true)==Active.SunDamage(80,0,false)&&Active.SunDamage(80,1,true)>Active.SunDamage(80,1,false)&&
    New.SunDamage(80,5,true)==New.SunDamage(80,12,true)&&!Active.StoneDamage(80));
  }else{
   TestTrue(TEXT("Long cover and narrow burst"),Active.Shots==9&&New.Shots==8&&Active.Shield>0&&!New.Shield&&
    !Active.Mana&&New.Mana==25&&Active.Radius>New.Radius&&Active.StoneDamage(80)<New.StoneDamage(80)&&
    FMath::IsNearlyEqual(Active.Shots*Active.Interval,Active.Duration,.0001f)&&!New.SunDamage(80,1,true));
  }
  SlipPaths::FWindow W;
  W.Begin(H,13,18,P->Equipped,0);
  const auto Opening=H==Crew::Kora?SlipPaths::EGoal::Parry:SlipPaths::EGoal::Crossing;
  TestTrue(TEXT("Unique power signal and phase nonce"),W.GoalNow()==Opening&&
   W.Signal(H,1.f,Opening,W.Serial-1)==SlipPaths::ESignal::Idle&&
   W.Signal(H,1.f,Opening,W.Serial)==SlipPaths::ESignal::Ready&&
   W.Signal(H,1.f,Opening,W.Serial)==SlipPaths::ESignal::Idle&&
   W.Spend(H,1.1f)&&!W.Spend(H,1.2f));
 }
 TArray<uint8> Bytes;
 if(!TestTrue(TEXT("In-memory round trip"),UGameplayStatics::SaveGameToMemory(P,Bytes)))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!TestNotNull(TEXT("Restore"),Q))return false;
 Q->Normalize();
 TestTrue(TEXT("All three trees persist"),P->HeroChoices==Q->HeroChoices&&P->HeroRanks==Q->HeroRanks&&P->HeroPaths==Q->HeroPaths);
 FString Reason;
 for(int I:{2,1,0}){
  const auto B=Q->Presets[I];
  TestTrue(TEXT("New and restored presets"),FLoadoutRules::Commit(*Q,B,Reason)&&Q->Hero==13+I&&Q->Shards==9&&
    FLoadoutRules::Same(B,FLoadoutRules::Capture(*Q,I)));
 }
 Q->Level=1;Q->Shards=Q->BossKills=0;Q->HeroRanks.Init(2,117);Q->HeroChoices.Init(2,117);Q->Normalize();
 for(int H:{Crew::Kora,Crew::Vale}){
  Q->Hero=H;
  TestTrue(TEXT("Corrupt ranks respect live unlocks"),Crew::Rank(Q,0)==1&&!Crew::Points(Q)&&!Crew::Build(Q).Mode&&!Q->HeroPaths[H]);
 }
 return true;
}
#endif
