#include "Cultivar.h"
#include "Progress.h"
#include "Campaign.h"
#include "Kismet/GameplayStatics.h"

namespace CultivarAudit
{
 int Policy()
 {
  using namespace FluxRelic;
  if(Count!=15||Source(Amber)!=32||Core(32)!=Amber||Rule(Amber,1).Amount!=9)return 1;
  int Pairs=0;
  for(int I=1;I<=Count;++I){
   if(Core(Source(I))!=I||Page(Page(Page(I)))!=I||Page(Page(I),-1)!=I||
      Cultivar::Base(I)>I||I>=Cultivar::Base(I)+5)return 2;
   for(int J=1;J<=Count;++J){
    if(Cultivar::Compatible(I,J,1)||Cultivar::Compatible(I,J,7))return 3;
    if(I==J){if(Cultivar::Plan(I,6,J,6).Leaf)return 4;continue;}
    for(int Root=1;Root<=6;++Root)for(int RankLeaf=2;RankLeaf<=6;++RankLeaf){
     const auto A=Cultivar::Plan(I,Root,J,RankLeaf);
     if(A.Root!=I||A.Leaf!=J||A.Lock<9.5f||A.Lock>16||A.Amount<=0)return 5;
     if(Root>1&&A.Lock>=Cultivar::Plan(I,Root-1,J,RankLeaf).Lock)return 6;
     if(RankLeaf>2&&A.Amount<=Cultivar::Plan(I,Root,J,RankLeaf-1).Amount)return 7;
     Cultivar::FState S;
     if(!S.Queue(A,0)||S.Queue(A,0)||S.Consume(I,J,0).Leaf!=J||S.Consume(I,J,0).Leaf)return 8;
     S.Change();if(S.Queue(A,A.Lock-.001f)||!S.Queue(A,A.Lock))return 9;
     S.Change();if(S.Consume(I,J,A.Lock).Leaf)return 10;
     if(!S.Queue(A,S.Next)||S.Consume(I,J,S.Next+2).Leaf)return 11;
     const int Max=Cultivar::PerMinute(A);
     if(Max>7||Max<4||(Max-1)*A.Lock>=60||Max*A.Lock<60)return 12;
     ++Pairs;
    }
   }
  }
  if(Pairs!=6300)return 13;
  if(!Cultivar::Within(300,150,true)||Cultivar::Within(301,0,true)||Cultivar::Within(15,180,true)||Cultivar::Within(0,0,false))return 14;
  for(int Hz:{15,24,30,60,90,120,144,240}){
   Cultivar::FState S;S.Plant(1,15,0);
   int Calls=0;
   for(int I=0;I<Hz*4;++I){
    const float T=float(I)/Hz;
    if(S.Bloom(T,true)==1){if(T<Cultivar::Delay||T>Cultivar::Delay+1.01f/Hz)return 15;++Calls;}
   }
   if(Calls!=1)return 16;
   S.Plant(2,18,5);if(S.Bloom(7,false)!=-2||S.Bloom(8,true))return 17;
   S.Plant(1,10,9);S.Change();if(S.Bloom(12,true))return 18;
   S.HealUntil=17;S.Feed=8;if(S.Drink(16)!=8||S.Drink(16))return 19;
  }
  for(float T:{-.01f,0.f,.2f,.35f,.4f,12.f})if(Cultivar::Reduce(T,3)>T||Cultivar::Reduce(T,3)<(T<.35f?T:.35f))return 20;
  return 0;
 }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCultivarGrafts,"Flux.Rootwake.Cultivar.Grafts",
 EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FCultivarGrafts::RunTest(const FString& Parameters)
{
 if(!TestEqual(TEXT("Every pairing, rank and cooldown"),CultivarAudit::Policy(),0))return false;
 for(int Seed=1;Seed<=128;++Seed)for(int W=1;W<=240;++W){
  if(FluxRun::CarillonEncounter(Seed,W)>=32||FluxRun::DriftEncounter(Seed,W)>=31)return false;
  if(FluxRun::Encounter(Seed,W)==32&&FCString::Strcmp(FluxRun::Name(32),TEXT("BRAMBLEHEART")))return false;
 }
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCultivarSave,"Flux.Rootwake.Cultivar.Save",
 EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FCultivarSave::RunTest(const FString& Parameters)
{
 auto* P=NewObject<UFluxSave>();P->CampaignSeed=757;P->Wave=40;P->CarillonRosterWave=P->CacheWave=40;
 P->BossKills=6;P->RelicVersion=1;P->Relic=14;P->RelicChosen=true;
 P->RelicStock.Init(0,15);P->RelicStock[14]=12;P->RelicFocus=14;P->RelicMeter=3;
 P->RepairRelics();
 if(!TestTrue(TEXT("Legacy collection grows in place"),P->RelicStock.Num()==16&&P->RelicRank(14)==5&&!P->RelicRank(15)&&
  P->Relic==14&&P->Scion==0&&P->RootwakeRosterWave==0&&!P->ScionFit(15)))return false;
 auto Old=FLoadoutRules::Capture(*P,0);Old.Scion=INDEX_NONE;
 const auto Drop=P->ClaimRelic(32,true,false);
 if(!TestTrue(TEXT("New boss plus directed legacy relic"),Drop.Primary==15&&Drop.SourceCount==2&&Drop.BonusId==14&&
   P->RelicRank(15)==2&&P->ScionFit(15)&&!P->ScionFit(14)&&!P->ClaimRelic(32,true,false).Accepted()))return false;
 P->RootwakeRosterWave=40;P->Presets[1]=FLoadoutRules::Capture(*P,1);
 TArray<uint8> Bytes;
 if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return false;
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!Q)return false;
 Q->RepairRelics();FString Why;
 if(!TestTrue(TEXT("Equipped graft, rank, loadout and duplicate guard survive memory roundtrip"),Q->Scion==15&&Q->Relic==14&&
    Q->Presets[1].Scion==15&&Q->RootwakeRosterWave==40&&Q->RelicStock==P->RelicStock&&!Q->ClaimRelic(32,true,false).Accepted()))return false;
 if(!FLoadoutRules::Commit(*Q,Old,Why)||Q->Scion!=15)return false;
 auto Bad=Old;Bad.Scion=7;Bad.Spec=1;
 if(FLoadoutRules::Commit(*Q,Bad,Why)||Q->Scion!=15||Q->Spec==1||Why.IsEmpty())return false;
 if(!Q->FitRelic(15)||Q->Scion||!FLoadoutRules::Commit(*Q,Q->Presets[1],Why)||Q->Scion!=15||Q->Relic!=14)return false;
 Q->Scion=14;Q->RepairRelics();if(Q->Scion)return false;
 Q->Scion=999;Q->RepairRelics();if(Q->Scion)return false;
 Q->Wave=41;return TestTrue(TEXT("No practice rewards"),!Q->ClaimRelic(32,true,true).Accepted()&&Q->RelicWave==40&&Q->RelicStock==P->RelicStock);
}
#endif
