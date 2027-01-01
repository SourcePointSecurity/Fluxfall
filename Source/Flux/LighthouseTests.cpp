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
 // Reaching another operator in the same mode must never suppress their
 // first deployment tips. Reusing a deleted slot starts fresh as well.
 Journal J;
 Guide First;
 for(int Mode=0;Mode<FluxJourney::Count;++Mode){
  for(int Slot=0;Slot<FluxJourney::ProfilesPerMode;++Slot){
   J.Enter(First,Mode,true,1,0,1,2+Slot,Slot,111);
   TestTrue(TEXT("Weapon journal is keyed by both profile and mode"),!J.NewGun(2+Slot)&&J.NewGun(3+Slot));
   TestTrue(TEXT("Fresh slot"),First.Teaching(1)&&!First.Seen);
   First.Seen=Bit(Tip::Partner);
  }
 }
 for(int Mode=0;Mode<FluxJourney::Count;++Mode){
  for(int Slot=0;Slot<FluxJourney::ProfilesPerMode;++Slot){
   J.Enter(First,Mode,true,1,3,1,2+Slot,Slot,111);
   TestTrue(TEXT("Reloaded weapons stay with the current operator"),!J.NewGun(2+Slot)&&J.NewGun(3+Slot));
   TestTrue(TEXT("Visit retains own lesson state"),First.Seen==Bit(Tip::Partner));
   J.Enter(First,Mode,true,1,0,1,2,Slot,112);
   TestTrue(TEXT("Replacement gets lessons"),First.Teaching(1)&&!First.Seen);
  }
 }
 TestTrue(TEXT("Six nonoverlapping tabs"),Pages==6&&TabX(0)>500&&TabX(0)+TabWidth<TabX(1)&&TabY(2)+TabHeight<TabY(3));
 for(int A=0;A<Pages;++A)for(int B=A+1;B<Pages;++B)
  TestTrue(TEXT("Every tab owns its rectangle"),TabX(A)+TabWidth<TabX(B)||TabY(A)+TabHeight<TabY(B));
 TestTrue(TEXT("Original progress shortcut remains"),TabX(2)<=1060&&TabX(2)+TabWidth>1060&&TabY(2)<=60&&TabY(2)+TabHeight>60);
 for(int Rate:{20,30,60,90,120,240}){
  Frame S;S.Wave=1;S.Moving=S.Firing=S.Partner=S.CanCast=true;
  Guide Book;
  Book.Sector(true,1,0,1);
  auto Advance=[&](int Seconds){
   unsigned Saw=0;
   for(int I=0;I<Rate*Seconds;++I){
    Book.Tick(S,1.f/Rate);
    if(Book.Showing!=Tip::None)Saw|=Bit(Book.Showing);
   }
   return Saw;
  };
  S.Danger=true;
  TestEqual(TEXT("No partner or spell hints in danger"),Advance(6),0u);
  S.Danger=false;
  TestTrue(TEXT("Partner arrives before first spell prompt"),Advance(2)==Bit(Tip::Partner));
  TestTrue(TEXT("Spell input follows partner"),(Advance(7)&Bit(Tip::Spell))!=0);
  S.Cast=S.CanRecast=true;
  auto Cues=Advance(12);
  TestTrue(TEXT("Recast guidance follows a successful cast"),(Cues&Bit(Tip::Recast))!=0&&!(Cues&Bit(Tip::Spell)));
  S.Recast=true;
  TestEqual(TEXT("No repeat after first recast"),Advance(12),0u);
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
