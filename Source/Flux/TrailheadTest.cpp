#include "Field.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTrailheadIndex,"Flux.Expedition.TripFinder.Index",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxTrailheadIndex::RunTest(const FString&)
{
 using namespace Trailhead;
 auto* P=NewObject<UFluxSave>();
 P->JourneyId=1;P->CampaignSeed=758;P->Wave=1;P->Owned={0,1};P->Equipped=0;
 P->TrekRepair();
 FWayfinder Atlas;
 FStops Trips;
 auto Inspect=[&](){
  Atlas.Survey=FWayfinder::Profile(*P,Driftbound::Scout(*P));
  Atlas.Hub.Gear=CompassDesk::Read(*P);
  for(int I=0;I<3;++I)Atlas.Offers[I]=FSummit::Suggest(*P,I);
  return FTrailhead::Inspect(Atlas,*P,Trips);
 };
 // An older profile can have a mix of dormant arrays and stale notices.
 P->DungeonStops.Reset();P->DungeonReceipts.Reset();P->PeakStars.Reset();P->PeakWins.Reset();
 P->ConfluenceBook.Reset();P->RedoubtRun.Reset();P->RedoubtMedals.Reset();P->EstuaryWins.Reset();
 P->EstuaryStamp=21;P->EstuaryGun=1;P->EstuaryParcel=1;
 auto Fresh=Inspect();
 if(!TestTrue(TEXT("Only three valid desks on the first unsigned sector"),
   Fresh.Count==3&&Fresh.Find({Confluence::Basin})>=0&&Fresh.Find({Confluence::Vault,0})>=0&&
   Fresh.Find({Score})>=0&&!Trips.Chest&&!Trips.Bonus.Live))return false;
 TestTrue(TEXT("Viewing does not repair or pay missing state"),P->DungeonStops.IsEmpty()&&P->PeakStars.IsEmpty()&&
    P->ConfluenceBook.IsEmpty()&&P->RedoubtRun.IsEmpty()&&P->EstuaryStamp==21&&!P->ZenithPaid);
 P->Wave=5;P->Level=60;P->TrekPaid=1;
 P->DungeonStops.SetNum(3);P->DungeonStops[1].Run=2;
 P->ConfluenceBook.Add(1);P->RedoubtRun.Add(7);
 auto Legacy=Inspect();
 TestTrue(TEXT("Mismatched tickets do not appear as live saves"),!Trips.Chest&&!Trips.Wave&&!Trips.Room&&
  !Atlas.Survey.Room[1]&&Trips.Act<0&&!Trips.Voyage&&Legacy.Find({Confluence::Vault,1})>=0&&
  Legacy.Find({Confluence::Vault,2})<0&&Legacy.Find({Confluence::Peak,0})<0);
 TestTrue(TEXT("Truncated ledgers ignored without modifications"),P->ConfluenceBook.Num()==1&&P->RedoubtRun.Num()==1);
 P->Wave=37;P->TrekPaid=9;P->Kills=1000;P->Level=220;
 P->PeakWins.Init(1,3);P->PeakStars={1,5,0};
 P->DungeonStops[1].Run=1;
 P->ConfluenceBook.Reset();Confluence::Repair(*P);
 P->EstuaryParcel=0;EstuaryBook::Repair(*P);
 if(!TestTrue(TEXT("Bank a real chest"),EstuaryBook::Lock(*P,EstuaryBook::Enter(*P,2),false)))return false;
 const auto Survey=Inspect();
 const int I=Survey.Find({Confluence::Peak,1}),J=Survey.Find({Confluence::Vault,1});
 TestTrue(TEXT("Ranks, chests, saved rooms and Polaris merge into a complete list"),
    Survey.Count==Capacity&&Survey.Row[0].Claim&&Trips.Chest&&I>=0&&J>=0&&Survey.Row[I].Close&&
    Survey.Row[J].Resume&&Survey.Row[J].Priority()<Survey.Row[I].Priority()&&Survey.Row[I].Stamp==EStamp::Start);
 const auto Before=P->ConfluenceBook;
 const int Id=P->EstuaryGun,Metal=P->Alloy;
 const auto Again=Inspect();
 TestTrue(TEXT("No duplicate destinations or changed inventory"),Again.Find({Confluence::Peak,1})==I&&
   Again.Count==Capacity&&P->EstuaryGun==Id&&P->Alloy==Metal&&P->ConfluenceBook==Before&&P->ZenithPaid==0);
 P->PeakAt=P->Wave;
 TestEqual(TEXT("Active Summit blocks access"),Inspect().Count,0);
 P->PeakAt=0;P->Wave=38;
 TestEqual(TEXT("Non-junction sector blocks access"),Inspect().Count,0);
 P->Wave=37;P->CampaignSeed=0;
 TestEqual(TEXT("Missing owner blocks access"),Inspect().Count,0);
 P->CampaignSeed=758;P->JourneyId=0;
 TestEqual(TEXT("Other modes never get Expedition trips"),Inspect().Count,0);
 FCursor C;
 C.Read({},3);
 FKeys K;K.Down=K.Accept=true;
 TestTrue(TEXT("Mixed input cannot inspect or navigate"),C.Read(K,3)==EMove::Wait&&C.Row==0);
 K.Down=false;
 TestTrue(TEXT("Held accept is inert"),C.Read(K,3)==EMove::Wait);
 K.Back=true;
 TestTrue(TEXT("Back wins even during release fence"),C.Read(K,3)==EMove::Return);
 TestTrue(TEXT("Score goals account for room minimums and score increments"),
  Target(0,true)==600&&Target(0,false)==500&&Target(925,true)==950&&Target(775,false)==800);
 return true;
}
#endif
