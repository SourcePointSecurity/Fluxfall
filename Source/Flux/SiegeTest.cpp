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
 // Cover both thresholds after all damage reduction and shield absorption.
 auto CheckRecovery=[&](bool SiegeHit,float Before,float Max,float After,float ExpectedHP,float Grace)
 {
  const auto Out=BossRecovery(SiegeHit,Before,Max,After);
  return Out.HP==ExpectedHP&&Out.Grace==Grace;
 };
 if(!TestTrue(TEXT("Last stand saves only lethal hits"),
    Brace(80,100,0)&&!Brace(80,100,.25f)&&
    CheckRecovery(true,80,100,-500,1,1.25f)&&CheckRecovery(true,80,100,0,1,1.25f)))return false;
 if(!TestTrue(TEXT("Close calls preserve HP including fractions"),
    CheckRecovery(true,80,100,.25f,.25f,1.25f)&&CheckRecovery(true,800,1000,100,100,1.25f)&&
    CheckRecovery(true,800,1000,100.25f,100.25f,0)))return false;
 if(!TestTrue(TEXT("No grace for ordinary hits or starting below 80 percent"),
    CheckRecovery(false,100,100,-12,-12,0)&&CheckRecovery(false,100,100,4,4,0)&&
    CheckRecovery(true,79.99f,100,-50,-50,0)&&CheckRecovery(true,79.99f,100,8,8,0)&&
    CheckRecovery(true,100,100,100,100,0)&&CheckRecovery(true,0,0,0,0,0)))return false;
 // Opening power-14 volley, rank one Hard Plate. Common starter gear
 // trained to level seven grants 2% health and blocks 2.7% of damage.
 const float Hit=14.f*Strike(1)*1.032f*.95f;
 const float GearedMax=136.f*1.02f;
 const float Remaining=GearedMax-Hit*.973f;
 if(!TestTrue(TEXT("Surviving a lethal bolt through armor keeps the escape window"),
    Remaining>1.f&&CheckRecovery(true,136,136,136.f-Hit,1,1.25f)&&
    CheckRecovery(true,GearedMax,GearedMax,Remaining,Remaining,1.25f)))return false;
 return TestEqual(TEXT("Boss health"),Health(500.f,true),5000.f)&&
  TestEqual(TEXT("Regular health"),Health(80.f,false),100.f)&&
  TestTrue(TEXT("Last stand threshold"),Brace(80,100,-50)&&!Brace(79,100,-50));
}
#endif
