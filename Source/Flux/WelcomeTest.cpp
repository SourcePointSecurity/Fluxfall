#include "LighthouseRules.h"
#if defined(FLUX_WELCOME_STANDALONE) || WITH_DEV_AUTOMATION_TESTS

namespace WelcomeChecks
{
 // Exercise one guide over repeated mode changes, including a practice trip
 // and a last-kill find. No world, device or storage access is required.
 static int SwitchProfiles(int Hz,int Extra)
 {
  using namespace BeaconGuide;
  using namespace FluxJourney;
  Guide Book;
  Journal Lessons;
  const float Dt=1.f/float(Hz);
  Lessons.Enter(Book,Campaign,true,16,270,20,4+Extra);
  if(!Book.Started||Book.Teaching(1)||Lessons.NewGun(4+Extra))return __LINE__;
  Lessons.Enter(Book,Expedition,true,1,0,1,2);
  if(!Book.Teaching(1)||Book.Seen||Book.Queue||Lessons.NewGun(2))return __LINE__;
  Frame S;
  S.Wave=1;S.Moving=S.Firing=true;S.NewGun=Lessons.NewGun(3);S.Danger=true;
  Book.Tick(S,Dt);
  const unsigned Used=Bit(Tip::Walk)|Bit(Tip::Aim);
  if(Book.Seen!=Used||Book.Queue!=Bit(Tip::Find)||Book.Showing!=Tip::None)return __LINE__;

  Context C;Keys K;
  K.Title=true;
  if(!Book.Input(C,K)||!Book.Active())return __LINE__;
  K={};K.Mute=true;
  if(!Book.Input(C,K)||!Book.Muted)return __LINE__;
  Lessons.Enter(Book,Swarm,true,1,0,1,8+Extra);
  if(Book.Active()||!Book.Fresh||!Book.Muted||Book.Seen||Book.Queue)return __LINE__;
  if(Lessons.NewGun(8+Extra)||!Lessons.NewGun(9+Extra))return __LINE__;
  Lessons.Enter(Book,Campaign,false,1,0,1,100);
  Lessons.Enter(Book,-1,true,1,0,1,100);
  if(Lessons.Active!=Swarm||Book.Teaching(1)||!Lessons.NewGun(9+Extra))return __LINE__;
  Lessons.Enter(Book,Campaign,true,16,270,20,4+Extra);
  if(Book.Fresh||!Book.Muted||Book.Seen||Book.Queue||Lessons.NewGun(4+Extra))return __LINE__;

  Lessons.Enter(Book,Expedition,true,2,14,2,3);
  if(!Book.Fresh||!Book.Muted||Book.Seen!=Used||Book.Queue!=Bit(Tip::Find)||Lessons.NewGun(3))return __LINE__;
  K={};K.Title=true;Book.Input(C,K);
  K={};K.Mute=true;Book.Input(C,K);
  K={};K.Back=true;Book.Input(C,K);
  if(!Book.Teaching(2)||Book.Active())return __LINE__;
  S={};S.Wave=2;
  Book.Tick(S,Dt);
  if(Book.Showing!=Tip::Find)return __LINE__;
  for(int I=0;I<6*Hz;++I)Book.Tick(S,Dt);
  if(!(Book.Seen&Bit(Tip::Find)))return __LINE__;
  // A find during sector transition is recoverable only in its own mode.
  Lessons.Enter(Book,Swarm,true,2,1,1,9+Extra);
  if(!Book.Teaching(2)||Book.Seen||Book.Queue!=Bit(Tip::Find))return __LINE__;
  Lessons.Enter(Book,Expedition,true,3,27,3,4);
  if(Book.Seen!=(Used|Bit(Tip::Find))||Book.Queue||!Book.Teaching(3))return __LINE__;
  Lessons.Enter(Book,Expedition,true,4,40,4,5);
  if(Book.Teaching(4)||Book.Queue)return __LINE__;
  return 0;
 }
}

#if defined(FLUX_WELCOME_STANDALONE)
#include <cstdio>
int main()
{
 const int Rates[]={20,30,60,90,120,240};
 int N=0;
 for(int Hz:Rates)for(int Extra=0;Extra<64;++Extra){
  const int Error=WelcomeChecks::SwitchProfiles(Hz,Extra);
  if(Error){std::printf("FAIL line %d at %d Hz, inventory delta %d\n",Error,Hz,Extra);return 1;}
  ++N;
 }
 std::printf("PASS %d same-guide scenarios at 20, 30, 60, 90, 120 and 240 Hz\n",N);
 return 0;
}
#else
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWelcomeTest,"Flux.Lighthouse.JourneySwitch",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWelcomeTest::RunTest(const FString&)
{
 for(int Hz:{20,30,60,90,120,240})
  TestEqual(FString::Printf(TEXT("Guide state, profile switch and mute at %d Hz (failure line)"),Hz),
   WelcomeChecks::SwitchProfiles(Hz,7),0);
 return true;
}
#endif
#endif
