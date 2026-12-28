#include "Field.h"
#include "Wayfinder.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWayfinderTest,"Flux.Aperture.Wayfinder",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|
 EAutomationTestFlags::ProductFilter)
bool FFluxWayfinderTest::RunTest(const FString&)
{
 using namespace RouteCompass;
 FCursor C;
 TestFalse(TEXT("Held at entry"),C.Move(0,0,0.,-1.));
 C.Move(0,0,0.,0.);
 TestTrue(TEXT("Centred before first movement"),C.Move(0,0,0.,-.92)&&C.Row==Mastery);
 TestFalse(TEXT("No repeat above threshold"),C.Move(0,0,.81,0.));
 C.Move(0,1,0.,0.);
 C.Move(-1,0,0.,0.);
 TestTrue(TEXT("Left wraps dungeon destination"),C.Row==Dungeon&&C.Site==2);
 C.Move(0,1,0.,0.);C.Move(1,0,0.,0.);
 TestTrue(TEXT("Independent site positions"),C.Row==Summit&&C.Zone()==1&&C.Site==2);
 C.Go({Dungeon,0,RouteCompass::Visit});
 TestTrue(TEXT("Return to suggested site"),C.At({Dungeon,0,RouteCompass::Visit}));
 UFluxSave* P=NewObject<UFluxSave>();
 P->JourneyId=1;P->CampaignSeed=757;P->Wave=1;P->Level=1;
 P->PeakWins.Init(0,3);P->PeakStars.Init(0,3);P->DungeonStops.SetNum(3);
 const int Find=Driftbound::Scout(*P);
 const auto Fresh=FWayfinder::Profile(*P,Find);
 TestTrue(TEXT("Fresh Discovery"),Find>=0&&Suggest(Fresh).Row==Discovery&&Fresh.Accessible[0]&&!Fresh.Accessible[1]);
 TestTrue(TEXT("Fallback to Mastery"),Suggest(FWayfinder::Profile(*P,-1)).Row==Mastery);
 P->DungeonStops[0].Run=2;
 TestFalse(TEXT("No forged resume"),FWayfinder::Profile(*P,Find).Room[0]>0);
 P->DungeonStops[0].Run=1;P->DungeonStops[0].Chamber=2;P->DungeonStops[0].Cabinets=3;
 auto Rolled=Suggest(FWayfinder::Profile(*P,Find));
 TestTrue(TEXT("Parked room outranks a normal lead"),Rolled.Why==Resume&&Rolled.Site==0);
 P->Kills=10;
 TestTrue(TEXT("Claimable parcel is never spent on entry"),Suggest(FWayfinder::Profile(*P,Find)).Why==Claim&&P->ZenithPaid==0);
 P->DungeonStops[0]=FDungeonRecord{};
 int Scenarios=0;
 for(int Sector:{1,5,9,13,17,25,33,37,49,109}){
  P->Wave=Sector;P->TrekPaid=(Sector-1)/4;
  for(int Mask=0;Mask<8;++Mask)for(int Best=0;Best<8;++Best)for(bool Enhanced:{false,true}){
   P->Owned={0,1};P->DungeonAscended=0;
   for(int Z=0;Z<3;++Z){
    const bool Won=(Mask&(1<<Z))!=0;
    P->DungeonReceipts[Z]=Won?(Enhanced?2:1):0;
    if(Won)P->Owned.Add(AuroraBook::Weapon(Z));
    if(Won&&Enhanced)P->DungeonAscended|=1<<Z;
    P->PeakWins[Z]=(Best&(1<<Z))?3:0;P->PeakStars[Z]=P->PeakWins[Z]?1+Z:0;
   }
   P->ZenithRank=0;P->ZenithPaid=Rankbook::History(*P).Rank;
   const auto H=FWayfinder::Profile(*P,Find);
   const auto Choice=Suggest(H);
   const int Zone=Choice.Site;
   if(Zone<0||Zone>2||Choice.Row<0||Choice.Row>=Total||
      (Choice.Row==Dungeon&&!FDungeonTrail::Available(*P,Zone))||
      (Choice.Row==Summit&&!SummitRules::Unlocked(Sector,Zone))||
      (Choice.Why==Ascend&&(H.Stage[Zone]!=1||!P->DungeonReceipts[Zone]))||
      (Choice.Why==RouteCompass::Visit&&P->DungeonReceipts[Zone])||
      (Choice.Why==Climb&&P->PeakWins[Zone])){
    AddError(TEXT("Recommendation would route to an unavailable or already completed objective."));
    return false;
   }
   ++Scenarios;
  }
 }
 TestEqual(TEXT("Survey cases"),Scenarios,1280);
 TestTrue(TEXT("No route sign, entry, payout or milestone stored by inspection"),P->TrekHall==0&&P->PeakAt==0&&P->ZenithRank==0);
 return true;
}
#endif
