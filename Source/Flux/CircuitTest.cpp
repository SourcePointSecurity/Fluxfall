#include "Circuit.h"
#include "Finish.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCircuitSaveTest,"Flux.Skyvault.Circuit",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::EngineFilter)

bool FFluxCircuitSaveTest::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();
 P->Contracts=100;P->StyleBits=65535;P->Skins={12,11};P->Wave=21;
 P->Normalize();
 TestTrue(TEXT("Legacy grants cannot bypass route requirements"),!P->SkyMap&&!P->SkyPaid&&!P->SkyTicket&&
  P->Skins[0]==0&&P->Skins[1]==11&&Enamel::Owned(P,11)&&!Enamel::Owned(P,12));
 auto Reload=[&](SkyRuns::Receipt State){
  P->SkyMap=State.Map;P->SkyPaid=State.Wave;P->SkyTicket=State.Token;
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return false;
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(!Copy)return false;
  Copy->Normalize();
  P=Copy;
  return P->SkyMap==State.Map&&P->SkyPaid==State.Wave&&P->SkyTicket==State.Token;
 };
 SkyRuns::Receipt R;
 for(int Region=0;Region<4;++Region)
 {
  for(int Visit=0;Visit<2;++Visit)
  {
   const int Route=Region*6+5-Visit;
   ++P->Wave;
   TestTrue(TEXT("Exclude practice and ineligible ports"),!R.Visit(P->Wave,Route,1,false)&&!R.Visit(P->Wave,Route,2,true));
   TestEqual(TEXT("First deck"),R.Visit(P->Wave,Route,1,true),1);
   if(!TestTrue(TEXT("Mid-route resume"),Reload(R)))return false;
   R={P->SkyMap,P->SkyPaid,P->SkyTicket};
   TestTrue(TEXT("No retries for credit"),!R.Visit(P->Wave,Route,1,true)&&!R.Visit(P->Wave,Route-1,0,true));
   TestEqual(TEXT("Second deck"),R.Visit(P->Wave,Route,0,true),Visit?4:3);
   P->Skins[0]=12+Region;
   if(!TestTrue(TEXT("Permanent unlock"),Reload(R)))return false;
   TestEqual(TEXT("Only after two distinct routes"),Enamel::Index(P,0),Visit?12+Region:0);
   TestEqual(TEXT("Previous finish retained"),Enamel::Index(P,1),11);
  }
 }
 TestEqual(TEXT("Campaign route replay earns no new stamp"),R.Visit(++P->Wave,23,0,true),1);
 TestEqual(TEXT("Repeat receipt"),R.Visit(P->Wave,23,1,true),2);
 P->SkyPaid=MAX_int32;P->SkyTicket=0;P->SkyMap=-1;P->Skins[0]=MAX_int32;
 P->Normalize();
 R={P->SkyMap,P->SkyPaid,P->SkyTicket};
 TestTrue(TEXT("Corrupt data fails closed"),P->Skins[0]==0&&R.Map==0&&!R.Visit(P->Wave,0,1,true));
 float Dash=.8f,Shield=25.f,Mana=92.f,Timers[4]={1,4,9,8};
 for(int Region=0;Region<4;++Region)SkyRuns::Benefit(Region,Dash,Shield,100,Mana,95,Timers);
 TestTrue(TEXT("No shield downgrade, no overflow, longest spell only"),Dash==0&&Shield==25&&Mana==95&&Timers[2]==7.5f&&Timers[3]==8);
 return true;
}
#endif
