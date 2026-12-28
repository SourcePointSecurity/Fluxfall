#include "Campaign.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCampaignTest,"Flux.Campaign.Schedule",EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FFluxCampaignTest::RunTest(const FString& Parameters){
 int32 Gaps=0;
 for(int32 S=1;S<=200;S++){
  int32 Last=0,Next=FluxRun::NextBoss(S,1),Biomes=0;
  for(int32 W=1;W<=800;W++){
   const int32 B=FluxRun::Encounter(S,W);
   if(B!=5&&B!=6&&B!=30&&B!=31&&B!=32&&(B<21||B>26)&&(B<11||B>14))return TestTrue(TEXT("Invalid boss"),false);
   if(W>1&&FluxRun::Encounter(S,W-1)==B)return TestTrue(TEXT("Immediate boss repeat"),false);
   if(W%FluxRun::BossCount==0){
    TSet<int32> IDs;
    for(int I=0;I<FluxRun::BossCount;I++)IDs.Add(FluxRun::Encounter(S,W-I));
    if(IDs.Num()!=FluxRun::BossCount)return TestTrue(TEXT("Incomplete boss roster"),false);
   }
   if(Next!=FluxRun::NextBoss(S,W))return TestTrue(TEXT("Forecast changed before boss"),false);
   if(W==Next){
    int32 Gap=W-Last;
    if(Gap<3||Gap>5)return TestTrue(TEXT("Unexpected gap"),false);
    Gaps|=1<<Gap;
    Last=W;Next=FluxRun::NextBoss(S,W+1);
   }
   Biomes|=1<<FluxRun::Biome(S,W);
   if(W%4==0){if(Biomes!=30)return TestTrue(TEXT("Missing biome"),false);Biomes=0;}
  }
 }
 return TestEqual(TEXT("All three spacings appear"),Gaps,56);
}
#endif
