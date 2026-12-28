#include "KeepTempo.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Campaign.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxKeepTempo,"Flux.Expedition.KeepTempo",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxKeepTempo::RunTest(const FString&)
{
 using namespace KeepTempo;
 int32 Outcomes=0,Rigs=0;
 for(int W=1;W<=1296;++W){
  const bool Raised=W%4==0&&W>=8;
  for(bool Keep:{false,true}){
   const bool Faster=Raised&&Keep;
   if(Ranked(Keep,W)!=Faster)return false;
   for(bool Main:{false,true})for(bool Clear:{false,true}){
    auto A=KeepTempo::Pay(W,Main,Clear,Keep);
    auto B=BossPact::Pay(W,Main,Clear);
    const int Extra=Main&&Faster&&Clear;
    if(A.Alloy-B.Alloy!=28*Extra||A.Mastery-B.Mastery!=90*Extra||A.Sparks-B.Sparks!=Extra||A.Grade!=B.Grade)return false;
    ++Outcomes;
   }
  }
  for(int Type:FluxRun::BossOrder){
   const float Ratio=Lift(W,Type);
   if(!(Ratio>=1.f&&Ratio<=1.80f)||(Ratio>1)!=(Raised&&W<60))return false;
   if(W>=28&&Lift(W+4,Type)>Ratio)return false;
   ++Rigs;
  }
 }
 for(bool Enabled:{false,true}){
  TestTrue(TEXT("Space between warnings"),Reset(Enabled)>BossPact::Delay(8,true));
  TestTrue(TEXT("First opportunity above half"),At(2,0,Enabled)>.5f&&At(2,0,Enabled)<.9f);
  TestTrue(TEXT("Later opportunity after rage"),At(2,1,Enabled)<.5f);
  TestEqual(TEXT("Ordinary lanes unchanged"),At(1,0,Enabled),BossPact::Gate(1,0));
 }
 TestTrue(TEXT("Extra time goes to light Wardens first"),Lift(8,6)>Lift(8,24)&&Lift(8,24)>Lift(8,32));
 UE_LOG(LogTemp,Display,TEXT("KeepTempo checks waves=1296 rigs=%d outcomes=%d"),Rigs,Outcomes);
 return true;
}
#endif
