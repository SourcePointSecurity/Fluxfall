#include "FireflyRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireflyMeterTest,"Flux.Firefly.Chord",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FFireflyMeterTest::RunTest(const FString&)
{
 using namespace FireflyRules;
 int R[6]{1,1,1,1,2,2};
 for(int Mode=0;Mode<=2;Mode++)
 {
  int Choices[3]{0,0,Mode};
  const auto S=Crew::Snapshot(Crew::Orris,R,Choices,9);
  TestEqual(TEXT("Six opportunities"),S.Shots,6);
  FScore Score;
  for(int I=0;I<S.Shots;++I)
  {
   const double T=FScore::Center(S,I);
   TestFalse(TEXT("Outside"),Score.Credit(S,T+S.Mark+.005,true));
   TestEqual(TEXT("Style"),FScore::Inside(S,T+.75*S.Mark,false),Mode==2);
   TestTrue(TEXT("Centered body"),Score.Credit(S,T,false));
   TestFalse(TEXT("Pellet duplicate"),Score.Credit(S,T,true));
  }
  TestEqual(TEXT("Score capped"),Score.Count,6);
  TestEqual(TEXT("Capped finale"),S.PealDamage(9,37),S.PealDamage(9,6));
 }
 TestEqual(TEXT("Slow gun cadence"),Period(1.75f),1.99f);
 TestFalse(TEXT("Before cast"),FScore::Inside(Crew::Snapshot(Crew::Orris,R,nullptr,0),-.5,true));
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireflyLureTest,"Flux.Firefly.Quarry",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FFireflyLureTest::RunTest(const FString&)
{
 using namespace FireflyRules;
 for(int Type=0;Type<=35;++Type)
 {
  TestFalse(TEXT("Specialist"),Lure(Type,false,3,810,770,1140,0.));
  TestFalse(TEXT("Parallel"),Lure(Type,true,3,810,1550,740,1.));
  TestFalse(TEXT("Spent"),Lure(Type,true,0,810,770,1140,0.));
  TestEqual(TEXT("Regular bolts"),Lure(Type,true,1,810,770,1140,0.),
    Type==1||Type==3||Type==9||Type==15||Type==20);
 }
 TestEqual(TEXT("Do not trim stronger ward"),Barrier(100,45,.14f),0.f);
 TestEqual(TEXT("Last shield point"),Barrier(100,24,.14f),1.f);
 const auto S=Crew::Snapshot(Crew::Rill,nullptr,nullptr,0);
 TestTrue(TEXT("Diversions capped"),S.FoxDamage(30,9)==S.FoxDamage(30,4)&&S.FoxDamage(30,1)>S.FoxDamage(30,0));
 return true;
}
#endif
