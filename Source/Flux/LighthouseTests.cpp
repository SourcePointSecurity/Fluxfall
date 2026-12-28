#include "LighthouseRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLightGuideTest,"Flux.Lighthouse.FirstCampaign",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FLightGuideTest::RunTest(const FString&)
{
 using namespace BeaconGuide;
 for(int Rate:{20,30,60,90,120,240}){
  Guide G;
  G.Sector(true,1,0,1);
  Frame S;S.Wave=1;
  auto Tick=[&](float Seconds,Tip Wanted){
   bool Saw=false;
   for(int I=0;I<Rate*Seconds;++I){
    G.Tick(S,1.f/Rate);
    if(G.Showing==Wanted)Saw=true;
   }
   return Saw;
  };
  TestTrue(TEXT("First cue"),Tick(.1f,Tip::Walk));
  S.Moving=true;TestTrue(TEXT("Follow actual movement"),Tick(2,Tip::Aim));
  S.Firing=true;S.Danger=true;S.NewGun=true;
  TestFalse(TEXT("No automatic prompts during danger"),Tick(3,Tip::Find));
  S.Firing=false;S.Danger=false;
  TestTrue(TEXT("Unseen loot follows the contact"),Tick(3,Tip::Find));
  S.NewGun=false;S.Cast=true;
  TestTrue(TEXT("Mana in context"),Tick(8,Tip::Magic));
  S.Mark=true;TestTrue(TEXT("Weapon mark"),Tick(8,Tip::Mastery));
  S.Point=true;TestTrue(TEXT("Available skills"),Tick(8,Tip::Skill));
  S.Cache=true;TestTrue(TEXT("Learn what to collect"),Tick(8,Tip::Cache));
  G.Sector(true,1,2,1);TestFalse(TEXT("No repeated walk cue on retry"),Tick(6,Tip::Walk));
  G.Sector(true,4,0,1);S.Wave=4;G.Tick(S,.03f);
  TestTrue(TEXT("Sunset"),G.Showing==Tip::None);
 }
 Guide G;
 G.Sector(true,1,2,1);
 TestFalse(TEXT("Returning profiles receive no forced tips"),G.Fresh);
 Context C;Keys K;
 K.Title=true;
 TestTrue(TEXT("Review always available on title"),G.Input(C,K)&&G.Active());
 K={};K.Next=K.Prev=K.Mute=true;
 TestTrue(TEXT("Opposed directions do not toggle"),G.Input(C,K)&&!G.Page&&!G.Muted);
 K.Back=true;
 TestTrue(TEXT("One action to return"),G.Input(C,K)&&!G.Active());
 K={};K.Room=K.Letter=true;
 C.Ready=C.Settings=C.Menu=true;
 C.Lab=true;TestFalse(TEXT("Controller Lab retains Y"),G.Input(C,K));
 C.Lab=false;C.Practice=true;TestFalse(TEXT("No training collision"),G.Input(C,K));
 C.Practice=false;
 TestTrue(TEXT("Can open from Control Room"),G.Input(C,K)&&G.Room&&G.Active());
 return true;
}
#endif
