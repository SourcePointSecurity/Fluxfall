#include "Field.h"
#include "Lightkeeper.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSignalLedger,"Flux.Beacon.Ledger",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSignalLedger::RunTest(const FString&)
{
 using namespace BeaconBook;
 auto Cycle=[](UFluxSave* Source)->UFluxSave*{
  TArray<uint8> Data;
  if(!UGameplayStatics::SaveGameToMemory(Source,Data))return nullptr;
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(Copy)Copy->Normalize();
  return Copy;
 };
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;P->Wave=5;P->JourneyId=1;P->TrekPaid=1;
 P->TrekLane=P->TrekHall=P->TrekSeals=0;P->Normalize();
 FTicket T;
 FReceipt R;
 TestFalse(TEXT("Veteran requires a clear"),Reserve(*P,1,1,T));
 for(int Journey:{0,2}){
  P->JourneyId=Journey;
  TestFalse(TEXT("Other journeys cannot reserve"),Reserve(*P,0,0,T));
 }
 P->JourneyId=1;P->Wave=1;
 TestFalse(TEXT("Opening keep is for learning"),Reserve(*P,0,0,T));
 P->Wave=5;
 const int Sector=P->Wave,Hall=P->TrekHall,Prior=P->TrekPaid;
 for(int I=0;I<3;++I){
  int Gun=Id(I);
  if(I==1){
   P->Owned.AddUnique(Gun);
   P->GunXP[Gun]=12718;P->Rolls[Gun].Quality=11;
   P->Rolls[Gun].Favorite=true;P->Rolls[Gun].TemperHits=260;
   P->Rolls[Gun].Primary=2;P->Rolls[Gun].Secondary=3;
   P->Rolls[Gun].FirstValue=8;P->Rolls[Gun].SecondValue=9;
  }
  if(!TestTrue(TEXT("Reserve at unsigned junction"),Reserve(*P,I,I==1?1:0,T)))return false;
  const int Initial=P->GunXP[Gun];
  FTicket Other;
  TestFalse(TEXT("Frame locked only during the attempt"),Reserve(*P,(I+1)%3,0,Other));
  for(int Deck=0;Deck<3;++Deck){
   TestFalse(TEXT("No early payment"),FLightkeeper::Pay(*P,T,R));
   TestFalse(TEXT("Future floor unavailable"),Collect(*P,T,Deck+1));
   if(I==2||Deck==0){
    TestTrue(TEXT("One chart at a time"),Collect(*P,T,Deck));
    TestFalse(TEXT("No duplicated chart"),Collect(*P,T,Deck));
   }
   const FTicket Old=T;
   TestTrue(TEXT("One checkpoint"),Advance(*P,T));
   TestFalse(TEXT("Old ticket cannot write"),Old.Match(*P));
   P=Cycle(P);
   if(!TestTrue(TEXT("Resume after serialization"),P&&T.Match(*P)&&P->BeaconStep==Deck+1))return false;
  }
  TestFalse(TEXT("Fourth advance would skip keeper"),Advance(*P,T));
  auto Bad=T;Bad.Epoch=Next(Bad.Epoch);
  TestFalse(TEXT("Reject stale ticket"),FLightkeeper::Pay(*P,Bad,R));
  P->PeakAt=1;
  TestFalse(TEXT("Exclusive summit lock"),FLightkeeper::Pay(*P,T,R));
  P->PeakAt=0;
  if(!TestTrue(TEXT("Successful single payment"),FLightkeeper::Pay(*P,T,R)))return false;
  TestFalse(TEXT("Defeat cannot pay twice"),FLightkeeper::Pay(*P,T,R));
  TestTrue(TEXT("Ledger, growth and ownership"),Has(*P,I)&&Worn(*P,Gun)&&P->GunXP[Gun]==Initial+R.WeaponXP&&R.NewFrame&&R.Owned==(I==1));
  TestEqual(TEXT("Three charts or Veteran"),Mastered(*P,I),I!=0);
  TestEqual(TEXT("Only the advertised minimum"),P->Rarity(Gun),I?11:7);
  if(I==1)TestTrue(TEXT("Preserved rolls"),P->Rolls[Gun].Favorite&&P->Rolls[Gun].TemperHits==260&&
     P->Rolls[Gun].Primary==2&&P->Rolls[Gun].Secondary==3&&P->Rolls[Gun].FirstValue>=8);
  P=Cycle(P);
  if(!TestTrue(TEXT("Retain frame without spending keep"),P&&Worn(*P,Gun)&&!ValidTrip(*P)&&P->Wave==Sector&&P->TrekHall==Hall&&P->TrekPaid==Prior))return false;
 }
 // Fitting a mechanism never re-rolls an item. Carry all inventory and
 // roll fields through two real save-game passes, including a stock preview.
 for(int Frame=0;Frame<Models;++Frame)
 {
  const int Gun=Id(Frame);
  const int FlagMask=P->BeaconActive;
  const FFluxRoll Roll=P->Rolls[Gun];
  const int XP=P->GunXP[Gun],Level=P->GunLevel(Gun);
  const auto Bag=P->Owned;
  const auto Paint=P->Skins;
  for(int Change=0;Change!=2;++Change)
  {
   P->BeaconActive^=Flag(Frame);
   P=Cycle(P);
   if(!TestTrue(TEXT("Frame toggle survives reload"),P&&P->BeaconActive==(Change?FlagMask:FlagMask^Flag(Frame))&&
      Worn(*P,Gun)==bool(Change)&&P->Owned==Bag&&P->Skins==Paint&&P->GunXP.IsValidIndex(Gun)&&P->GunXP[Gun]==XP&&
      P->GunLevel(Gun)==Level&&P->Rolls.IsValidIndex(Gun)&&
      FFluxRoll::StaticStruct()->CompareScriptStruct(&Roll,&P->Rolls[Gun],0)))return false;
  }
 }
 P->BeaconActive&=~1;
 for(int Visit=2;Visit<=6;++Visit){
  if(!TestTrue(TEXT("Repeat"),Reserve(*P,0,0,T)))return false;
  for(int Step=0;Step<3;++Step)Advance(*P,T);
  TestTrue(TEXT("Repeat grants the promised tier"),FLightkeeper::Pay(*P,T,R)&&R.Visit==Visit&&P->Rarity(415)==StepFloor(Visit,false)&&R.Owned);
  TestFalse(TEXT("Never force re-fit"),Worn(*P,415));
 }
 TestTrue(TEXT("Veteran repeat and downgrade"),Reserve(*P,0,1,T)&&Advance(*P,T));
 const auto Before=T;
 if(!TestTrue(TEXT("Keep checkpoint"),Reserve(*P,0,0,T)&&T.Stage==1&&T.Risk==0&&!Before.Match(*P)))return false;
 TestFalse(TEXT("No mid-run upgrade"),Reserve(*P,0,1,T));
 P->GunXP[415]=MAX_int32-1;P->Alloy=MAX_int32;
 TestTrue(TEXT("Saturated counters"),Advance(*P,T)&&Advance(*P,T)&&FLightkeeper::Pay(*P,T,R)&&P->GunXP[415]==MAX_int32&&R.WeaponXP==1&&R.Alloy==0);
 P->BeaconPick=2;P->BeaconStep=0;P->BeaconSecrets=4;
 P->Owned.Remove(431);P=Cycle(P);
 TestTrue(TEXT("Repair inconsistent history"),P&&!ValidTrip(*P)&&!Has(*P,1)&&!(P->BeaconMastered&2)&&!Worn(*P,431));
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSignalReceiver,"Flux.Beacon.Receiver",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSignalReceiver::RunTest(const FString&)
{
 using namespace SignalRiddle;
 int Clears=0;
 for(int Hz:{20,30,60,120,144,240})for(int Floor=0;Floor<3;++Floor)for(int Form=0;Form<3;++Form)
 for(int Seed:{1,757,39892,MAX_int32})for(bool Hard:{false,true}){
  FReceiver Q;Q.Tune(Floor,Seed,17,Form,Hard);
  int Ticks=0;
  for(int I=0;I<Q.Size;++I){
   while(!Q.Listening()&&Ticks++<Hz*41)Q.Tick(1.f/Hz);
   if(Q.Fire((Q.Target()+1)%3)!=EReply::Different||Q.Cursor!=I)return false;
   if(Q.Fire(Q.Target())!=EReply::Ignore)return false;
   while(!Q.Listening()&&Ticks++<Hz*41)Q.Tick(1.f/Hz);
   if(Q.Fire(Q.Target())!=(I==Q.Size-1?EReply::Solved:EReply::Note))return false;
   if(Q.Fire(Q.Target())!=EReply::Ignore||Q.Cursor!=I+1)return false;
  }
  if(Q.Live()||Q.Cursor!=Beats(Floor,Hard))return false;
  ++Clears;
 }
 TestEqual(TEXT("All timing cases"),Clears,432);
 TestTrue(TEXT("Aim radius and depth"),Acquire(53,42*42,3770)&&!Acquire(-22,0,3770)&&!Acquire(50,0,3770)&&!Acquire(600,43*43,3770));
 return true;
}
#endif
