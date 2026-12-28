#include "Progress.h"
#include "Mentor.h"
#include "LighthouseRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxMentorTest,"Flux.Breadcrumbs.Mentor",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxMentorTest::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;
 TestTrue(TEXT("Fresh core"),FluxMentor::Route(*P,0).Node==0&&P->Learn(0));
 TestFalse(TEXT("Spell points do not count as core"),FluxMentor::Route(*P,0,false).Available());
 TestTrue(TEXT("School one from core"),FluxMentor::Route(*P,0).Presses==4);
 for(int I=0;I<4;++I)P->Kill();
 for(int Board=0;Board<4;++Board){
  const auto D=FluxMentor::Route(*P,Board);
  TestTrue(TEXT("Reach first art from every ordinary page"),
   D.Board==3&&D.Node==45&&D.Presses==3-Board&&D.Balance==1&&P->Requirement(D.Node).IsEmpty());
 }
 P->Equip(1);
 TestFalse(TEXT("Pistol cannot spend Kestrel points"),FluxMentor::Inspect(*P,3,0).Available());
 P->Equip(0);
 TestTrue(TEXT("Learn recommended skill"),P->Learn(45)&&!FluxMentor::Inspect(*P,3,0).Available());
 TestTrue(TEXT("Spend first spell point"),P->SpellLearn(P->SpellSlot(0),60)&&!FluxMentor::Route(*P,3).Available());
 P->EquipSpell(0,1);
 TestTrue(TEXT("First slot follows selection"),FluxMentor::Route(*P,3).Board==4);
 P->Level=10;
 TestTrue(TEXT("Doctrine acquired, replacements stay optional"),
  P->Learn(30)&&P->Requirement(31).IsEmpty()&&!FluxMentor::Inspect(*P,2,0).Available());
 P->Level=30;
 TestEqual(TEXT("Ignore replacement in favor of open row"),FluxMentor::Inspect(*P,2,0).Node,33);
 P->Level=300;
 for(int Board=0;Board<4;++Board){
  for(int N=0;N<24;++N){
   const auto D=FluxMentor::Inspect(*P,Board,0);
   if(!D.Available())break;
   TestTrue(TEXT("Suggested purchase succeeds"),P->Learn(D.Node)&&P->Points(15*Board)==D.Balance-1);
  }
  TestFalse(TEXT("No extra points advertised at cap"),FluxMentor::Inspect(*P,Board,0).Available());
 }
 BeaconGuide::Guide G;
 G.Sector(true,1,0,1);
 G.Sector(true,2,11,2,true);
 BeaconGuide::Frame S;S.Wave=2;S.Danger=true;
 G.Tick(S,.1f);
 TestTrue(TEXT("Silent during incoming fire"),G.Showing==BeaconGuide::Tip::None);
 S.Danger=false;
 for(int I=0;I<10;++I)G.Tick(S,.1f);
 TestTrue(TEXT("Final-kill loot noted when safe"),G.Showing==BeaconGuide::Tip::Find);
 G.Sector(true,4,40,6,true);
 TestTrue(TEXT("Expiry"),!G.Queue&&!G.Teaching(4));
 return true;
}
#endif
