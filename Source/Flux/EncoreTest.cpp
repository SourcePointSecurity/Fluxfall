#include "Encore.h"
#include "StrongholdRules.h"
#if defined(FLUX_ENCORE_STANDALONE) || WITH_DEV_AUTOMATION_TESTS
namespace EncoreChecks
{
 static int Sequence(int Hz,int Seals,int Tier)
 {
  using namespace WardenEncore;
  FWindow Award;
  const float HP=1000.f*Tempest::Rules(Tier).WardenHP;
  Driftbound::FChallenge Guard;
  if(Award.Commit(20,EAction::Spell,true,true))return __LINE__;
  Award.Opened(0,false);
  if(Award.Read(20)!=EStage::Inactive)return __LINE__;
  if(!Guard.Try(Driftbound::Distance,true,Seals,0))return __LINE__;
  Award.Opened(0,true);
  for(int I=0;I<7*Hz;++I){
   const float Now=float(I)/float(Hz);
   if(Guard.Try(Driftbound::Distance,true,Seals,Now))Award.Opened(Now,true);
   if(Award.Read(Now)!=EStage::Waiting||Award.Commit(Now,EAction::Spell,true,true))return __LINE__;
   if(Award.Spend(Now,true,Guard.OpenUntil,Seals,Tier,HP,HP,0,5)!=0)return __LINE__;
  }
  if(Award.Read(7)!=EStage::Ready||Award.Commit(7,EAction::None,true,true)||
     Award.Commit(7,EAction::Spell,true,true,true)||Award.Commit(7,EAction::Spell,true,false)||
     Award.Commit(7,EAction::ManualNova,false,true))return __LINE__;
  if(!Award.Commit(7,EAction::ManualNova,true,true)||Award.Commit(7,EAction::Spell,true,true))return __LINE__;
  // Let the window close. The charge must persist without granting a free break.
  const float Later=Guard.OpenUntil+20.f;
  if(Award.Spend(Later,true,Guard.OpenUntil,Seals,Tier,HP,HP,0,1)!=0||
     Award.Read(Later)!=EStage::Charged||Guard.Scale(Later)!=.85f)return __LINE__;
  if(!Guard.Try(Driftbound::Precision,true,Seals,Later))return __LINE__;
  if(Award.Spend(Later,false,Guard.OpenUntil,Seals,Tier,HP,HP,0,1)!=0||
     Award.Spend(Later,true,Guard.OpenUntil,Seals,Tier,HP,HP,0,0)!=0||
     Award.Spend(Later,true,Guard.OpenUntil,Seals,Tier,HP,HP,HP-1,1)!=0)return __LINE__;
  const float Extra=Award.Spend(Later,true,Guard.OpenUntil,Seals,Tier,HP,HP,0,.01f);
  if(std::abs(Extra-(80+10*Seals))>.001f||!Award.SpentOnce||Award.Read(Later)!=EStage::Waiting)return __LINE__;
  for(int I=0;I<24;++I)if(Award.Spend(Later,true,Guard.OpenUntil,Seals,Tier,HP,HP,0,1)!=0)return __LINE__;
  const float Next=Later+7.f;
  if(!Award.Commit(Next,EAction::Spell,true,true))return __LINE__;
  if(Award.Spend(Next,true,Next+1,Seals,Tier,HP*.5f+1,HP,HP*.5f,.25f)!=.75f)return __LINE__;
  Award=FWindow{};
  if(Award.Loaded||Award.SpentOnce||Award.Read(Next)!=EStage::Inactive)return __LINE__;
  return 0;
 }
}

#if defined(FLUX_ENCORE_STANDALONE)
#include <cstdio>
int main()
{
 constexpr int Rates[]={20,30,60,90,120,240};
 int Count=0;
 for(int Hz:Rates)for(int Seals=0;Seals<=3;++Seals)for(int Tier=0;Tier<=Tempest::TierCount;++Tier){
  const int Error=EncoreChecks::Sequence(Hz,Seals,Tier);
  if(Error){std::printf("FAIL line %d at %d Hz, seals %d tier %d\n",Error,Hz,Seals,Tier);return 1;}
  ++Count;
 }
 std::printf("PASS %d Encore gate, timing and Tempest checks\n",Count);
 return 0;
}
#else
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxEncoreWindowTest,"Flux.Expedition.Encore.GuardAndSpend",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxEncoreWindowTest::RunTest(const FString&)
{
 for(int Hz:{20,30,60,90,120,240})for(int Seals=0;Seals<=3;++Seals)for(int Tier=0;Tier<=Tempest::TierCount;++Tier)
  TestEqual(FString::Printf(TEXT("Encore at %d Hz, %d seals, Tempest %d (failure line)"),Hz,Seals,Tier),
   EncoreChecks::Sequence(Hz,Seals,Tier),0);
 return true;
}
#endif
#endif
