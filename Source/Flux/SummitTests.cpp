#include "Summit.h"
#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSummitProgressTest,"Flux.Summit.Progress",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSummitProgressTest::RunTest(const FString&)
{
 using namespace SummitRules;
 // A true GVAS memory round trip. Do not open any world or storage backend.
 auto Reload=[](UFluxSave* Profile)->UFluxSave*{
  TArray<uint8> Bytes;
  if(!UGameplayStatics::SaveGameToMemory(Profile,Bytes))return nullptr;
  auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(Copy)Copy->Normalize();
  return Copy;
 };
 auto* P=NewObject<UFluxSave>();P->CampaignSeed=757;P->Wave=37;
 for(int Other:{0,2}){
  P->JourneyId=Other;
  if(!TestFalse(TEXT("Other journeys cannot enter"),Open(*P,0,0,1)))return false;
 }
 P->JourneyId=1;P->Level=120;
 P->PeakWins.Reset();P->PeakStars.Reset();
 P=Reload(P);
 if(!TestTrue(TEXT("Unpopulated legacy fields keep regular route"),P&&P->JourneyId==1&&P->PeakWins.Num()==3&&
  P->PeakStars.Num()==3&&P->Wave==37&&P->Owned.Contains(0)&&!Active(*P)&&!P->PeakCrest))return false;
 for(int Z=0;Z<3;++Z){
  const int Gun=Z==0?1:Z==1?2:0;
  P->Wave=(Z+1)*12;
  if(!TestFalse(TEXT("The final keep is never displaced"),Open(*P,Z,0,Gun)))return false;
  ++P->Wave;
  if(!TestTrue(TEXT("Gate opens the next sector"),CanEnter(*P,Z,0,Gun)&&!CanEnter(*P,Z,1,Gun)&&!Wear(*P,Z)))return false;
 }
 const int Claims=P->LastRewardedBossWave,Elite=P->EliteRewardWave;
 int Pools[3]{};
 P->Level=100000000;
 for(int Id=0;Id<P->GunCount();++Id){
  const int Row=Family(P->Gun(Id).Model);
  if(!Valid(Row)||Available(*P,Row,Id)!=(AuroraBook::Zone(Id)<0)||Available(*P,(Row+1)%3,Id))return TestTrue(TEXT("One source per model"),false);
  if(AuroraBook::Zone(Id)>=0&&Open(*P,Row,0,Id))return TestTrue(TEXT("A summit cannot grant an unearned dungeon weapon"),false);
  ++Pools[Row];
 }
 TestTrue(TEXT("All three sources populated"),Pools[0]>0&&Pools[1]>0&&Pools[2]>0);
 P->Level=120;
 if(!TestTrue(TEXT("Sign an eligible discovery"),Open(*P,1,0,2)&&!Open(*P,2,0,0)))return false;
 const auto First=Read(*P);
 P=Reload(P);
 if(!TestTrue(TEXT("Unfinished ticket retained"),P&&First.Match(*P)&&!P->PeakWins[1]))return false;
 FPrize Prize;
 if(!TestTrue(TEXT("One payout at grade five"),!FSummit::Settle(*P,First,4,Prize)&&FSummit::Settle(*P,First,3,Prize)&&
   P->Owned.Contains(2)&&!Prize.Duplicate&&P->Rarity(2)==5&&P->PeakStars[1]==2&&P->PeakWins[1]==1))return false;
 P=Reload(P);
 if(!TestTrue(TEXT("Win survives reopen and cannot pay again"),P&&!Active(*P)&&!FSummit::Settle(*P,First,3,Prize)&&
  P->PeakWins[1]==1&&P->Owned.Contains(2)&&P->Wave==37&&P->EliteRewardWave==Elite&&P->LastRewardedBossWave==Claims))return false;
 if(!TestTrue(TEXT("Crest, first upgrade and locked Apex"),Wear(*P,1)&&CanEnter(*P,1,1,2)&&!CanEnter(*P,1,2,2)))return false;
 for(int I=0;I<2;++I){
  if(!TestTrue(TEXT("Repeat the fight"),Open(*P,1,1,2)&&FSummit::Settle(*P,Read(*P),0,Prize)&&Prize.Duplicate))return false;
 }
 if(!TestTrue(TEXT("Polaris guaranteed at six"),P->Rarity(2)==9&&!P->PeakStars[1]&&P->PeakWins[1]==3&&P->PeakCrest==2))return false;
 P->PeakStars[1]=5;
 auto& Rig=P->Rolls[2];Rig.Favorite=true;Rig.Frame=2;Rig.Refinement=5;
 Rig.Primary=4;Rig.Secondary=6;Rig.FirstValue=26;Rig.SecondValue=18;
 P->GunXP[2]=MAX_int32-4;P->Alloy=MAX_int32-3;
 if(!TestTrue(TEXT("Cap without wrap"),Open(*P,1,2,2)&&FSummit::Settle(*P,Read(*P),3,Prize)&&
  Prize.Metal==3&&Prize.WeaponXP==4&&P->Alloy==MAX_int32&&P->GunXP[2]==MAX_int32&&P->PeakStars[1]==3))return false;
 P=Reload(P);
 if(!TestTrue(TEXT("Keep custom work through another checkpoint"),P&&P->PeakCrest==2&&P->Rolls[2].Favorite&&
  P->Rolls[2].Frame==2&&P->Rolls[2].Primary==4&&P->Rolls[2].Secondary==6&&P->Rolls[2].FirstValue==26&&P->Rolls[2].Refinement==5))return false;
 TestTrue(TEXT("Stale or malformed ticket never earns a win"),Open(*P,1,1,2));
 P->PeakAt=13;P->PeakCrest=3;P->PeakWins={-1,4};P->PeakStars={4,6,0,1};
 P->Normalize();
 if(!TestTrue(TEXT("Preserve valid other progress"),!P->PeakAt&&!P->PeakCrest&&!P->PeakStars[0]&&!P->PeakStars[1]&&
  P->PeakStars.Num()==3&&Wins(*P,1)==4&&P->Wave==37&&P->Owned.Contains(2)))return false;
 return TestTrue(TEXT("Resume normal four-room path"),Driftbound::Book(*P,2,2)&&!Open(*P,1,1,2));
}
#endif
