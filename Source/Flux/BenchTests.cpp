#include "Bench.h"
#include "Progress.h"
#include "BenchDesk.h"
#include "BenchGuide.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBenchGuideTest,"Flux.Gunsmith.Advice",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBenchGuideTest::RunTest(const FString&)
{
 using namespace BenchRules;
 UFluxSave* P=NewObject<UFluxSave>();
 auto& B=P->Bench;
 const int64 Style=Set(Set(0,Tint,1),Reticle,8);
 TestTrue(TEXT("Guard selection range"),!B.Track(Tint,1)&&!B.Track(0,0)&&!B.Track(-1,1)&&!B.Track(0,9));
 TestTrue(TEXT("Track locked sight"),B.Track(Optic,8)&&B.TrackLevel()==24&&B.Tracked==Index(Optic,8));
 P->Kills=3;
 for(int N=0;N<6;++N){B.Claim(*P,81+N,true);P->Kills+=9;}
 TestTrue(TEXT("Cannot unlock early"),B.Tracker==0&&!B.Tier(Optic,8));
 P->Level=24;
 B.Claim(*P,81,false);
 TestTrue(TEXT("Eligible drops count once"),(B.Tier(Optic,8)&&!B.Tracker)||B.Tracker==1);
 const auto Old=B.Tier(Optic,8);
 TArray<uint8> Data;
 UGameplayStatics::SaveGameToMemory(P,Data);
 UFluxSave* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 if(!Q)return TestTrue(TEXT("Save tracked part"),false);
 Q->Bench.Repair(*Q);
 TestTrue(TEXT("Pity streak is local to this profile"),Q->Bench.Tracker==B.Tracker&&Q->Bench.Tracked==B.Tracked);
 for(int N=0;N<TrackGoal;++N){P->Kills+=9;B.Claim(*P,410+N,false);}
 TestTrue(TEXT("Watch list guarantee"),B.Tier(Optic,8)>Old||Old>=GradeCap(P->Level));
 P->Level=30;
 auto Prize=B.Claim(*P,375,true);
 TestTrue(TEXT("Boss tracks upgrade"),Prize.Tracked&&Prize.Index==Index(Optic,8)&&Prize.Higher());
 if(B.Tracked>=0)B.Claim(*P,327,true);
 TestTrue(TEXT("Max tier clears pin"),B.Tier(Optic,8)==Tiers&&!B.Tracker&&B.Tracked==INDEX_NONE&&!B.Track(Optic,8));
 B.Tracked=MAX_int32;B.Tracker=MIN_int32;B.Repair(*P);
 TestTrue(TEXT("Reject corrupt pin"),!B.Tracker&&B.Tracked==INDEX_NONE);
 TestTrue(TEXT("No fake guns"),!BenchGuide::Suggest(*P,P->GunCount(),0,Style)&&!BenchGuide::Suggest(*P,0,-1,Style));
 TSet<int64> Examples;
 P=NewObject<UFluxSave>();
 for(int Pass=0;Pass<2;++Pass){
  if(Pass)P->Bench.Range();
  for(int G=0;G<P->GunCount();++G){
   P->Owned.AddUnique(G);
   for(int Id=0;Id<BenchGuide::Roles;++Id){
    auto V=BenchGuide::Suggest(*P,G,Id,Style);
    if(!P->Bench.CanFit(*P,G,V)||Spend(V)<1||Read(V,Tint)!=1||Read(V,Reticle)!=8||P->Bench.Get(G)!=0)
     return TestTrue(*FString::Printf(TEXT("Legal advice gun=%d role=%d pass=%d"),G,Id,Pass),false);
    if(Pass&&G==0){
     Examples.Add(V);
     const unsigned Mask=P->Bench.Evaluate(V).Effects;
     if(Id==BenchGuide::Crew)TestTrue(TEXT("Bond build supports pet recovery"),Has(Mask,Summon));
     if(Id==BenchGuide::Knife)TestTrue(TEXT("Melee builds support the follow-up"),Has(Mask,Cut));
     if(Id==BenchGuide::Warden)TestTrue(TEXT("Boss build supports boss shots"),Has(Mask,Duel));
     if(Id==BenchGuide::Conduit)TestTrue(TEXT("Magic builds cool down spells"),Has(Mask,Surge));
    }
   }
  }
 }
 TestEqual(TEXT("Unique fully stocked builds"),Examples.Num(),int(BenchGuide::Roles));
 TestTrue(TEXT("Range refuses tracking"),!P->Bench.Track(Receiver,2));
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBenchTest,"Flux.Gunsmith.Sockets",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBenchTest::RunTest(const FString&)
{
 using namespace BenchRules;
 UFluxSave* P=NewObject<UFluxSave>();
 auto& Bank=P->Bench;
 TestEqual(TEXT("Two starter parts per original socket"),Bank.Total(),20);
 TestEqual(TEXT("First gun has two points"),Bank.Capacity(*P,0),2);
 TestTrue(TEXT("Stable shape"),Shape(0)&&Shape(0x814725148414LL)&&!Shape(0x19)&&!Shape(-1));
 TestTrue(TEXT("Free reticles with factory sights"),Bank.CanFit(*P,0,0x880000000000LL));
 TestFalse(TEXT("Unowned gun"),Bank.Fit(*P,2,0));
 TestFalse(TEXT("No invalid codes"),Bank.Fit(*P,0,-1));
 TestFalse(TEXT("No crafting through invalid parts"),Bank.Craft(1200,13,-9));
 TestFalse(TEXT("No undiscovered parts"),Bank.Fit(*P,0,4));
 TestTrue(TEXT("Pick any two starter parts"),Bank.Fit(*P,0,0x11));
 TestFalse(TEXT("Cannot exceed budget"),Bank.Fit(*P,0,0x111));
 TestEqual(TEXT("Failed edit preserved both parts"),Bank.Get(0),int64(0x11));
 TestTrue(TEXT("Independent per-gun sockets"),Bank.Get(1)==0&&Bank.Part(0,Muzzle)==1);
 TestTrue(TEXT("Record factory design"),Bank.Record(*P,0,0,0)&&Bank.Pattern(0,0)==0&&Bank.Pattern(0,1)==INDEX_NONE);
 const int BeforeMag=P->MagazineFor(0);
 TestTrue(TEXT("Extended magazine"),Bank.Fit(*P,0,Set(0,Magazine,2))&&P->MagazineFor(0)>BeforeMag);
 TestTrue(TEXT("Real tradeoff"),P->ReloadFor(0)>P->Gun(0).Reload);
 const int64 A=Bank.Get(0);
 for(int I=0;I<Plans;++I)TestTrue(TEXT("Record one of three designs"),Bank.Record(*P,0,I,A)&&Bank.Pattern(0,I)==A);
 TestFalse(TEXT("No fourth design"),Bank.Record(*P,0,3,A));
 TestFalse(TEXT("Not a slot"),Bank.Record(*P,0,-1,A));
 const auto Load=FLoadoutRules::Capture(*P,1);
 auto Fake=Load;Fake.BenchCode=0xFF;
 TestTrue(TEXT("Loadout captures correct fit"),Load.BenchCode==A&&FLoadoutRules::Valid(Load)&&!FLoadoutRules::Valid(Fake));
 P->Kills=3;
 FFluxBench Clone=Bank;
 auto First=Bank.Claim(*P,4831,false);
 auto Replay=Clone.Claim(*P,4831,false);
 TestTrue(TEXT("Replay-stable part claims"),First.Found()&&Replay.Index==First.Index&&Bank.Spares>0&&Bank.Collection==Clone.Collection);
 P->Kills=4;TestFalse(TEXT("No extra kill prize"),Bank.Claim(*P,42,false).Found());
 P->Level=1200;
 for(int K=0;K<Inventory;++K){
  ++P->Kills;
  const auto Reward=Bank.Claim(*P,765,true);
  if(Reward.Tier<5||Reward.Tier>6)return TestTrue(TEXT("Top bosses yield high grade parts"),false);
 }
 TestEqual(TEXT("Missing pieces favored"),Bank.Total(),Inventory);
 Bank.Collection[Index(Receiver,8)]=0;
 Bank.Spares=2304;
 const int Debit=Bank.Price(Receiver,8);
 TestFalse(TEXT("Level cannot be bypassed with springs"),Bank.Craft(23,Receiver,8));
 TestTrue(TEXT("Buy missing part"),Bank.Craft(24,Receiver,8)&&Bank.Tier(Receiver,8)==4&&Bank.Spares==2304-Debit);
 TestTrue(TEXT("Upgrade to legend"),Bank.Craft(24,Receiver,8)&&Bank.Tier(Receiver,8)==5);
 TestFalse(TEXT("Astral gate"),Bank.Craft(29,Receiver,8));
 TestTrue(TEXT("Astral upgrade"),Bank.Craft(30,Receiver,8)&&!Bank.Craft(200,Receiver,8));
 for(int I=0;I<Inventory;++I){
  const auto& Part=Guide[I/Items][I%Items];
  FStats Low,High;
  Low.Add(Part,1);High.Add(Part,Tiers);
  if(!(Part.Cost>=1&&Part.Cost<=3&&Low.Points[Part.Gain]>0&&High.Points[Part.Gain]>Low.Points[Part.Gain]&&
    Low.Points[Part.Lose]<0&&High.Points[Part.Lose]==Low.Points[Part.Lose]))
   return TestTrue(*FString::Printf(TEXT("Meaningful higher grade at index %d"),I),false);
 }
 for(int Gun=0;Gun<P->GunCount();++Gun){
  P->Owned.AddUnique(Gun);P->GunXP[Gun]=1800;
  for(int S=0;S<Sockets;++S)for(int I=0;I<=Items;++I){
   const auto Code=Set(0,S,I);
   if(!Bank.Fit(*P,Gun,Code)||Bank.Part(Gun,S)!=I||P->DamageFor(Gun)<=0||P->MagazineFor(Gun)<1||
      P->ReloadFor(Gun)<=0||P->IntervalFor(Gun)<=0||P->SpreadFor(Gun)<0||!FMath::IsFinite(P->DPSFor(Gun)))
    return TestTrue(*FString::Printf(TEXT("Invalid gun %d slot %d part %d"),Gun,S,I),false);
  }
  if(!Bank.Fit(*P,Gun,0x881111111111LL)||!Bank.Record(*P,Gun,2,0x881111111111LL))
   return TestTrue(TEXT("A full ten-point kit on every family"),false);
 }
 TArray<uint8> Bytes;
 if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return TestTrue(TEXT("Write bench archive"),false);
 auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!Q)return TestTrue(TEXT("Read bench archive"),false);
 Q->Normalize();auto& Loaded=Q->Bench;
 TestTrue(TEXT("All guns, parts and designs survive a save"),Loaded.Collection==Bank.Collection&&Loaded.Assembled==Bank.Assembled&&Loaded.Drawings==Bank.Drawings&&Loaded.Spares==Bank.Spares);
 Loaded.Collection[0]=255;Loaded.Drawings[0]=MIN_int64;Loaded.Assembled[1]=-1;Loaded.Spares=-3;
 Q->Normalize();
 TestTrue(TEXT("Repair corrupt slots only"),Loaded.Get(1)==0&&Loaded.Pattern(0,0)==-1&&Loaded.Tier(0,1)==1&&Loaded.Spares==0&&Loaded.Get(2)==Bank.Get(2));
 auto* Trial=DuplicateObject<UFluxSave>(P,GetTransientPackage());
 Trial->Bench.Range();Trial->Bench.Fit(*Trial,0,0);
 TestTrue(TEXT("No loan leakage"),Bank.Get(0)!=0&&!Bank.Loan&&Trial->Bench.Total()==120&&Trial->Bench.Capacity(*Trial,0)==12);
 return true;
}
#endif
