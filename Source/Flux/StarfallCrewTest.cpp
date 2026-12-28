#include "Hero.h"
#include "Loadout.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStarfallCrewTest,"Flux.Starfall.Crew",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
 EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)
bool FStarfallCrewTest::RunTest(const FString& Parameters)
{
 auto* P=NewObject<UFluxSave>();
 P->Level=80;P->Shards=9;P->BossKills=9;P->CampaignSeed=757;
 P->PlateStock[2]=6;
 if(!TestTrue(TEXT("Wear Lantern"),P->FitPlate(2,2)))return false;
 for(int H=0;H<10;++H){
  P->Hero=H;
  for(int I=0;I<6;++I)Crew::Learn(P,I);
  for(int I=0;I<3;++I)Crew::Select(P,I*2+H%2);
 }
 P->Presets[0]=FLoadoutRules::Capture(*P,0);
 P->HeroRanks.SetNum(60);P->HeroChoices.SetNum(30);
 const auto OldRanks=P->HeroRanks,OldChoices=P->HeroChoices;
 P->Normalize();
 if(!TestTrue(TEXT("Preserve legacy ranks and choices"),P->HeroRanks.Num()==Crew::RankSlots&&P->HeroChoices.Num()==Crew::ChoiceSlots))return false;
 for(int I=0;I<Crew::RankSlots;++I)TestEqual(TEXT("Prior rank slots never shift"),P->HeroRanks[I],I<60?OldRanks[I]:0);
 for(int I=0;I<Crew::ChoiceSlots;++I)TestEqual(TEXT("Prior choices never shift"),P->HeroChoices[I],I<30?OldChoices[I]:0);
 TestTrue(TEXT("Previous operator and loan remain intact"),P->Hero==Crew::Briar&&Crew::Build(P).Pulses()==4&&P->Presets[0].Hero==Crew::Briar);
 FString Why;
 for(int H:{Crew::Lyra,Crew::Beryl}){
  P->Hero=H;
  TestTrue(TEXT("New operators start unspent"),Crew::Points(P)==9&&!Crew::Open(P,5)&&!Crew::Build(P).Mode);
  for(int I=0;I<6;++I)TestTrue(TEXT("First rank reachable"),Crew::Learn(P,I));
  for(int I:{0,2,3})TestTrue(TEXT("Second rank reachable"),Crew::Learn(P,I));
  TestFalse(TEXT("Budget bound"),Crew::Learn(P,4));
  for(int I:{1,2,4})TestTrue(TEXT("Utility, stance, power style"),Crew::Select(P,I));
  P->Presets[H-9]=FLoadoutRules::Capture(*P,H);
  const auto Frozen=Crew::Build(P);
  TestTrue(TEXT("Switching styles cannot mutate live cast"),Crew::Select(P,5)&&Crew::Build(P).Mode==2&&Frozen.Mode==1&&
   Frozen.Resource==2&&Frozen.Stance==1&&Frozen.Cooldown==18);
  if(H==Crew::Lyra){
   TestTrue(TEXT("Needlepoint replaces target count with single-target strikes"),Frozen.Targets==1&&Frozen.Shots==5&&
    Frozen.Range==3900&&Frozen.Duration==6.5f&&Frozen.LoomDamage(20)>215&&Frozen.BellDamage(20,9)==0);
   const auto Spread=Crew::Build(P);
   TestTrue(TEXT("Constellation extends spread and doubles stun"),Spread.Targets==9&&Spread.Shots==1&&Spread.Stun==Frozen.Stun*2);
  }else{
   TestTrue(TEXT("Shield style clips to remaining space"),Frozen.Capacity==9&&Frozen.Duration==7&&Frozen.Radius==305&&
    Frozen.Range==1050&&Frozen.BellDamage(20,9)==0&&Frozen.BellShield(9,200,40)==40&&Frozen.BellShield(9,200,85)==0);
   const auto Counter=Crew::Build(P);
   TestTrue(TEXT("No free or overcap payload"),Counter.Capacity==12&&Counter.BellDamage(20,0)==0&&Counter.LoomDamage(20)==0&&
    Counter.BellDamage(20,9999)==Counter.BellDamage(20,12)&&Counter.BellShield(12,100,0)==0);
   P->Presets[3]=FLoadoutRules::Capture(*P,H);
  }
 }
 TArray<uint8> Data;
 if(!UGameplayStatics::SaveGameToMemory(P,Data))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!TestNotNull(TEXT("Save memory roundtrip"),Q))return false;
 Q->Normalize();
 TestTrue(TEXT("All prior builds persist"),Q->Hero==Crew::Beryl&&P->HeroRanks==Q->HeroRanks&&P->HeroChoices==Q->HeroChoices);
 for(int I=0;I<4;++I){
  const auto B=Q->Presets[I];
  TestTrue(TEXT("Both new heroes and prior builds recall"),FLoadoutRules::Commit(*Q,B,Why)&&Q->Hero==B.Hero&&
   Q->Plate==2&&Q->Lining==2&&FLoadoutRules::Same(B,FLoadoutRules::Capture(*Q,I)));
 }
 Q->Hero=Crew::Lyra;Q->Shards=2;Q->HeroRanks.Init(2,100);Q->HeroRanks[Crew::Lyra*Crew::Nodes]=0;
 Q->HeroChoices.Init(2,60);Q->Normalize();
 TestTrue(TEXT("Broken new branches cannot skip prerequisites or shard gates"),Q->HeroRanks.Num()==Crew::RankSlots&&Q->HeroChoices.Num()==Crew::ChoiceSlots&&
  !Crew::Rank(Q,2)&&!Crew::Rank(Q,4)&&!Crew::Choice(Q,0)&&Crew::Rank(Q,1)==2&&Crew::Rank(Q,3)==1);
 const int Empty[]={0,0,0,0,0,0};
 for(int H:{Crew::Lyra,Crew::Beryl}){
  const int Selected[]={2,2,2};
  for(int Shards=0;Shards<=9;++Shards){
   const auto S=Crew::Snapshot(H,Empty,Selected,Shards);
   TestTrue(TEXT("Three independent choice gates"),S.Resource==(Shards>=3?2:0)&&S.Stance==(Shards>=6?2:0)&&S.Mode==(Shards>=9?2:0));
  }
 }
 return true;
}
#endif
