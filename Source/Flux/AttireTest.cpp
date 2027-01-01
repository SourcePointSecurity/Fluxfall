#include "Attire.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAttireLedger,"Flux.Armor.Shop",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAttireLedger::RunTest(const FString&)
{
 namespace A=FluxAttire;
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=408;P->Level=60;P->RepairArmor();
 auto& G=P->Attire;
 if(!TestTrue(TEXT("Empty legacy suit, 18 starter items"),G.Ready()&&G.Current.Worn==0&&G.Count()==18))return false;
 int Tested=0;
 for(int Id=0;Id<A::Count;++Id){
  int Balance=6000;
  const int Initial=G.Tier(Id);
  for(int Q=Initial+1;Q<A::Tiers;++Q){
   const int Cost=G.Price(Id,60),Old=Balance;
   if(Cost<=0||G.Purchase(Id,60,Cost+1,Balance)||Balance!=Old||
    (Q>0&&G.Purchase(Id,A::Gates[Q]-1,Cost,Balance))||!G.Purchase(Id,60,Cost,Balance)||
    Balance!=Old-Cost||G.Tier(Id)!=Q)
     return TestTrue(TEXT("Quote, gate, rarity upgrade and wallet"),false);
  }
  if(G.Price(Id,90)||G.Purchase(Id,90,0,Balance))return TestTrue(TEXT("Ceiling cannot be sold twice"),false);
  for(int S=0;S<A::Places;++S){
   if(G.Set(S,Id,1,0)!=A::Fits(S,Id)||G.Set(S,Id,1,1))return TestTrue(TEXT("Only the matching slot accepts a starter roll"),false);
   ++Tested;
  }
 }
 if(!TestEqual(TEXT("All 320 items in one profile"),G.Count(),A::Count))return false;
 G.Range();
 for(int N=0;N<A::Places;++N){
  const int Id=A::Item(N,N<A::Body?N%8:N-A::Body);
  int V=0;
  for(int I=0;I<6;++I)V=A::Change(V,(I/3+N)%3,1,A::Points);
  if(A::Spent(V)!=6||!G.Set(N,Id,N%A::Dyes,V)||G.At(N)!=Id)return TestTrue(TEXT("Fully fitted suit"),false);
 }
 if(!TestEqual(TEXT("Full body and ten fingers"),G.Current.Worn,24))return false;
 TArray<int32> Kit;G.Export(Kit);
 auto Bad=Kit;Bad[23]=Bad[22];
 if(G.Apply(Bad)||!G.Apply(Kit)||!G.Set(23,A::FirstRing,0,0)||G.At(14)!=-1||
   G.Current.Worn!=23||!G.Apply(Kit)||G.Current.Worn!=24)
  return TestTrue(TEXT("Move a band, reject duplicate, restore a valid set"),false);
 const auto Good=FLoadoutRules::Capture(*P,0);
 FString Error;
 if(!FLoadoutRules::Valid(Good)||!G.Set(11,-1,0,0)||FLoadoutRules::Same(Good,FLoadoutRules::Capture(*P,0))||
   !FLoadoutRules::Commit(*P,Good,Error)||G.Current.Worn!=24)return TestTrue(TEXT("Preset restores equipment"),false);
 TArray<uint8> Data;
 UGameplayStatics::SaveGameToMemory(P,Data);
 auto* Saved=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!Saved)return false;
 Saved->RepairArmor();
 TArray<int32> Copy;Saved->Attire.Export(Copy);
 if(Copy!=Kit||Saved->Attire.Stock!=G.Stock||Saved->Attire.Earned!=G.Earned)
  return TestTrue(TEXT("Item levels, tree, rings, dye, grade persist"),false);
 FFluxAttire Growth;
 Growth.Repair(0);Growth.Set(0,A::Item(0,0),0,0);
 int Awards=0,High=0;
 for(int Kill=1;Kill<=4000;++Kill){
  const bool Major=Kill%173==0;
  const auto Find=Growth.Award(4919,Kill,60,Major);
  if(Find.Id>=0){++Awards;High+=int(Find.Tier>=4);}
  if(Growth.Award(4919,Kill,60,true).Id>=0||Find.Tier>=A::Tiers||(Major&&Find.Tier<4))
   return TestTrue(TEXT("Unique payouts and boss floor"),false);
 }
 TestTrue(TEXT("Long play reaches rank 12, cap and all slots"),A::Level(Growth.Experience(0))==12&&
  A::Limit(Growth.Experience(0))==6&&Growth.Count()>=115&&High>=20);
 G.Worn[15]=G.Worn[14];G.Dye[2]=255;G.Stock[2]=250;G.Earned[1]=MAX_int32;G.Skills[4]=255;
 G.Repair(0);
 TestTrue(TEXT("Corrupt suit is repaired safely"),G.At(15)<0&&!G.Paint(2)&&G.Tier(2)<0&&G.Experience(1)==2700&&G.Code(4)==0);
 AddInfo(FString::Printf(TEXT("Armor shop %d slot combinations, %d drops, %d top tier"),Tested,Awards,High));
 return !HasAnyErrors();
}
#endif
