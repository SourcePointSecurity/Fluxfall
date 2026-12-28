#include "Tactics.h"

namespace FluxTactics
{
 // Run exactly the same checks inside Unreal and in a compiler-only smoke test.
 int CheckPolicies()
 {
  int Balance=0;
  for(int I=0;I<18;I++){
   Balance+=AssignLane(Balance,float(I%4));
   if(Balance<-1||Balance>1)return 71;
  }
  if(Balance||Flank(ERole::Lancer,1100)<=0||Flank(ERole::Brawler,190)!=0||
     Flank(ERole::Warden,900)!=0||Flank(ERole::Skirmisher,3400)!=0)return 71;
  for(int I=0;I<int(sizeof(Profiles)/sizeof(FProfile));I++){
   const auto Profile=Profiles[I];
   if(Profile.Reach<=0||Profile.Speed<=0||Warning(I)<.3f)return 72;
   for(int Step=0;Step<=100;Step++){
    const auto Move=Reposition(Profile.Role,float(Step)*.01f,1,0);
    const auto Reverse=Reposition(Profile.Role,float(Step)*.01f,1,1);
    if(Move.Pace<0||Move.Pace>1||Move.Side!=-Reverse.Side||
       (Profile.Role==ERole::Warden&&Move.Pace>0))return 72;
   }
  }
  if(Reposition(ERole::Gunner,.1f,1,0).Advance>=0||Reposition(ERole::Skirmisher,.95f,1,0).Advance<=0)return 72;
  if(Spacing(1,1,120)!=0||Spacing(1,2,120)<=0||Spacing(1,1,0)<1)return 73;
  for(int Wave=1;Wave<=20;Wave++){
   FPressure Budget;
   Budget.Reserve(ERole::Lancer,0);
   if(Budget.Available(ERole::Lancer,Wave)||!Budget.Available(ERole::Brawler,Wave))return 74;
   Budget.Reserve(ERole::Brawler,0);
   if(Budget.Available(ERole::Brawler,Wave))return 74;
   const int Limit=Wave<6?2:Wave<15?3:4;
   for(int I=0;I<Limit;I++){
    if(!Budget.Available(ERole::Gunner,Wave))return 74;
    Budget.Reserve(ERole::Gunner,.25f);
   }
   if(Budget.Available(ERole::Gunner,Wave)||!Budget.Available(ERole::Warden,Wave))return 74;
   FPressure Simultaneous;
   Simultaneous.Reserve(ERole::Gunner,0);
   if(Simultaneous.Available(ERole::Artillery,Wave))return 74;
  }
  if(Reposition(ERole::Medic,.7f,1,0).Pace!=0||Reposition(ERole::Medic,.2f,1,0).Advance>=0)return 75;
  if(Lead(1,4000)>.22f||Lead(1,650)<=0||Lead(4,800)!=0||Lead(20,1500)!=0)return 76;
  if(Warning(16)<=Warning(4)||Warning(19)<.7f||Warning(5)!=.8f)return 77;
  float Prev=0;
  for(int I=110;I>=0;I--){
   const float T=WarningPhase(I*.01f);
   if(T<Prev||T>1)return 78;
   Prev=T;
  }
  if(Prev!=1||WarningPhase(2)!=0)return 78;
  if(StepLift(1,0)!=0||StepLift(-1,1)!=0||StepLift(1,1)!=1)return 79;
  if(Bank(0,true)!=0||Bank(-1,true)!=-Bank(1,true)||Bank(1,true)<=Bank(1,false)||
     Smooth(-1)!=0||Smooth(2)!=1)return 80;
  return 0;
 }
}

#if defined(FLUX_TACTICS_STANDALONE)
int main(){return FluxTactics::CheckPolicies();}
#elif WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTacticsTest,"Flux.Arena.Tactics",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxTacticsTest::RunTest(const FString& Parameters)
{
 return TestEqual(TEXT("Tactics policy failure round, zero on success"),FluxTactics::CheckPolicies(),0);
}
#endif

