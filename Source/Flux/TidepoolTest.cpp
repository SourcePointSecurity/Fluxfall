#include "Field.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTidepoolSaveTest,"Flux.Tidepool.Progression",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxTidepoolSaveTest::RunTest(const FString& Parameters)
{
 using namespace FluxRelic;
 // Exact old defaults. All serialized data remains in memory.
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;P->Wave=24;P->EliteRewardWave=24;P->BossKills=8;P->Relic=Echo;
 P->RepairRelics();
 TestTrue(TEXT("Old choices stay classic"),P->Relic==Echo&&P->RelicChosen&&!P->TideModes&&!P->HydraMarks&&!P->KrakenMarks);
 TestFalse(TEXT("No retroactive mark"),P->ClaimRelic(11,true,false,2,1).Accepted());
 TestFalse(TEXT("No switch without a mark"),P->ToggleTide(Echo));
 P->Wave=25;P->RelicFocus=Blood;P->RelicMeter=3;
 const auto Award=P->ClaimRelic(11,true,false,1,0);
 TestTrue(TEXT("Break, direct and directed awards remain distinct"),Award.Directed&&Award.BonusId==Blood&&
  P->KrakenMarks==1&&P->HydraMarks==0&&P->RelicMeter==0&&P->ToggleTide(Echo)&&!P->ToggleTide(Blood));
 P->Wave=26;
 TestFalse(TEXT("Practice cannot award"),P->ClaimRelic(21,true,true,3,1).Accepted());
 P->ClaimRelic(21,false,false,3,1);
 TestTrue(TEXT("Interrupt grants two total"),P->HydraMarks==2&&P->ToggleTide(Blood));
 P->Wave=27;P->ClaimRelic(5,true,false,4,3);
 TestTrue(TEXT("Other bosses ignore trigger data"),P->HydraMarks==2&&P->KrakenMarks==1);
 P->Wave=28;P->RelicStock[Echo]=Copies-1;
 const auto Redirect=P->ClaimRelic(11,true,false,99,99);
 TestTrue(TEXT("Maxed source still earns mastery"),Redirect.Redirect&&P->KrakenMarks==3&&P->TideActive(Echo));
 const auto Stock=P->RelicStock;
 TArray<uint8> Bytes;
 if(!TestTrue(TEXT("In-memory snapshot"),UGameplayStatics::SaveGameToMemory(P,Bytes)))return false;
 auto* Clone=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!TestNotNull(TEXT("Restored profile"),Clone))return false;
 Clone->RepairRelics();
 TestTrue(TEXT("No duplicate on restored sector"),Clone->Relic==Echo&&Clone->TideActive(Echo)&&Clone->TideActive(Blood)&&
  !Clone->ClaimRelic(11,true,false,2,1).Accepted()&&Clone->KrakenMarks==3&&Clone->HydraMarks==2&&Clone->RelicStock==Stock);
 Clone->KrakenMarks=999;Clone->HydraMarks=-3;Clone->TideModes=-1;Clone->RepairRelics();
 TestTrue(TEXT("Damaged modes fall back safely"),!Clone->KrakenMarks&&!Clone->HydraMarks&&!Clone->TideModes&&Clone->RelicStock==Stock);
 Clone->LoanRelics();
 TestTrue(TEXT("Loan isolated from campaign"),Clone->TideMarks(Echo)==6&&Clone->TideMarks(Blood)==6&&P->KrakenMarks==3&&P->HydraMarks==2);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTidepoolTimingTest,"Flux.Tidepool.Timing",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxTidepoolTimingTest::RunTest(const FString& Parameters)
{
 for(int Id:{FluxRelic::Echo,FluxRelic::Blood})for(int Marks=1;Marks<=6;++Marks){
  Tidepool::FRun R;
  const float Span=(Id==FluxRelic::Echo?2.f:5.f)+(Marks>=3?.5f:0)+(Marks>=6?.5f:0);
  TestTrue(TEXT("Only thresholds improve the window"),R.Arm(Id,Marks,3)&&R.End==3+Span&&!R.Arm(Id,Marks,3.1f));
  bool Used=false;
  TestTrue(TEXT("Replayed, stale and boundary hits rejected"),!R.Credit(Id,2,3,true,Used)&&
   !R.Credit(Id,3,3,false,Used)&&!R.Credit(Id,3,3+Span,true,Used)&&!Used);
  for(int I=0;I<(Id==FluxRelic::Echo?1:3);++I){
   Used=false;
   TestTrue(TEXT("One credit per trigger"),R.Credit(Id,3,4,true,Used)==(Id==FluxRelic::Echo||I==2)&&
    Used&&!R.Credit(Id,3,4,true,Used));
  }
  auto Swapped=R;Swapped.Cancel();
  TestTrue(TEXT("Paid once or canceled"),!Swapped.Consume(Id,4)&&R.Consume(Id,4)==Id&&!R.Consume(Id,4));
  if(Id==FluxRelic::Blood){
   R.Bank(4,.8f);float Reload=.65f;
   TestTrue(TEXT("One bank, no refill"),R.Apply(5,Reload)&&Reload==.01f&&!R.Apply(5,Reload));
   R.Cancel();
   TestTrue(TEXT("Cooldown survives switch"),!R.Arm(Id,Marks,11.99f)&&R.Arm(Id,Marks,12));
  }
 }
 return true;
}
#endif
