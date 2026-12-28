#include "Progress.h"
#include "RedoubtBank.h"
#include "WatchPace.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "CrewRules.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRedoubtCadenceTest,"Flux.Redoubt.Cadence",
 EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRedoubtCadenceTest::RunTest(const FString&)
{
 using namespace WatchPace;
 for(int Level:{1,2,16,34,82,160,900,2000,100000000})
 {
  float PreviousHP=0,PreviousHit=0;
  for(int Sector:{1,5,17,25,49,101,1001,1000000,100000000})
  {
   const float Bonus=FMath::Max(0,Sector-15);
   const float Scale=1+.088f*(Sector-1)+.055f*Bonus;
   const float Body=1500.f*Scale*(1+FMath::Min(4.f,.045f*Bonus));
   const float Pressure=1.032f+.05f*(Sector-1)+.078f*Bonus;
   const float Upper=1500.f*1.02f*(1+.035f*(Level-1));
   const float Health=Enemy(Level,1500,Body),Strike=Incoming(Level,Pressure);
   if(Health<PreviousHP||Strike<PreviousHit||Health>1.0001f*Upper||
      Strike*35>.3613f*(100.f+4.f*(Level-1))||Enemy(0,1500,Body)!=Body||Incoming(0,Pressure)!=Pressure)
       return TestTrue(TEXT("Monotone chamber pressure and campaign isolation"),false);
   if(Level==16&&Sector==5)
       TestTrue(TEXT("First defense keeps familiar damage"),Health==Body&&Strike==Pressure);
   PreviousHP=Health;PreviousHit=Strike;
  }
 }
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRedoubtBankTest,"Flux.Redoubt.Treasury",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxRedoubtBankTest::RunTest(const FString&)
{
 namespace RB=RedoubtBank;
 auto Cycle=[](UFluxSave* Source)->UFluxSave*{
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(Source,Bytes))return nullptr;
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(Copy)Copy->Normalize();
  return Copy;
 };
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=95311;P->JourneyId=1;P->Level=16;P->Wave=1;
 P->Alloy=48;P->GunXP[1]=777;
 // Emulate a profile lacking all four named tags on an in-memory copy.
 // Populate them first so this assertion cannot pass on an unmodified copy.
 P->RedoubtSerial=2;P->RedoubtThrough=59;
 P->RedoubtRun={1,2};P->RedoubtMedals={2,0,0,0,0,0};
 TArray<uint8> Legacy;
 if(!TestTrue(TEXT("Write tagged test fixture"),UGameplayStatics::SaveGameToMemory(P,Legacy)))return false;
 int Renamed=0;
 for(const char* Name:{"RedoubtSerial","RedoubtThrough","RedoubtRun","RedoubtMedals"}){
  const int N=FCStringAnsi::Strlen(Name)+1;
  for(int Offset=0;Offset+N<=Legacy.Num();++Offset)if(!FMemory::Memcmp(Legacy.GetData()+Offset,Name,N)){
   Legacy[Offset]='X';++Renamed;break;
  }
 }
 if(!TestEqual(TEXT("Omit the four ledger properties"),Renamed,4))return false;
 P=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Legacy));
 if(P)P->Normalize();
 if(!TestTrue(TEXT("An absent ledger starts empty without spending inventory"),
   P&&!RB::Held(*P)&&P->RedoubtMedals.Num()==6&&!P->RedoubtSerial&&P->GunXP[1]==777&&P->Alloy==48))return false;
 RB::FPass A,B;
 RB::FPrize Paid;
 TestFalse(TEXT("The first keep precedes Redoubt"),RB::Sign(*P,0,6,0,A));
 P->Wave=5;P->Normalize();
 for(int Mode:{0,2}){
  P->JourneyId=Mode;
  TestFalse(TEXT("No Campaign or Swarm bounty"),RB::Allowed(*P)||RB::Sign(*P,1,18,0,A));
 }
 P->JourneyId=1;
 P->Level=900;
 for(int Zone=0;Zone<3;++Zone){
  const int Exclusive=AuroraBook::Weapon(Zone);
  TestFalse(TEXT("No locked dungeon signatures"),RB::Eligible(*P,Exclusive)||RB::Sign(*P,Zone,18,Exclusive,A));
 }
 TestFalse(TEXT("No invalid duration, gun or site"),
   RB::Sign(*P,3,6,1,A)||RB::Sign(*P,0,12,1,A)||RB::Sign(*P,0,6,P->GunCount(),A));
 P->Level=16;
 // Launch each site in both contracts and reload after every winning wave.
 for(int Site=0;Site<3;++Site){
  for(int Length:{6,18}){
   P->Level=Length==6?16:900;
   const auto Offer=RB::Choices(*P,Site);
   for(int Id:Offer.Id)if(!TestTrue(TEXT("Visible target stays eligible"),RB::Eligible(*P,Id)))return false;
   const int Focus=Offer.Id[0];
   const int Base=RB::Wins(*P,Site),PriorLong=RB::LongWins(*P,Site);
   const int Wallet=P->Alloy;
   const auto Dry=RB::Forecast(*P,Site,Length,Focus,Length);
   if(!TestTrue(TEXT("Menu projection without a reservation"),Dry.Id==Focus&&Dry.Final&&Dry.Focused&&!RB::Held(*P)))return false;
   if(!TestTrue(TEXT("One signed contract"),RB::Sign(*P,Site,Length,Focus,A)&&!RB::Sign(*P,0,6,1,B)))return false;
   B=A;
   const auto BeforeBuy=P->RedoubtRun;
   TestTrue(TEXT("No second offer over a signed one"),RB::Forecast(*P,Site,Length,Focus,Length).Id<0);
   TestFalse(TEXT("Full core refuses a repair"),RB::Buy(*P,A,3));
   if(!TestTrue(TEXT("Install one defense"),RB::Buy(*P,A,Site)&&A.Rank[Site]==1&&A.Scrap==6))return false;
   TestFalse(TEXT("Stale receipt cannot install or complete"),RB::Buy(*P,B,Site)||RB::Bank(*P,B,100,true,Paid));
   if(Site==0){
    auto* Splice=Cycle(P);
    if(!Splice)return false;
    Splice->RedoubtRun=BeforeBuy;
    Splice=Cycle(Splice);
    if(!TestTrue(TEXT("An earlier wallet cannot reverse the debit"),Splice&&!RB::Held(*Splice)&&
       !RB::Buy(*Splice,B,Site)&&!RB::Bank(*Splice,B,100,true,Paid)))return false;
   }
   // The same weapon drops outside the job before its reward. Keep its identity.
   P->Owned.AddUnique(Focus);
   auto& R=P->Rolls[Focus];
   R.Primary=1;R.Secondary=4;R.FirstValue=12;R.SecondValue=7;R.Favorite=true;
   P=Cycle(P);
   if(!TestTrue(TEXT("Bought defense and signed goal survive"),P&&A.Matches(*P)))return false;
   // Win elsewhere, then return. The original contract remains unchanged.
   if(Site==0&&Length==18){
    P->TrekHall=Driftbound::Hall(P->Wave);P->TrekLane=Driftbound::Temper;P->TrekGun=P->Equipped;
    P=Cycle(P);
    if(!TestTrue(TEXT("An ordinary signed keep suspends this job"),
     P&&RB::Held(*P)&&!RB::Bank(*P,A,100,true,Paid)))return false;
    P->TrekHall=P->TrekLane=0;P->TrekGun=-1;
    P=Cycle(P);
    if(!TestTrue(TEXT("Unsigned junction resumes the same supplies"),P&&A.Matches(*P)))return false;
   }
   for(int W=1;W<=Length;++W){
    A=RB::Read(*P);
    const int Hero=(W+Site)%Crew::Count;
    P->Hero=Hero;P->Equipped=W%2;
    const auto BeforeWallet=P->RedoubtRun;
    const int64 BeforeCursor=P->RedoubtThrough;
    if(!TestTrue(TEXT("Exact checkpoint"),A.Wave==W&&A.Focus==Focus&&A.Rank[Site]==1))return false;
    const auto OfferNow=RB::Preview(*P,A);
    if(!TestTrue(TEXT("Next boss shown"),OfferNow.Wave==((W+5)/6)*6&&OfferNow.Id>=0))return false;
    if(W==2){
     if(!TestTrue(TEXT("Emergency repair"),A.Core==1&&RB::Buy(*P,A,3)&&A.Core==26))return false;
    }
    if(W==7||W==13){
     UFluxSave* Retired=Cycle(P);
     if(!TestTrue(TEXT("Retire while preserving boss gear"),Retired&&RB::CanEnd(A)&&RB::End(*Retired,A)&&
       !RB::Held(*Retired)&&Retired->GunXP==P->GunXP&&Retired->Owned==P->Owned&&Retired->Alloy==P->Alloy&&
       RB::Sign(*Retired,(Site+1)%3,6,0,B)&&!RB::Bank(*Retired,A,A.Core,false,Paid)))return false;
    }
    else TestFalse(TEXT("No reroll between bosses"),RB::End(*P,A));
    TestFalse(TEXT("A destroyed core cannot pay"),RB::Bank(*P,A,0,true,Paid));
    TestFalse(TEXT("A forged repair cannot pay"),RB::Bank(*P,A,A.Core+1,false,Paid));
    const int XP=P->GunXP[OfferNow.Id],Metal=P->Alloy,NextCore=W==1?1:A.Core;
    const bool Runner=(W%2)==0;
    if(!TestTrue(TEXT("Bank a live wave"),RB::Bank(*P,A,NextCore,Runner,Paid)))return false;
    TestTrue(TEXT("Exact working balance"),
     Paid.Wave==W&&Paid.Final==(W==Length)&&Paid.Core==NextCore&&Paid.Scrap==RB::Grant(W,W!=1,Runner));
    if(W%6==0){
     TestTrue(TEXT("Signed local or focus paid exactly as shown"),
      Paid.Id==OfferNow.Id&&P->Owned.Contains(Paid.Id)&&Paid.Grade==OfferNow.Grade&&
      Paid.First==OfferNow.First&&Paid.Second==OfferNow.Second&&
      P->GunXP[OfferNow.Id]==XP+OfferNow.XP&&P->Alloy==Metal+OfferNow.Alloy);
     const auto* Receipt=P->Findings.At(0);
     TestTrue(TEXT("The vault knows its source"),Receipt&&Receipt->Id==Paid.Id&&
       Receipt->Source==VaultTrail::ESource::Redoubt&&Receipt->XP==Paid.XP&&Receipt->Alloy==Paid.Alloy);
     if(W==Length)TestTrue(TEXT("A duplicate never changes the selected goal"),
       Paid.Id==Focus&&Paid.Focused&&Paid.Owned&&Paid.XP==(Length==6?300:720)&&
       (W!=18||Paid.Grade==11));
    }else TestTrue(TEXT("Ordinary wave has no hidden payout"),Paid.Id<0&&P->GunXP[OfferNow.Id]==XP&&P->Alloy==Metal);
    RB::FPrize Retry;
    TestFalse(TEXT("No second bank"),RB::Bank(*P,A,NextCore,Runner,Retry));
    P=Cycle(P);
    if(!TestTrue(TEXT("Resume cannot replay previous wave"),P&&!RB::Bank(*P,A,NextCore,Runner,Retry)))return false;
    TestTrue(TEXT("The checkpoint follows the profile across operators"),P->Hero==Hero&&P->Equipped==W%2);
    if(W==6&&Length==18){
     auto* Old=Cycle(P);if(!Old)return false;
     Old->RedoubtRun=BeforeWallet;Old->RedoubtThrough=BeforeCursor;
     Old=Cycle(Old);
     if(!TestTrue(TEXT("Restoring the old clock and wallet cannot double a boss"),
       Old&&!RB::Held(*Old)&&!RB::Bank(*Old,A,NextCore,Runner,Retry)&&
       Old->Alloy==P->Alloy&&Old->GunXP==P->GunXP))return false;
    }
    if(W<Length)TestTrue(TEXT("Resources retained"),RB::Read(*P).Scrap==A.Scrap+Paid.Scrap&&RB::Read(*P).Core==NextCore);
   }
   TestTrue(TEXT("Final settlement restores junction and keeps gear"),!RB::Held(*P)&&P->Wave==5&&
     P->TrekPaid==0&&P->Alloy==Wallet+(Length==6?55:250)&&P->Rolls[Focus].Favorite&&
     P->Rolls[Focus].Primary==1&&P->Rolls[Focus].Secondary==4&&
     RB::Wins(*P,Site)==Base+Length/6&&RB::LongWins(*P,Site)==PriorLong+int(Length==18));
  }
 }
 if(!TestTrue(TEXT("Re-enter for corruption check"),RB::Sign(*P,0,6,1,A)))return false;
 P->RedoubtRun[RedoubtBank::Detail::Core]=101;
 P=Cycle(P);
 if(!TestTrue(TEXT("Damaged checkpoint retired, recorded wins preserved"),P&&!RB::Held(*P)&&
   !RB::Bank(*P,A,100,true,Paid)&&RB::Wins(*P,0)==4&&RB::LongWins(*P,0)==1))return false;
 P->Alloy=MAX_int32-2;P->GunXP[1]=MAX_int32-7;
 if(!TestTrue(TEXT("A new serial follows a retired run"),RB::Sign(*P,0,6,1,B)&&B.Serial>A.Serial))return false;
 for(int I=0;I<6;++I){
  if(!TestTrue(TEXT("Deposit under saturation"),RB::Bank(*P,RB::Read(*P),100,true,Paid)))return false;
 }
 P=Cycle(P);
 TestTrue(TEXT("No overflow or negative receipts"),P&&Paid.XP==7&&Paid.Alloy==2&&P->GunXP[1]==MAX_int32&&P->Alloy==MAX_int32);
 return true;
}
#endif
