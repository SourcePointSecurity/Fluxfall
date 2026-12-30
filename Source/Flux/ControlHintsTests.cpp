#include "ControlHints.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "HudLayout.h"
#include "Misc/AutomationTest.h"

// These cases must stay independent of a level, a player profile and hardware.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxControlHintCoverage,"Flux.Hud.ControlHints",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxControlHintCoverage::RunTest(const FString&)
{
 using ControlHints::Resolve;
 const auto Start=Resolve(1,1,false,false,false,false,false,false,false,false);
 const auto Strike=Resolve(1,7,false,false,false,false,false,false,false,false);
 const auto Bank=Resolve(1,13,false,false,false,false,false,false,false,false);
 const auto Air=Resolve(1,7,false,false,false,false,false,true,false,false);
 const auto Busy=Resolve(1,7,false,false,false,false,false,false,true,false);
 const auto Battle=Resolve(2,18,false,false,false,false,false,false,true,false);
 const auto Safe=Resolve(2,18,false,false,false,false,true,false,false,false);
 const auto Muted=Resolve(1,1,true,false,false,false,false,false,false,false);
 const auto Compact=Resolve(1,7,false,false,false,true,false,false,false,false);
 const auto Loan=Resolve(2,18,true,false,true,false,false,false,false,false);
 const auto Reading=Resolve(4,21,false,true,false,true,false,false,true,false);
 const auto Upgraded=Resolve(4,24,false,false,false,true,false,false,true,true);
 if(!TestTrue(TEXT("First controls"),Start.Reference&&Start.Weapon&&!Start.Melee&&!Start.Paths)||
    !TestTrue(TEXT("Melee coach"),Strike.Quiet&&Strike.Melee&&!Strike.Paths)||
    !TestTrue(TEXT("Path coach"),Bank.Quiet&&!Bank.Melee&&Bank.Paths)||
    !TestTrue(TEXT("Air cue takes precedence"),Air.Air&&!Air.Melee&&!Air.Paths)||
    !TestTrue(TEXT("No extra prompt during an action"),!Busy.Melee&&!Busy.Paths)||
    !TestTrue(TEXT("Quiet under fire"),Battle.Quiet&&!Battle.Weapon&&!Battle.Paths&&!Battle.Melee)||
    !TestTrue(TEXT("Restore between waves"),Safe.Reference&&Safe.Weapon&&Safe.Paths)||
    !TestTrue(TEXT("Muted lessons"),Muted.Quiet&&!Muted.Paths&&!Muted.Melee)||
    !TestTrue(TEXT("Compact setting"),Compact.Quiet&&!Compact.Melee&&!Compact.Paths)||
    !TestTrue(TEXT("Practice controls"),Loan.Reference&&Loan.Paths&&Loan.Weapon)||
    !TestTrue(TEXT("Preserve lessons"),Reading.Reference&&CampaignHud::Help(1,true,true,true)==1.f)||
    !TestTrue(TEXT("Show new equipment"),Upgraded.Quiet&&Upgraded.Weapon)||
    !TestTrue(TEXT("Aim Fade option"),CampaignHud::Help(1,true,true,false)==0.f&&CampaignHud::Help(1,false,true,false)==1.f))
   return false;
 int32 Layouts=0;
 for(float Height:{720.f,800.f,960.f,1024.f,1200.f})for(int M=0;M<16;++M){
  const bool Song=(M&1)!=0,Note=(M&2)!=0,Receipt=(M&4)!=0,Centre=(M&8)!=0;
  const auto B=ControlHints::Place(Height,Song,Note,Receipt,Centre);
  const float Top=B.Base-(B.Inline?34.f:126.f);
  if(B.Base>Height-137||Top<Height*.5f+94||(Song&&B.Base>Height-169)||
     (Note&&B.Base>Height-207&&Top<Height-171)||
     (Receipt&&B.Base>Height*.5f+152&&Top<Height*.5f+189)||
     (Centre&&Top<Height*.5f+118)||(M&&!B.Inline)){
   AddError(FString::Printf(TEXT("Path bank overlaps another panel at H %.1f, set %d"),Height,M));return false;
  }
  ++Layouts;
 }
 return TestEqual(TEXT("HUD layout combinations"),Layouts,80);
}
#endif
