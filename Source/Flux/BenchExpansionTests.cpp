#include "BenchTiming.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
#include "BenchCard.h"
#include "Progress.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBenchExpansionTest,"Flux.Gunsmith.ExpandedHardware",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBenchExpansionTest::RunTest(const FString&)
{
 using namespace BenchRules;
 auto RoundTrip=[](UFluxSave* Source)->UFluxSave*{
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(Source,Bytes))return nullptr;
  auto* Loaded=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(Loaded)Loaded->Bench.Repair(*Loaded);
  return Loaded;
 };
 auto* Old=NewObject<UFluxSave>();
 // Exact old shape. In particular target 87 was the last charm, not the
 // newly appended trigger at collection index 87.
 Old->Bench.Collection.Init(3,OldCount);
 Old->Bench.Tracked=87;Old->Bench.Tracker=5;
 Old->Bench.Charms[7]=4;
 Old->Bench.Spares=661;
 Old->GunXP[0]=1800;
 constexpr int64 Original=0x8871111111111LL;
 Old->Bench.Assembled[0]=Original;
 Old->Bench.Drawings[0]=Original+1;
 Old->Bench.Drawings[1]=0xA11LL+1;
 Old->Bench.Drawings[2]=Set(Original,ThrowLever,2)+1;
 auto* P=RoundTrip(Old);
 if(!P)return TestTrue(TEXT("Deserialize prior profile"),false);
 auto& B=P->Bench;
 TestTrue(TEXT("Migration preserves collection, points, cosmetics and original numerical code"),
  B.Collection.Num()==Inventory&&B.Total()==OldCount&&B.Tier(Core,8)==3&&!B.Tier(TriggerGroup,1)&&
  B.Spares==661&&B.Get(0)==Original&&B.Pattern(0,0)==Original&&B.Part(0,Reticle)==7&&B.Part(0,Tint)==8&&B.Part(0,Charm)==8);
 TestTrue(TEXT("Invalid and over-budget pages removed in isolation"),B.Pattern(0,1)<0&&B.Pattern(0,2)<0);
 TestTrue(TEXT("Old pin maps to charm"),B.TrackedSlot()==Charm&&B.TrackedPart()==8&&B.Tracker==5);
 const auto First=B;
 B.Repair(*P);
 TestTrue(TEXT("Repeat normalization does not grant, mutate or lose items"),
  B.Tracked==First.Tracked&&B.Tracker==First.Tracker&&B.Collection==First.Collection&&B.Drawings==First.Drawings&&
  B.Assembled==First.Assembled&&B.Charms==First.Charms&&B.Spares==First.Spares);
 TestTrue(TEXT("New trigger pin is distinct"),B.Track(TriggerGroup,8)&&B.Tracked==95&&B.TrackedSlot()==TriggerGroup&&!B.Tracker);
 P->Level=23;
 B.Claim(*P,590,true);
 TestTrue(TEXT("Cannot promise high-level part too early"),!B.Tier(TriggerGroup,8)&&B.Tracked==95);
 P->Level=30;
 auto Drop=B.Claim(*P,591,true);
 TestTrue(TEXT("New trigger pin awards the indexed part"),Drop.Tracked&&Drop.Index==87&&B.Tier(TriggerGroup,8)>=5);
 const int XP[]={1979,1980,4079,4080};
 const int Expected[]={10,11,11,12};
 for(int K=0;K<4;++K){
  P->GunXP[0]=XP[K];
  TestEqual(TEXT("MK12 and MK18 unlocks"),B.Capacity(*P,0),Expected[K]);
 }
 B.Collection.Init(Tiers,Inventory);
 int64 ExtendedDesign=0;
 for(int S=Legacy;S<Functional;++S)ExtendedDesign=Set(ExtendedDesign,S,4);
 ExtendedDesign=Set(Set(Set(ExtendedDesign,Charm,8),Reticle,6),Tint,5);
 const auto FullDesign=Set(ExtendedDesign,Optic,7);
 TestTrue(TEXT("Distinct builds with same sights and accessories"),Spend(ExtendedDesign)==10&&Spend(FullDesign)==12&&
  Shape(FullDesign)&&FullDesign>=Extension);
 for(int G=0;G<P->GunCount();++G){
  P->Owned.AddUnique(G);P->GunXP[G]=4080;
  if(!B.Fit(*P,G,FullDesign)||B.Fit(*P,G,Set(FullDesign,Muzzle,1))||B.Get(G)!=FullDesign||
     !B.Record(*P,G,0,Original)||!B.Record(*P,G,1,ExtendedDesign)||!B.Record(*P,G,2,FullDesign))
   return TestTrue(*FString::Printf(TEXT("Mixed socket archive, gun %d"),G),false);
 }
 const auto Kit=FLoadoutRules::Capture(*P,1);
 TestTrue(TEXT("Per-gun loadout keeps extended code"),Kit.BenchCode==FullDesign&&FLoadoutRules::Valid(Kit));
 B.Collection[Index(ThrowLever,8)]=0;
 TestTrue(TEXT("Last pin legal"),B.Track(ThrowLever,8)&&B.Tracked==127);
 auto* Copy=RoundTrip(P);
 if(!Copy)return TestTrue(TEXT("Extended archive readable"),false);
 const auto& Bank=Copy->Bench;
 TestTrue(TEXT("All guns and all three designs saved"),Bank.Assembled==B.Assembled&&Bank.Drawings==B.Drawings&&
    Bank.Collection==B.Collection&&Bank.TrackedSlot()==ThrowLever&&Bank.TrackedPart()==8);
 TestTrue(TEXT("Refuse noncanonical and unsafe codes"),!Shape(Extension)&&!Shape(Extension+Places.At[Sockets])&&
    !Shape(MAX_int64)&&!Shape(MIN_int64)&&!Shape(0xF3LL));
 int64 Back=0;
 TestTrue(TEXT("New card readable and exact"),FluxFitting::ReadCard(FluxFitting::Write(FullDesign),Back)&&Back==FullDesign&&
   FluxFitting::Match(*Copy,0,Back).Code==Back);
 return true;
}
#endif
