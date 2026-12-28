#include "ShotCredit.h"
#include "PrecisionScore.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPrecisionLedger,"Flux.Prism.TriggerCredit",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPrecisionLedger::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();
 if(!TestTrue(TEXT("Transient starter"),P&&P->Rolls.IsValidIndex(0)))return false;
 P->Equipped=0;
 FFluxVectorFire::FRound Bolt;
 FFluxShotCredit First;
 P->AwardPrecision(false,1700,&First.PrecisionPaid);
 TestEqual(TEXT("First qualifying pellet"),P->Roll(0).PrecisionXP,1);
 First.InlayUsed=First.PatternUsed=First.RelicUsed=First.LoomUsed=true;
 First.LensHit.Used=First.MoonTried=First.RecordedEcho=First.PrismUsed=true;
 First.PrismPower=7;First.BodySlot=2;
 Bolt.Used=First;
 FFluxShotCredit Again;
 static_cast<FFluxShotMarks&>(Again)=Bolt.Used;
 TestTrue(TEXT("Keep release flags across a second sweep"),
  Again.InlayUsed&&Again.PatternUsed&&Again.RelicUsed&&Again.LoomUsed&&Again.LensHit.Used&&
  Again.MoonTried&&Again.RecordedEcho&&Again.PrismUsed&&Again.PrismPower==0&&Again.BodySlot==INDEX_NONE);
 P->AwardPrecision(true,2550,&Again.PrecisionPaid);
 for(int I=0;I<16;++I)P->AwardPrecision(true,2551,&Again.PrecisionPaid);
 TestEqual(TEXT("Later better hit pays only the difference"),P->Roll(0).PrecisionXP,3);
 int NextShot=0;
 P->AwardPrecision(true,1500,&NextShot);
 P->AwardPrecision(false,2600,&NextShot);
 TestEqual(TEXT("Near critical and far body cannot invent a far critical"),P->Roll(0).PrecisionXP,5);
 P->Rolls[0].PrecisionXP=4999;
 P->AwardPrecision(true,2600);
 TestEqual(TEXT("Existing cap respected"),P->Roll(0).PrecisionXP,5000);
 return true;
}
#endif
