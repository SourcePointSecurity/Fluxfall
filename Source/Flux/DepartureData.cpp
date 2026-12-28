#include "Wayfinder.h"
#include "Field.h"
#include "Campaign.h"

namespace Departure
{
static int Map(int Row){
 switch(Row){
 case RouteCompass::Dungeon:return Caverns;
 case RouteCompass::Summit:return Summits;
 case RouteCompass::Scored:return Scoring;
 case RouteCompass::Parcels:return Rewards;
 default:return Keeps;
 }
}
static const TCHAR* Goal(int Task){
 const TCHAR* Jobs[]={TEXT("Foes defeated"),TEXT("Keeps cleared"),TEXT("Different dungeons"),
  TEXT("Different Summits"),TEXT("Different sites"),TEXT("Second traits"),TEXT("Summit wins")};
 return Task<0||Task>=7?TEXT("Progress"):Jobs[Task];
}
}

void FDepartures::Read(const FWayfinder& Atlas,const AField& F)
{
 using namespace Departure;
 const auto& P=*F.P;
 const auto& S=Atlas.Survey;
 const auto& Journey=S.Journey;
 const bool Chest=EstuaryBook::Ready(P);
 const bool Resume=BeaconBook::ValidTrip(P);
 const int Act=FOperaTravel::Checkpoint(P);
 Pick=Act==4?Theatre:Chest?Wetlands:Journey.Rank>Journey.Paid?Rewards:
  Resume?Lantern:Act>=0?Theatre:Map(Atlas.Tip.Row);
 PickOption=Pick==Keeps?int(Atlas.Tip.Row==RouteCompass::Mastery):
  (Pick==Caverns||Pick==Summits)?Atlas.Tip.Site:0;
 Gear=CompassDesk::Read(P);
 if(P.ReadOnly()&&!Gear.Room)PartsLine=FString::Printf(TEXT("%d / 24 armor pieces collected."),24-Gear.Missing);
 else if(!Gear.PartsOpen)PartsLine=TEXT("Clear one keep to choose an armor piece.");
 else if(Gear.Room){
  const TCHAR* Stage=Gear.Room==3?TEXT("Chest ready"):Gear.Room==2?TEXT("Resume duel"):TEXT("Resume route");
  PartsLine=FString::Printf(TEXT("%s    /    %s"),Stage,*FPassageTravel::Part(Gear.Target));
 }else if(!Gear.Missing)PartsLine=TEXT("All sets complete. Train a gun for a bonus.");
 else PartsLine=FString::Printf(TEXT("Up / Down picks a missing armor piece    /    %d left"),Gear.Missing);
 if(P.ReadOnly()&&!Gear.Wave)DefenseLine=TEXT("No saved defense.");
 else if(!Gear.DefenseOpen)DefenseLine=TEXT("Clear one keep to target a gun in 6 or 18 waves.");
 else if(Gear.Wave)DefenseLine=FString::Printf(TEXT("Resume wave %d / %d    /    %s"),Gear.Wave,Gear.Length,P.Gun(Gear.Gun).Name);
 else DefenseLine=TEXT("LB RB / Q E    Pick a gun. Finish 6 or 18 waves.");
 const TCHAR* Names[]={TEXT("Keep contracts"),TEXT("Solo dungeons"),TEXT("Summits"),
  TEXT("The Last Signal"),TEXT("Hanging Estuary"),TEXT("Flooded Theatre"),
  TEXT("Scored keep"),TEXT("Journey ranks"),TEXT("Loadouts")};
 for(int I=0;I<Departure::Count;++I){
  Cards[I]={};Cards[I].Name=Names[I];Cards[I].Button=TEXT("Open details");
 }
 {
  auto& D=Cards[Keeps];
  const bool Train=Nav.Slot[Keeps]!=0;
  const int Lane=Train?Driftbound::Temper:Driftbound::Collection;
  const int Id=F.Trek.Target(P,Lane);
  D.Title=Train?TEXT("Mastery"):TEXT("Discovery");
  D.State=FString::Printf(TEXT("%s    /    %d of 3"),*D.Title,1+Driftbound::Leg(P.Wave));
  D.Action=FString::Printf(TEXT("3 districts, then %s."),FluxRun::Name(F.Trek.Boss(Lane)));
  D.Advice=Train?TEXT("Pick your gun at the contract desk."):S.HaveFind?
   TEXT("An early find can earn another gun."):F.Trek.Reserve.Count?
   TEXT("On Discovery, press Left for Reserve."):TEXT("No new guns at your current level.");
  D.Prize=FString::Printf(TEXT("%s  /  Epic or better"),P.Gun(Id).Name);
  D.Detail=!Train&&!S.HaveFind?FString(TEXT("Also up to 100 XP per active spell")):
   FString::Printf(TEXT("%d to %d gun XP and 25 to 70 Alloy"),Driftbound::XP(Lane,0),Driftbound::XP(Lane,3));
  D.Button=TEXT("Highlight contract");
 }
 {
  auto& D=Cards[Caverns];
  const int Z=Nav.Slot[Caverns];
  const int Step=S.Stage[Z],Room=S.Room[Z];
  D.Locked=!S.Accessible[Z];D.Ready=!D.Locked&&Room>0;
  D.Title=AuroraBook::Site(Z);
  D.State=D.Locked?FString::Printf(TEXT("Locked   /   Site %d"),Z+1):D.Ready?FString::Printf(TEXT("Resume room %d / 3"),Room):
   Step?TEXT("Replay"):TEXT("First clear");
  D.Action=D.Locked?FString::Printf(TEXT("Reach sector %d to enter."),Z*4+1):
   FString::Printf(TEXT("Room %d of 3. Each gate saves."),Room?Room:1);
  D.Advice=D.Locked&&Z>0?FString::Printf(TEXT("Or clear %s."),AuroraBook::Site(Z-1)):TEXT("Beat the boss and cross the exit.");
  D.Prize=FString::Printf(TEXT("%s   /   %s"),P.Gun(AuroraBook::Weapon(Z)).Name,AuroraBook::Perk(Z,Step>0));
  D.Detail=!Step?TEXT("First win grants a signature gun."):Step==1?
   TEXT("New trait on Veteran or 3 caches."):TEXT("Both traits earned. Train on replays.");
 }
 {
  auto& D=Cards[Summits];
  const int Z=Nav.Slot[Summits],Wins=S.Wins[Z];
  const TCHAR* const Peaks[]={TEXT("Salt Cathedral"),TEXT("Hollow Dynamo"),TEXT("Celestial Loom")};
  D.Locked=!SummitRules::Unlocked(P.Wave,Z);
  D.Title=Peaks[Z];
  D.State=D.Locked?FString::Printf(TEXT("Opens at sector %d"),RouteCompass::FirstSector(Z)):
   FString::Printf(TEXT("Polaris    %d / 6"),S.Stars[Z]);
  D.Action=D.Locked?FString::Printf(TEXT("Finish chapter %d to enter."),Z+1):
   FString::Printf(TEXT("Wins   %d    /    %s"),Wins,FluxRun::Name(33+Z));
  D.Advice=D.Locked?FString::Printf(TEXT("%d of %d keeps complete."),(P.Wave-1)/4,3*(Z+1)):
   Wins?TEXT("Tandem pairs you with two allies."):TEXT("Light all three seals for a bonus.");
  D.Prize=Atlas.Offers[Z]>=0?P.Gun(Atlas.Offers[Z]).Name:TEXT("Choose your target gun");
  D.Detail=TEXT("Six steps secure Polaris or better.");
 }
 {
  auto& D=Cards[Lantern];
  D.Locked=!BeaconBook::Available(P.JourneyId,P.Wave);
  D.Ready=Resume;
  int Frame=Resume?P.BeaconPick-1:0;
  if(!Resume)for(int I=0;I<3;++I)if(!BeaconBook::Has(P,I)){Frame=I;break;}
  D.State=D.Locked?TEXT("Opens at sector 5"):Resume?TEXT("Resume voyage"):TEXT("Four floors");
  D.Title=Resume?FString::Printf(TEXT("Resume floor %d of 4"),P.BeaconStep+1):FString(TEXT("Lighthouse ascent"));
  D.Action=D.Locked?TEXT("Clear one keep to reach sector 5."):TEXT("Silence the bells. Defeat Palinor.");
  D.Advice=Resume?TEXT("Keep your frame and difficulty."):TEXT("Each cleared floor is a checkpoint.");
  D.Prize=FString::Printf(TEXT("%s   /   %s"),BeaconBook::Name(Frame),BeaconBook::ClassName(Frame));
  D.Detail=BeaconBook::Has(P,Frame)?TEXT("Replay to improve your weapon."):TEXT("Win the voyage for a weapon frame.");
 }
 {
  auto& D=Cards[Wetlands];
  const bool Done=P.EstuaryPaid==7;
  int I=Chest?P.EstuaryParcel-1:0;
  while(!Chest&&I<2&&(P.EstuaryPaid&EstuaryBook::Bit(I)))++I;
  const int Id=Done?INDEX_NONE:Chest?P.EstuaryGun:EstuaryBook::Focus(P,I);
  D.State=Chest?TEXT("Chest saved"):Done?TEXT("Start a new circuit"):
   FString::Printf(TEXT("%d / 3 chests"),EstuaryBook::Total(P.EstuaryPaid));
  D.Ready=Chest;
  D.Title=Chest?TEXT("Return to your chest"):Done?TEXT("Circuit complete"):TEXT("Three wardens");
  D.Action=Chest?TEXT("Your chest is waiting at the marker."):Done?
   TEXT("Choose a fresh circuit at the desk."):TEXT("Pick a path and hunt its warden.");
  D.Advice=Chest?TEXT("Visit the gold marker to collect."):TEXT("Each path pays once per circuit.");
  D.Prize=Id>=0?P.Gun(Id).Name:TEXT("Three new offers");
  D.Detail=Done?TEXT("Album and victories carry over."):TEXT("Earn gun XP and Alloy with the chest.");
 }
 {
  auto& D=Cards[Theatre];
  D.Locked=!FOperaTravel::Unlocked(P);
  D.Ready=!D.Locked&&Act>=0;
  D.State=D.Locked?TEXT("Opens at sector 5"):Act==4?TEXT("Chest saved"):Act>=0?TEXT("Resume performance"):TEXT("Opening act");
  D.Title=D.Locked||Act<0?FString(TEXT("Flooded Theatre")):Act==4?TEXT("Claim your chest"):
   Act==3?TEXT("Return to the boss"):FString::Printf(TEXT("Resume act %d of 3"),Act+1);
  D.Action=D.Locked?TEXT("Reach sector 5 after one keep."):Act==4?
   TEXT("Your victory is recorded."):TEXT("Clear three acts and the finale.");
  D.Advice=Act==4?TEXT("Revisit the theatre for your prize."):TEXT("Look for the optional chests.");
  D.Prize=FOperaTravel::Reward(P);
  D.Detail=Act==4?TEXT("Your three offers stay the same."):TEXT("Choose your weapon on victory.");
 }
 {
  auto& D=Cards[Scoring];
  const auto& V=P.VigilRecord;
  const bool Hard=ZenithRun::Unlocked(V.Wins,Driftbound::Hall(P.Wave),2);
  const int Tier=F.Vigil.SelectedTier();
  D.State=Tier==2?TEXT("Overcurrent set"):Tier?TEXT("Watch set"):TEXT("Optional challenge");
  D.Title=TEXT("Score your next keep");
  D.Action=TEXT("Pick a tier, then sign a contract.");
  D.Advice=FString::Printf(TEXT("Best    Watch %d   /   Overcurrent %d"),V.Best,V.Peak);
  D.Prize=FString::Printf(TEXT("Up to %d bonus gun XP"),ZenithRun::XP(Hard?1000:800));
  D.Detail=Hard?TEXT("Score 940 in Overcurrent for the most."):TEXT("Watch win or sector 13 opens tier 2.");
 }
 {
  auto& D=Cards[Rewards];
  const auto GoalNow=RouteCompass::Next(Journey);
  const bool Complete=Journey.Paid==Rankbook::Last;
  D.Ready=Journey.Rank>Journey.Paid;
  D.State=Complete?TEXT("All rewards claimed"):D.Ready?TEXT("Parcel ready"):
   FString::Printf(TEXT("Rank %d of %d"),Journey.Rank,Rankbook::Last);
  D.Title=FString::Printf(TEXT("%d of %d parcels claimed"),Journey.Paid,Rankbook::Last);
  D.Action=Complete?FString(TEXT("All milestones earned.")):D.Ready?
   FString::Printf(TEXT("Rank %d reward ready."),Journey.First()):
   FString::Printf(TEXT("%s    %d / %d"),Goal(GoalNow.Type),Journey.Value(GoalNow),GoalNow.Need);
  D.Advice=D.Ready?TEXT("Press X / F at the rank desk."):TEXT("Your rank never expires.");
  const auto& Gift=Atlas.Parcel;
  D.Prize=Gift.Number?P.Gun(Gift.Id).Name:Complete?TEXT("All parcels claimed"):TEXT("See the rank desk");
  D.Detail=Gift.Number?FString::Printf(TEXT("Forecast   /   %d gun XP and %d Alloy"),Gift.XP,Gift.Alloy):
   FString(TEXT("Try a Summit for more gear."));
 }
 {
  auto& D=Cards[Builds];
  int Slots=0;
  for(const auto& Kit:P.Presets)if(FLoadoutRules::Valid(Kit))++Slots;
  D.State=FString::Printf(TEXT("%d / %d builds saved"),Slots,int(FLoadoutRules::Slots));
  D.Title=TEXT("Prepare your kit");
  D.Action=TEXT("Swap builds before you sign.");
  D.Advice=TEXT("In Loadouts, L3 / T suggests a kit.");
  D.Prize=P.Gun().Name;
  D.Detail=TEXT("In Loadouts, R3 / G opens the Spell Loom.");
  if(F.Clock<F.Builds.ReceiptUntil)D.Action=TEXT("Build applied. Your contract is open.");
  D.Button=TEXT("Open loadouts");
 }
 for(auto& D:Cards)if(D.Locked)D.Button=TEXT("Inspect lock");
}
