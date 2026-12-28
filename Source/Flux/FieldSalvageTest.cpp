#include "FieldSalvage.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSalvageCadence,"Flux.Release12.FieldSalvage",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FFluxSalvageCadence::RunTest(const FString&)
{
 using namespace UndertowPlate;
 for(int Seed=-32;Seed<32;++Seed){
  int Rack[Count]={},Order=4;
  for(int K=1;K<=18*(Count*Need[Cap]+1);++K){
   const int Result=FieldSalvage::Deposit(Rack,K,Seed,Order);
   if((K%18 && Result!=-1)||(!(K%18)&&K<=18*Count*Need[Cap]&&!Valid(Result)))return false;
   if(K==18*Count)for(int Value:Rack)if(Value!=1)return false;
  }
  if(Order!=-1||FieldSalvage::Deposit(Rack,18,Seed,Order)!=FieldSalvage::Overflow)return false;
  for(int Value:Rack)if(Value!=Need[Cap])return false;
 }
 return true;
}
#endif
