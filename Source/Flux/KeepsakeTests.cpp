#include "Bench.h"
#include "BenchGuide.h"
#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxKeepsakeTest,"Flux.Gunsmith.Charms",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxKeepsakeTest::RunTest(const FString&)
{
 namespace R=BenchRules;
 using namespace Keepsakes;
 auto* P=NewObject<UFluxSave>();
 auto& B=P->Bench;
 TestTrue(TEXT("Every slot starts with a ready lantern"),B.CharmsFound()==1&&B.Tier(R::Charm,Nightwick)==1&&B.Total()==20);
 TestTrue(TEXT("Training-free rare choice guard"),!B.Fit(*P,0,R::Set(0,R::Charm,Bell))&&!B.Fit(*P,0,0x9000000000000LL));
 const auto Lantern=R::Set(0x880000000011LL,R::Charm,Nightwick);
 TestTrue(TEXT("Thirteenth socket is free"),B.Fit(*P,0,Lantern)&&R::Spend(B.Get(0))==2&&R::Read(B.Get(0),R::Tint)==8);
 TestTrue(TEXT("Loadout sockets round trip"),B.Record(*P,0,2,Lantern)&&B.Pattern(0,2)==Lantern);
 TestTrue(TEXT("Starter pin grade limit"),B.Track(R::Charm,Nightwick)&&B.TrackLevel()==2&&B.Goal()==12);
 P->Kills=3;
 B.Claim(*P,4657,true);
 TestTrue(TEXT("Cannot jump tiers with a boss at level one"),B.Tier(R::Charm,Nightwick)==1&&!B.Tracker);
 TestTrue(TEXT("Switch pin to endgame bell"),B.Track(R::Charm,Bell)&&B.TrackLevel()==30);
 P->Level=29;
 for(int N=0;N<15;++N){P->Kills+=9;B.Claim(*P,798+N,false);}
 TestTrue(TEXT("Pin suspends during locked levels"),!B.Tracker&&!B.Tier(R::Charm,Bell)&&B.CharmsFound()>1);
 const int Spr=B.Spares;
 B.Spares=100000;
 TestTrue(TEXT("Craft locked until eligible"),!B.Craft(29,R::Charm,Bell)&&B.Spares==100000);
 B.Spares=Spr;
 P->Level=30;
 auto GoalDrop=B.Claim(*P,4487,true);
 TestTrue(TEXT("Pinned reward also gives a regular part"),GoalDrop.Found()&&GoalDrop.Charm==Bell&&GoalDrop.Tracked&&
  B.Tier(R::Charm,Bell)==4&&B.TrackedSlot()==R::Charm&&B.TrackedPart()==Bell&&B.Goal()==12);
 P->Kills+=9;B.Claim(*P,688,false);
 for(int Id=1;Id<=Count;++Id){
  auto& T=B.Charms[Id-1];T=0;B.Spares=10000;
  if(!TestFalse(TEXT("Lock step per charm"),B.Craft(Gate(Id)-1,R::Charm,Id)))return false;
  if(!TestTrue(TEXT("Unlock at the listed level"),B.Craft(Gate(Id),R::Charm,Id)&&B.Tier(R::Charm,Id)==Base(Id)))return false;
  int Remaining=10;
  while(B.Price(R::Charm,Id)&&Remaining-->0){
   const int Price=B.Price(R::Charm,Id),Money=B.Spares;
   if(!TestTrue(TEXT("Craft spends the displayed price"),B.Craft(30,R::Charm,Id)&&B.Spares==Money-Price))return false;
  }
  if(!TestTrue(TEXT("Astral cap enforced"),T==6&&!B.Price(R::Charm,Id)&&!B.Craft(1000,R::Charm,Id)&&!B.Track(R::Charm,Id)))return false;
 }
 for(int Level=1;Level<=30;Level++){
  FFluxBench Copy=B;P->Level=Level;
  Copy.Charms.Init(0,Count);Copy.Spares=0;Copy.Receipts=0;
  for(int N=1;N<=60;++N){
   P->Kills=3+(N-1)*9;
   const auto Reward=Copy.Claim(*P,7519,false);
   if(!TestTrue(TEXT("Extra charm every tenth receipt, earns only eligible items"),Reward.Found()&&
    (N%10?Reward.Charm==0:Valid(Reward.Charm)&&Gate(Reward.Charm)<=Level&&Reward.Rank<=R::GradeCap(Level))))return false;
  }
 }
 P->Level=30;
 B.Charms[Bell-1]=4;
 TestTrue(TEXT("Choose a tracked upgrade"),B.Track(R::Charm,Bell));
 B.Receipts=0;
 for(int N=0;N<Goal-1;++N){
  P->Kills+=9;
  auto Find=B.Claim(*P,4095+N,false);
  if(!Find.Found())return TestTrue(TEXT("Regular claims"),false);
  if(B.Tier(R::Charm,Bell)>4)break;
 }
 P->Kills+=9;B.Claim(*P,327,false);
 TestTrue(TEXT("Guaranteed within twelve eligible drops"),B.Tier(R::Charm,Bell)>4);
 B.Charms[Bell-1]=4;B.TrimTarget(false);
 if(B.TrackedSlot()==INDEX_NONE)B.Track(R::Charm,Bell);
 B.Tracker=8;
 for(int Role=0;Role<BenchGuide::Roles;++Role)
  TestTrue(TEXT("Advice preserves the chosen charm"),R::Read(BenchGuide::Suggest(*P,0,Role,Lantern),R::Charm)==Nightwick);
 TArray<uint8> Bytes;
 if(!TestTrue(TEXT("Save collection"),UGameplayStatics::SaveGameToMemory(P,Bytes)))return false;
 UFluxSave* Loaded=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!Loaded)return TestTrue(TEXT("Load collection"),false);
 auto& Q=Loaded->Bench;
 Q.Repair(*Loaded);
 TestTrue(TEXT("Preserve charms, plan and pin through load"),Q.Get(0)==Lantern&&Q.Pattern(0,2)==Lantern&&
  Q.Charms==B.Charms&&Q.Tracker==8&&Q.TrackedSlot()==R::Charm&&Q.TrackedPart()==Bell);
 Q.Charms[0]=255;Q.Charms[4]=255;Q.Tracked=R::Inventory+99;
 Q.Repair(*Loaded);
 TestTrue(TEXT("Scoped repair clears invalid data"),Q.Tracked<0&&Q.Get(0)==Lantern&&Q.Tier(R::Charm,Nightwick)==1&&Q.Tier(R::Charm,Redline)==0);
 Q.Range();
 TestTrue(TEXT("Range cannot earn permanent gear"),!Q.Track(R::Charm,Nightwick)&&!Q.Claim(*Loaded,123,true).Found()&&B.Charms[Bell-1]==4);
 for(int Id=1;Id<=Count;++Id)for(int G=1;G<=6;++G)for(int Mag=1;Mag<=128;++Mag){
  FCharge M;M.Bind(0,Id);
  for(int N=0;N<Threshold(Mag);++N){
   if(M.Release(0,Id,G,Mag,1,1))return TestTrue(TEXT("Cannot release early"),false);
   M.Land(0,Id,Mag,1);
  }
  if(M.Release(0,Id,G,Mag,0,1)||M.Release(1,Id,G,Mag,1,1)||!M.Release(0,Id,G,Mag,1,1)||
     !M.Live(0,Id,1)||M.Live(0,Id,1+Span(G))||M.Release(0,Id,G,Mag,1,2))return TestTrue(TEXT("Single-window reload"),false);
  M.Land(0,Id,Mag,1.1f);if(M.Hits)return TestTrue(TEXT("Cannot bank during a surge"),false);
  M.Bind(1,Id);if(M.Live(0,Id,1.2f)||M.Hits||M.Grade)return TestTrue(TEXT("Cannot transfer surge"),false);
 }
 return true;
}
#endif
