#include "Progress.h"
#include "Loadout.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSluiceAccountTest,"Flux.Cistern.Valves",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSluiceAccountTest::RunTest(const FString&)
{
 auto Copy=[](UFluxSave* Source)->UFluxSave*{
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(Source,Bytes))return nullptr;
  return Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 };
 auto* P=NewObject<UFluxSave>();
 P->Wave=9;P->CampaignSeed=757;P->Normalize();
 P->EquipSpell(0,5);
 P->Presets[0]=FLoadoutRules::Capture(*P,1);
 const auto Old=P->Presets[0];
 TestTrue(TEXT("Absent legacy fields"),P->SluiceState==0&&P->ValveOffer(0).Valid()&&!P->ValveOffer(1).Valid());
 const auto Inlet=P->ValveOffer(0);
 TestTrue(TEXT("No activation before a real campaign starts"),!P->TurnValve(Inlet,false));
 P->BeginTempest(false);
 TestTrue(TEXT("Entry activates once"),!P->TurnValve(Inlet,true)&&P->TurnValve(Inlet,false)&&!P->TurnValve(Inlet,false));
 auto* Q=Copy(P);
 if(!TestNotNull(TEXT("Active save"),Q))return false;
 Q->Normalize();Q->BeginTempest(false);
 const auto Gun=Q->ValveOffer(1),Book=Q->ValveOffer(2);
 TestTrue(TEXT("Both branches available after retry"),Gun.Gain==180&&Gun.Alloy==12&&Book.Id==5&&Book.Gain==80&&Book.Pages==4);
 auto Tampered=Book;Tampered.Pages=MAX_int32;
 TestTrue(TEXT("Forged and practice claims fail"),!Q->TurnValve(Tampered,false)&&!Q->TurnValve(Book,true));
 Q->EquipSpell(0,4);
 TestFalse(TEXT("Stale primary cast slot"),Q->TurnValve(Book,false));
 Q->EquipSpell(0,5);Q->Equip(1);
 TestFalse(TEXT("Stale weapon"),Q->TurnValve(Gun,false));
 const int64 RollsBefore=Q->TomeSerial;
 TestTrue(TEXT("Tome grants one legendary and leaves equipment and pity alone"),Q->TurnValve(Book,false)&&
  Q->TomeGrade(5)==3&&Q->TomeRank(5)==4&&Q->Spellbooks[5].Experience==80&&
  Q->CatalystOwned(5,4)&&!Q->Catalyst(5)&&Q->TomeSerial==RollsBefore&&FLoadoutRules::Same(Q->Presets[0],Old));
 auto* R=Copy(Q);
 if(!TestNotNull(TEXT("Claimed save"),R))return false;
 R->Normalize();R->BeginTempest(false);
 TestTrue(TEXT("Both branches closed after load"),!R->TurnValve(Inlet,false)&&!R->TurnValve(Book,false)&&
  !R->ValveOffer(1).Valid()&&!R->ValveOffer(2).Valid()&&R->SluiceState==Canal::BookPaid);
 P->GunXP[0]=MAX_int32-1;P->Alloy=MAX_int32-1;
 const auto Overflow=P->ValveOffer(1);
 TestTrue(TEXT("Overflow rolls to alloy then sparks"),Overflow.Gain==1&&Overflow.Alloy==1&&Overflow.Sparks>0&&
  P->TurnValve(Overflow,false)&&P->GunXP[0]==MAX_int32&&P->Alloy==MAX_int32&&P->Sparks==Overflow.Sparks);
 ++P->Wave;P->Normalize();P->BeginTempest(false);
 TestTrue(TEXT("New sector reopens"),P->TurnValve(P->ValveOffer(0),false));
 auto& B=P->Spellbooks[5];B.BookRank=B.Experience=MAX_int32;B.Grade=3;
 P->Sparks=Tempest::SparkLimit;
 TestTrue(TEXT("No dead payout"),!P->ValveOffer(1).Valid()&&!P->ValveOffer(2).Valid()&&P->SluiceState==Canal::Primed);
 P->Alloy=0;
 const auto Refund=P->ValveOffer(2);
 TestTrue(TEXT("Fully capped book converts"),!Refund.Pages&&!Refund.Gain&&Refund.Alloy>0&&P->TurnValve(Refund,false)&&
  B.BookRank==MAX_int32&&B.Experience==MAX_int32&&P->Alloy==Refund.Alloy);
 P->SluiceState=-1;P->Normalize();
 TestTrue(TEXT("Invalid active stamp fails closed"),P->SluiceState==Canal::Sealed&&!P->ValveOffer(0).Valid());
 return true;
}
#endif
