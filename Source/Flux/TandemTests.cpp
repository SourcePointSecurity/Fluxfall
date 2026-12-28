#include "Summit.h"
#include "SummitPlan.h"
#include "Progress.h"
#include "TandemFlight.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTeamDrive,"Flux.Tandem.Stages",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxTeamDrive::RunTest(const FString&)
{
 using namespace TandemRun;
 auto RoundTrip=[](UFluxSave* S){
  TArray<uint8> Data;
  if(!UGameplayStatics::SaveGameToMemory(S,Data))return static_cast<UFluxSave*>(nullptr);
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(Copy)Copy->Normalize();
  return Copy;
 };
 // Each link outlives the optional gold timer. An unattended player may
 // still finish by listening for the next chime, including after an hour.
 TandemRun::FRelay Late;
 Late.Begin(0,2,757,0);
 for(int Band=0;Band<3;++Band){
  if(!TestTrue(TEXT("Start next chime"),Late.Step(Band,{},.1f)==TandemRun::EEvent::Move&&
    Late.Clock==0&&Late.ChimeTime==0))return false;
  for(int Frame=0;Frame<74000;++Frame)Late.Step(Band,{},.05f);
  if(!TestTrue(TEXT("Over an hour elapsed without a free link"),Late.Clock>=3600.f&&
    Late.Remaining()<0&&Late.Links==Band&&Late.Gold==0))return false;
  const float FrozenPulse=Late.Pulse();
  Late.Step(Band,{Late.Target(),-1,true},0.f);
  TestTrue(TEXT("Paused input cannot move a chime"),Late.Pulse()==FrozenPulse&&Late.Hold==0);
  bool Heard=false,Quiet=false;
  for(int Sample=0;Sample<65;++Sample){
   Late.Step(Band,{Late.Target(),-1,false},.05f);
   Heard|=Late.Ring();Quiet|=!Late.Ring();
  }
  if(!TestTrue(TEXT("Open and closed windows still rotate after timeout"),Heard&&Quiet&&Late.Links==Band))return false;
  for(int Sample=0;Sample<65&&Late.Links==Band;++Sample)
   Late.Step(Band,{Late.Target(),-1,true},.05f);
  if(!TestTrue(TEXT("Late chime gives a normal link only"),Late.Links==Band+1&&Late.Gold==0))return false;
 }
 TestTrue(TEXT("No time limit on boss completion"),Late.Won()&&Late.Allow(100,100,100)==100);
 TestTrue(TEXT("Sixth win starts the guarantee"),TandemRun::Floor(4,0,0)==10&&
   TandemRun::Floor(5,0,0)==11&&TandemRun::Floor(6,0,0)==11);

 for(int Z=0;Z<3;Z++){
  const int Gun=Z==0?1:Z==1?2:0;
  auto* P=NewObject<UFluxSave>();
  P->CampaignSeed=757;P->Level=120;P->JourneyId=1;P->Wave=37;
  P->Normalize();
  if(!TestFalse(TEXT("First win still requires standard Summit"),Book(*P,Z,0,Gun,true)))return false;
  P->PeakWins[Z]=3;
  for(int Pass=0;Pass<7;++Pass){
   const int T=Pass==6?2:Pass%2;
   if(!TestTrue(TEXT("Enlist partners"),Book(*P,Z,T,Gun,true)&&Enlisted(*P)))return false;
   const auto Contract=SummitRules::Read(*P);
   P=RoundTrip(P);
   if(!TestTrue(TEXT("Team and target survive memory restore"),P&&Enlisted(*P)&&Contract.Match(*P)))return false;
   SummitRules::FPrize Prize;
   TestFalse(TEXT("No base award instead of the team award"),FSummit::Settle(*P,Contract,3,Prize));
   TestFalse(TEXT("No partial team award"),FSummit::Settle(*P,Contract,2,Prize,2));
   TestFalse(TEXT("No fabricated gold count"),FSummit::Settle(*P,Contract,3,Prize,4));
   const int Before=P->Alloy;
   const int Prior=P->Rarity(Gun);
   if(!TestTrue(TEXT("Single transaction"),FSummit::Settle(*P,Contract,3,Prize,Pass==6?3:0)))return false;
   TestTrue(TEXT("Floor, no downgrade and exact payout"),Prize.Floor==(Pass>=5?11:10)&&
    P->Alloy-Before==Prize.Metal&&P->Rarity(Gun)>=FMath::Max(Prize.Floor,Prior)&&P->Owned.Contains(Gun));
   TestFalse(TEXT("Stale receipt rejected"),FSummit::Settle(*P,Contract,3,Prize,3));
   P=RoundTrip(P);
   if(!TestTrue(TEXT("Wins persist in matching journey"),P&&P->Wave==37&&P->PeakWins[Z]==4+Pass&&
    Clears(*P,Z)==Pass+1&&!P->Tandem.Sector&&!P->PeakAt))return false;
  }
  TestEqual(TEXT("Perfected marking"),Best(*P,Z),12);
  if(!TestTrue(TEXT("Subsequent regular entry"),Book(*P,Z,0,Gun,false)&&!Enlisted(*P)))return false;
  const auto Entry=SummitRules::Read(*P);
  SummitRules::FPrize Normal;
  TestTrue(TEXT("Solo payment remains solo"),FSummit::Settle(*P,Entry,0,Normal)&&Clears(*P,Z)==7&&Normal.Floor<10);
  // Older profiles may have summit history and no team fields at all.
  P->Tandem.Won.Reset();P->Tandem.Best.Reset();
  const int HistoricWins=P->PeakWins[Z];
  Repair(*P);
  TestTrue(TEXT("Absent team arrays preserve solo history"),P->PeakWins[Z]==HistoricWins&&
   P->Tandem.Won.Num()==3&&P->Tandem.Best.Num()==3&&!Clears(*P,Z)&&!Best(*P,Z));
  P->PeakWins[Z]=4;P->Tandem.Won[Z]=1;P->Tandem.Best[Z]=MAX_int32;
  P=RoundTrip(P);
  if(!TestTrue(TEXT("Corrupt score cannot create a trophy"),P&&P->Tandem.Best[Z]==0&&Clears(*P,Z)==1))return false;
  P->PeakWins[Z]=3;P->Tandem.Best[Z]=12;
  Repair(*P);
  TestTrue(TEXT("Apex was not unlocked before win three"),P->Tandem.Best[Z]==0&&Clears(*P,Z)==1);
  P->PeakWins[Z]=2;P->Tandem.Best[Z]=8;
  Repair(*P);
  TestTrue(TEXT("Rival can be first team clear"),Best(*P,Z)==8);
  P->PeakWins[Z]=4;P->Tandem.Best[Z]=12;
  P=RoundTrip(P);
  if(!TestTrue(TEXT("First legal perfect trophy survives serialization"),P&&Best(*P,Z)==12&&Clears(*P,Z)==1))return false;
  P->Tandem.Won[Z]=4;
  Repair(*P);
  TestTrue(TEXT("All wins cannot have been team wins"),P->Tandem.Won[Z]==0&&P->Tandem.Best[Z]==0);

  P->Tandem.Won[Z]=MAX_int32;P->Tandem.Best[Z]=-1;
  Repair(*P);
  TestTrue(TEXT("Invalid wins and best bounded"),!Clears(*P,Z)&&!Best(*P,Z));
  for(int K=0;K<3;++K)for(int Role=0;Role<2;Role++){
   const auto Pos=TandemFlight::Over(K,Role);
   const double Distance=FVector::Dist2D(FVector(Pos.X,Pos.Y,Pos.Z),SummitPlan::Seal(Z,K));
   TestTrue(TEXT("Keep both tools clear of relay vane"),Distance>=150.&&Distance<230.);
  }
 }
 return true;
}
#endif
