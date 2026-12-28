#include "Field.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
#include "TalentDeck.h"

namespace ReserveChecks
{
 static UFluxSave* Stock(int Level=1000)
 {
  auto* P=NewObject<UFluxSave>();
  P->CampaignSeed=758;P->JourneyId=1;P->Wave=41;P->TrekPaid=10;P->Level=Level;
  P->Equipped=0;P->Owned.Reset();
  for(int I=0;I<P->GunCount();++I)if(P->CanFind(I))P->Owned.Add(I);
  P->TrekRepair();
  return P;
 }
 static UFluxSave* Restore(UFluxSave& P)
 {
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(&P,Bytes))return nullptr;
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(Copy)Copy->TrekRepair();
  return Copy;
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxReserveChoices,"Flux.Expedition.Reserve.Choices",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxReserveChoices::RunTest(const FString&)
{
 using namespace ReserveStudy;
 auto* P=ReserveChecks::Stock();
 FHand Hand;
 P->Rolls[1].Favorite=P->Rolls[448].Favorite=true;
 P->Rolls[4].Favorite=true;P->GunXP[4]=Needed(Limit);
 const auto Original=P->Owned;
 if(!TestTrue(TEXT("All ordinary guns and three separate dungeon signatures"),
   Original.Num()==P->GunCount()-3&&Driftbound::Scout(*P)==-1&&!P->TrekReserve))return false;
 Hand.Deal(*P,-1);
 if(!TestTrue(TEXT("New hand shows all options and no active choice"),
    Hand.Count==3&&Hand.PinCount==2&&Hand.Pick()<0&&Hand.Toggle()&&Hand.Pick()>=0))return false;
 const int First=Hand.Pick();
 const auto Preview=Quote(*P,First);
 TestTrue(TEXT("Starter points include the shared MK 1 talent"),
    P->Roll(First).Favorite&&Preview.Current==1&&Preview.Low==3&&Preview.High==5&&Preview.Next==2&&Preview.Short==80);
 Hand.Step(1);const int Second=Hand.Pick();Hand.Step(1);const int Third=Hand.Pick();
 TestTrue(TEXT("Three distinct mechanisms"),
    P->Gun(First).Model!=P->Gun(Second).Model&&P->Gun(Second).Model!=P->Gun(Third).Model&&
    P->Gun(First).Model!=P->Gun(Third).Model);
 Hand.Step(1);
 TestTrue(TEXT("Pin cycles past full-tier gun and wraps"),
    Hand.Pick()==First&&Hand.NextPin(*P)&&Hand.Pick()!=First&&P->Roll(Hand.Pick()).Favorite&&
    Hand.NextPin(*P)&&Hand.Pick()==First);
 Hand.Toggle();
 TestTrue(TEXT("Skip leaves the existing inventory, equipment and mastery alone"),
    Hand.Pick()==-1&&!P->TrekReserve&&!P->TrekLane&&!P->GunXP[1]&&P->Equipped==0&&P->Owned==Original);
 const int Missing=P->Owned.Pop();
 Hand.Deal(*P,Missing);
 TestTrue(TEXT("A new eligible gun always wins"),!Hand.Count&&!Hand.Toggle()&&!Sign(*P,1));
 P->Owned.Add(Missing);
 for(int I:P->Owned)if(I!=P->Equipped)P->GunXP[I]=Needed(Limit);
 Hand.Deal(*P,-1);
 if(!TestTrue(TEXT("No eligible Reserve. Ordinary study still signs"),
    !Hand.Count&&!Hand.Toggle()&&!Sign(*P,1)&&Driftbound::Book(*P,1,0)))return false;
 P->Wave=44;
 int Gain=0,Metal=0;bool Fresh=false;
 TestTrue(TEXT("Full-tier fallback preserves gun, both schools, alloy"),
    P->TrekPay(Gain,Metal,Fresh)==0&&!Fresh&&Gain==100&&Metal==25&&
    P->SpellMK(P->SpellSlot(0))==3&&P->SpellMK(P->SpellSlot(1))==3&&!P->SpellProgress(0)&&!P->SpellProgress(1)&&!P->TrekReserve);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxReserveCredit,"Flux.Expedition.Reserve.Credit",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxReserveCredit::RunTest(const FString&)
{
 using namespace ReserveStudy;
 for(int Seals=0;Seals<=3;++Seals){
  auto* P=ReserveChecks::Stock();
  P->Rolls[1].Favorite=true;P->FocusGun=1;P->FocusProgress=2;
  if(!TestTrue(TEXT("Only a signed extra choice reserves XP"),Sign(*P,1)&&P->TrekGun==0&&Read(*P)==1&&
      !Sign(*P,2)&&P->Equipped==0&&!P->GunXP[1]))return false;
  for(int J=0;J<3;++J){
   Driftbound::Record(*P,J<Seals);++P->Wave;
   P=ReserveChecks::Restore(*P);
   if(!TestTrue(TEXT("In-memory checkpoint keeps the confirmed choice"),P&&Read(*P)==1))return false;
  }
  P->Equipped=1;
  const int Serial=P->Roll(1).Serial;
  int Gain=0,Metal=0;bool Fresh=false;
  if(!TestTrue(TEXT("Full base payout plus independent training"),
     P->TrekPay(Gain,Metal,Fresh)==0&&!Fresh&&Gain==Driftbound::XP(1,Seals)&&Metal==Driftbound::Alloy(Seals)&&
     P->GunXP[0]==Gain&&P->GunXP[1]==XP(Seals)&&P->TrekReserve==0))return false;
  const auto* Last=P->Findings.At(0);
  TestTrue(TEXT("Receipt is inspectable and research uses no roll, order or trait"),
     Last&&Last->Id==1&&Last->Source==VaultTrail::ESource::Keep&&Last->XP==XP(Seals)&&
     P->Roll(1).Serial==Serial&&P->Rolls[1].Favorite&&P->FocusGun==1&&P->FocusProgress==2&&P->Equipped==1&&
     !P->Rolls[1].Quality&&!P->Rolls[1].FirstValue&&!P->Rolls[1].SecondValue);
  TestTrue(TEXT("Talent entitlement follows the normal MK rule, nothing is spent"),
     FluxTalent::Points(*P,FluxTalent::Weapon,1)==Budget(P->GunLevel(1))&&
     FluxTalent::Read(*P,FluxTalent::Weapon,1)==0);
  P=ReserveChecks::Restore(*P);
  if(!TestTrue(TEXT("Paid order stays spent after resume"),P&&!P->TrekReserve&&P->TrekPay(Gain,Metal,Fresh)<0&&P->GunXP[1]==XP(Seals)))return false;
 }
 auto* New=ReserveChecks::Stock(20);
 if(!TestTrue(TEXT("No finds here yet"),Sign(*New,1)))return false;
 New->Level=1000;New->Wave=44;New->TrekSeals=7;
 const int Found=Driftbound::Scout(*New);
 int G=0,M=0,S=0;bool Fresh=false;
 TestTrue(TEXT("Mid-keep unlock does not consume the separate signed award"),
   Found>1&&New->TrekPay(G,M,Fresh)==Found&&Fresh&&New->Owned.Contains(Found)&&New->GunXP[Found]==340&&
   New->GunXP[1]==780&&New->SpellMK(0)==1&&!New->SpellProgress(0));
 auto* Scored=ReserveChecks::Stock();
 if(!TestTrue(TEXT("Score on the existing contract"),
    Sign(*Scored,1)&&ZenithRun::Begin(Scored->VigilRecord,41,true,2,0)))return false;
 for(int J=0;J<3;++J){
  Driftbound::Record(*Scored,true);
  ZenithRun::Bank(Scored->VigilRecord,Scored->Wave,true,true,true,false);++Scored->Wave;
 }
 TestTrue(TEXT("Scored keep awards only the original gun twice"),
   Scored->TrekPay(G,M,Fresh)==0&&FVigil::Award(*Scored,0,true,G,M,S)==1000&&
   Scored->GunXP[0]==340+ZenithRun::XP(1000)&&Scored->GunXP[1]==780);
 auto* Master=ReserveChecks::Stock();
 Master->TrekReserve=2;
 TestTrue(TEXT("Mastery always ignores stranded reserve data"),Driftbound::Book(*Master,2,1)&&!Master->TrekReserve);
 Master->TrekReserve=3;Master->Wave=44;Master->TrekSeals=7;
 TestTrue(TEXT("Mastery keeps its three-seal payout"),Master->TrekPay(G,M,Fresh)==1&&G==500&&M==70&&
  !Master->TrekReserve&&!Master->GunXP[2]);
 return true;
}
#endif
