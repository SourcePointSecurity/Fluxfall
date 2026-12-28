#include "SiegeSimulation.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSiegeReleaseTest,"Flux.Arena.SiegeRelease",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSiegeReleaseTest::RunTest(const FString&)
{
 using namespace FluxSiege;
 for(int Sector=1;Sector<=256;++Sector)
 {
  for(bool Warden:{false,true})
  {
   if(!TestTrue(TEXT("Campaign and Expedition completion"),ExerciseDistrict(Sector,Warden)))return false;
   if(!TestTrue(TEXT("Swarm completion"),ExerciseSwarm(Sector,Warden)))return false;
  }
  if(!TestTrue(TEXT("Boss damage ramp"),Strike(Sector)>=10.f&&Strike(Sector)<=15.f))return false;
 }
 return TestEqual(TEXT("Boss health"),Health(500.f,true),5000.f)&&
  TestEqual(TEXT("Regular health"),Health(80.f,false),100.f)&&
  TestTrue(TEXT("Last stand threshold"),Brace(80,100,-50)&&!Brace(79,100,-50));
}
#endif
