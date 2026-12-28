#include "Field.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCompassGuide,"Flux.Compass.Departures",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxCompassGuide::RunTest(const FString&)
{
 auto* P=NewObject<UFluxSave>();
 P->JourneyId=1;P->Wave=1;P->CampaignSeed=757;
 P->TrekRepair();PassageBook::Repair(*P);RedoubtBank::Repair(*P);
 const auto Start=CompassDesk::Read(*P);
 TestTrue(TEXT("First keep required for both short trips"),!Start.DefenseOpen&&!Start.PartsOpen);
 TestTrue(TEXT("First solo dungeon is a separate choice"),FDungeonTrail::Available(*P,0));
 for(int Keep=0;Keep<9;++Keep){
  const int Gun=Driftbound::Scout(*P);
  if(!TestTrue(TEXT("Book an unsigned keep"),Driftbound::Book(*P,Gun>=0?Driftbound::Collection:Driftbound::Temper,
    Gun>=0?Gun:P->Equipped)))return false;
  for(int I=0;I<3;++I){
   TestTrue(TEXT("Signed sector cannot reach the gear desk"),!SummitRules::Junction(*P));
   Driftbound::Record(*P,true);P->Advance();
  }
  int Gain=0,Metal=0;bool Fresh=false;
  const int Id=P->TrekPay(Gain,Metal,Fresh);
  if(!TestTrue(TEXT("Real keep settlement"),Id>=0&&P->Owned.Contains(Id)&&Gain>0&&P->TrekPaid==Keep+1))return false;
  P->Advance();P->TrekRepair();
  const auto G=CompassDesk::Read(*P);
  TestTrue(TEXT("Open from first cleared keep"),G.DefenseOpen&&G.PartsOpen&&SummitRules::Junction(*P));
  for(int Z=0;Z<3;++Z){
   TestTrue(TEXT("Keep gate and activity gate agree"),SummitRules::Unlocked(P->Wave,Z)==(Keep+1>=3*(Z+1)));
  }
 }
 SummitRules::FPrize Prize;
 if(!TestTrue(TEXT("Third chapter opens the Loom, initially Standard"),
  !SummitRules::Open(*P,2,1,0)&&SummitRules::Open(*P,2,0,0)))return false;
 const auto Order=SummitRules::Read(*P);
 const int Before=P->GunXP[0];
 TestTrue(TEXT("Single deposit and no extra sector"),FSummit::Settle(*P,Order,3,Prize)&&
   !FSummit::Settle(*P,Order,3,Prize)&&P->GunXP[0]>Before&&P->PeakWins[2]==1&&P->Wave==37);
 RedoubtBank::FPass Hold;
 if(!TestTrue(TEXT("Reserve a short defense and independent armor order"),RedoubtBank::Sign(*P,0,6,0,Hold)&&
     PassageBook::Sign(*P,1,8,1)))return false;
 auto Ticket=PassageBook::Read(*P);
 if(!TestTrue(TEXT("Reach saved armor order"),PassageBook::Stamp(*P,Ticket,7500,false,false)&&
    PassageBook::Stamp(*P,Ticket,9100,false,false)))return false;
 P->InlayBag=1<<8;P->InlayPin=9;
 const auto Peek=CompassDesk::Read(*P);
 TestTrue(TEXT("Part found elsewhere resolves to actual alternative"),Peek.Room==3&&Peek.Target==9&&
  Peek.Target==PassageBook::Quote(*P,Ticket).Part&&Peek.Missing==23);
 TestTrue(TEXT("Reading twice never commits, changes focus or withdraws a reward"),
  CompassDesk::Read(*P).Wave==1&&Peek.Length==6&&Peek.Gun==0&&Hold.Matches(*P)&&Ticket.Current(*P));
 P->InlayBag=PassageBook::Full;
 const auto Full=CompassDesk::Read(*P);
 TestTrue(TEXT("No missing part promised after set completion"),Full.Target==-1&&!Full.Missing);
 P->PassageSeed++;P->RedoubtSerial++;
 const auto Invalid=CompassDesk::Read(*P);
 TestTrue(TEXT("A mismatched save never shows a phantom checkpoint"),Invalid.Room==0&&!Invalid.Wave&&Invalid.Gun<0);
 for(int I=0;I<Departure::Count;++I)
  for(int J=0;J<Departure::Choices(I);++J){
   CompassDesk::FMap Tip{I,J};
   TestTrue(TEXT("A label belongs to one unlocked option"),Tip.PointsTo(I,J,false)&&
    !Tip.PointsTo(I,J,true)&&!Tip.PointsTo(I,J+1,false)&&!Tip.PointsTo(I+1,J,false));
  }
 return true;
}
#endif
