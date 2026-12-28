#include "Field.h"
#include "Wayfinder.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxDepartureChecks,"Flux.Opaline.Departures",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|
 EAutomationTestFlags::ProductFilter)
bool FFluxDepartureChecks::RunTest(const FString&)
{
 using namespace Departure;
 FGate Gate;
 TestFalse(TEXT("Entering with a trigger down is inert"),Gate.Rising(1,true,false,true));
 Gate.Rising(0,false,false,true);
 TestFalse(TEXT("Held below threshold"),Gate.Rising(.55f,false,false,true));
 TestTrue(TEXT("Fresh squeeze"),Gate.Rising(.86f,false,false,true));
 TestFalse(TEXT("Digital duplicate"),Gate.Rising(1,true,false,true));
 Gate.Rising(0,false,false,true);
 Gate.Rising(0,false,false,false);
 TestFalse(TEXT("Opening notes cancels readiness"),Gate.Rising(.96f,true,false,true));
 for(int I=0;I<Count;I++){
  FCursor N;N.Start(I,0,0,0);
  FPulse Down;Down.Confirm=Down.Held=true;Down.X=-1;
  for(int T=0;T<60;T++)N.Input(Down);
  TestTrue(TEXT("Held confirm cannot enter a desk"),!N.Neutral&&N.Place==I);
  Down.Held=Down.Confirm=false;N.Input(Down);N.Input(Down);
  TestTrue(TEXT("Held stick needs neutral"),N.Place==I&&!N.Centered);
  N.Input({});
  FPulse Simultaneous;Simultaneous.Confirm=Simultaneous.Left=true;
  TestTrue(TEXT("Move wins against simultaneous confirm"),N.Input(Simultaneous)==EAction::Move&&N.Place==Step(I,-1,0));
  FPulse Back;Back.Back=Back.Confirm=true;
  TestTrue(TEXT("Back wins against simultaneous confirm"),N.Input(Back)==EAction::Return&&!N.Open);
  N.Start(I,0,0,0);N.Input({});
  FPulse Page;Page.Prev=true;
  N.Input(Page);
  TestEqual(TEXT("Options wrap inside their card"),N.Slot[I],Choices(I)-1);
  FPulse Help;Help.Help=true;N.Input(Help);
  N.Input({});N.Input(Simultaneous);
  TestTrue(TEXT("Help captures directions and confirm"),N.Help&&N.Place==I);
  N.Input(Back);
  TestTrue(TEXT("Help returns one layer and fences input"),N.Open&&!N.Help&&!N.Neutral);
 }
 auto* Save=NewObject<UFluxSave>();
 Save->JourneyId=1;Save->Wave=1;Save->CampaignSeed=757;
 Playbill::Repair(*Save);
 TestFalse(TEXT("Fresh theatre cannot sign"),FOperaTravel::Unlocked(*Save));
 Save->Wave=5;Save->TrekPaid=1;Save->Level=16;
 Playbill::FPass Pass;
 TestTrue(TEXT("Theatre opens on the next keep"),FOperaTravel::Unlocked(*Save)&&Playbill::Sign(*Save,0,0,Pass));
 for(int I=0;I<4;I++){
  TestEqual(TEXT("Saved performance position"),FOperaTravel::Checkpoint(*Save),I);
  TestTrue(TEXT("Bank the act once"),Playbill::Bank(*Save,Pass,30.f));
 }
 const auto Artifacts=Save->OperaPicks;
 const auto Inventory=Save->Owned;
 for(int I=0;I<12;I++)FOperaTravel::Reward(*Save);
 TestTrue(TEXT("Previewing a claim never pays it"),Save->Owned==Inventory&&Save->OperaPicks==Artifacts&&
  FOperaTravel::Checkpoint(*Save)==4);
 return true;
}
#endif
