#include "Trailhead.h"
#include "Field.h"
#include "Wayfinder.h"

namespace Trailhead
{
 static FString Summary(const Confluence::FBonus& P){
  FString Line;
  if(P.XP>0)Line=FString::Printf(TEXT("+%d gun XP"),P.XP);
  if(P.A||P.B)Line+=P.A&&P.B?TEXT("    +1 to each trait"):P.A?TEXT("    +1 first trait"):TEXT("    +1 second trait");
  if(P.Metal>0)Line+=FString::Printf(TEXT("    +%d Alloy"),P.Metal);
  return Line.IsEmpty()?FString(TEXT("All bonuses at capacity")):Line.TrimStart();
 }
 static void Challenge(FTrailhead::FCard& D,const AField& F){
  const auto& V=F.P->VigilRecord;
  const bool Elite=ZenithRun::Unlocked(V.Wins,Driftbound::Hall(F.P->Wave),2);
  const bool Hard=Elite&&F.Vigil.SelectedTier()!=1;
  const int Best=Hard?V.Peak:V.Best;
  const int Goal=Target(Best,Hard);
  const TCHAR* Level=Hard?TEXT("Overcurrent"):TEXT("Watch");
  D.Name=TEXT("Scored keep");
  D.Activity=FString::Printf(TEXT("%s    /    Best %d of %d"),Level,Best,Hard?1000:800);
  D.Task=FString::Printf(TEXT("Pick %s, then sign either keep contract."),Level);
  D.Prize=FString::Printf(TEXT("Score %d for up to +%d gun XP"),Goal,ZenithRun::XP(Goal));
  D.Detail=FString::Printf(TEXT("Up to +%d Alloy and +%d XP per active spell."),ZenithRun::Alloy(Goal),ZenithRun::Study(Goal));
 }
 static void Dungeon(FTrailhead::FCard& D,const UFluxSave& P,const RouteCompass::FSurvey& S,int Z,int Wins){
  const int Id=AuroraBook::Weapon(Z);
  D.Name=AuroraBook::Site(Z);
  D.Activity=FString::Printf(TEXT("Solo dungeon    /    Room %d of 3"),S.Room[Z]?S.Room[Z]:1);
  D.Task=TEXT("Defeat the guardian, then cross the exit.");
  D.Prize=FString::Printf(TEXT("%s    /    %s"),P.Gun(Id).Name,!Wins?TEXT("Signature gun"):
    Wins==5?TEXT("Aurora"):S.Stage[Z]<2?TEXT("Trait hunt"):TEXT("Training"));
  D.Detail=Wins>=6?FString(TEXT("Aurora secured. Repeat for weapon XP and Alloy.")):
    Wins==5?FString(TEXT("One more win guarantees Aurora rarity.")):
    !Wins?FString(TEXT("The first win unlocks this dungeon weapon.")):
    FString::Printf(TEXT("%d of 6 wins toward Aurora rarity."),Wins);
  if(Wins&&S.Stage[Z]==1){
   const auto* Stop=FDungeonTrail::Checkpoint(P,Z);
   if(!Stop)D.Task=TEXT("Try Veteran or find all 3 caches for a second trait.");
   else if(Stop->Grade)D.Task=TEXT("Finish this Veteran run to earn the second trait.");
   else{
    const int Prior=(1<<Stop->Chamber)-1;
    D.Task=(Stop->Cabinets&Prior)==Prior?TEXT("Finish with all 3 caches for the second trait."):
     TEXT("Cache missed. Try Veteran next time for the trait.");
   }
  }
 }
 static void Peak(FTrailhead::FCard& D,const UFluxSave& P,const RouteCompass::FSurvey& S,int Z,int Id){
  static const TCHAR* const Names[]={TEXT("Salt Cathedral"),TEXT("Hollow Dynamo"),TEXT("Celestial Loom")};
  const int Stars=S.Stars[Z];
  D.Name=Names[Z];
  D.Activity=FString::Printf(TEXT("Solo Summit    /    Polaris %d of 6"),Stars);
  D.Task=TEXT("Pick a gun. Fight solo for the Polaris track.");
  D.Prize=FString::Printf(TEXT("%s    /    %s"),P.Gun(Id).Name,Stars==5?TEXT("Polaris or better"):TEXT("Initial pick"));
  D.Detail=Stars==5?FString(TEXT("Any solo victory guarantees Polaris or better.")):
   Stars==4?FString(TEXT("Light all 3 seals for Polaris on an Ascent win.")):
   FString::Printf(TEXT("%d Ascent wins to Polaris. All 3 seals add 1 step."),SummitRules::Due(Stars,0));
 }
}

Trailhead::FList FTrailhead::Inspect(const FWayfinder& Atlas,const UFluxSave& P,Trailhead::FStops& T)
{
 T={};
 if(P.ReadOnly()||P.CampaignSeed<=0||P.PeakAt||P.Wave!=Atlas.Survey.Sector||!SummitRules::Junction(P))return {};
 const auto& Gear=Atlas.Hub.Gear;
 T.Bonus=Confluence::Preview(P);
 T.Chest=EstuaryBook::Ready(P);
 T.Beacon=BeaconBook::Available(P.JourneyId,P.Wave);
 T.Voyage=BeaconBook::ValidTrip(P);
 T.Theatre=FOperaTravel::Unlocked(P);T.Act=FOperaTravel::Checkpoint(P);
 T.Passage=Gear.PartsOpen;T.Room=Gear.Room;
 T.Defense=Gear.DefenseOpen;T.Wave=Gear.Wave;
 for(int Z=0;Z<3;++Z){
  T.Clears[Z]=FDungeonTrail::Wins(P,Z);
  if(SummitRules::CanEnter(P,Z,0,Atlas.Offers[Z]))T.Offers[Z]=Atlas.Offers[Z];
 }
 return Trailhead::Plan(Atlas.Survey,T);
}

void FTrailhead::Build(const FWayfinder& Atlas,const AField& F)
{
 using namespace Trailhead;
 const auto& P=*F.P;
 const auto& S=Atlas.Survey;
 const auto& Gear=Atlas.Hub.Gear;
 FStops T;
 List=Inspect(Atlas,P,T);
 Target.Reset();Quote.Reset();Options.Reset();
 if(T.Bonus.Live){
  Target=P.Gun(T.Bonus.Target).Name;
  Quote=Summary(Confluence::Quote(P,T.Bonus.Target));
  static const TCHAR* const Names[]={TEXT("Solo dungeon"),TEXT("Estuary"),TEXT("Solo Summit"),
   TEXT("Last Signal"),TEXT("Redoubt"),TEXT("Passages"),TEXT("Theatre")};
  static_assert(UE_ARRAY_COUNT(Names)==Confluence::Routes);
  for(int K:T.Bonus.Offer.Card)if(K!=T.Bonus.Marked&&Confluence::Valid(K)){
   if(!Options.IsEmpty())Options+=TEXT("   /   ");
   Options+=Names[K];
  }
 }
 const auto Weapon=[&](int Id)->FString{
  return Id>=0&&Id<P.GunCount()?P.Gun(Id).Name:TEXT("Choose a weapon");
 };
 Details.Reset(List.Count);
 for(int I=0;I<List.Count;++I){
  const auto& Row=List.Row[I];
  auto& D=Details.AddDefaulted_GetRef();
  const int Z=Row.Site;
  switch(Row.Route){
   case Trailhead::Parcel:{
    const auto& G=Atlas.Parcel;
    D.Name=TEXT("Journey ranks");
    D.Activity=FString::Printf(TEXT("Rank %d    /    %d ready"),S.Journey.First(),S.Journey.Rank-S.Journey.Paid);
    D.Task=TEXT("Claim with X / F at the rank desk.");
    D.Prize=Weapon(G.Id);
    D.Detail=FString::Printf(TEXT("Forecast    +%d gun XP    +%d Alloy    +%d Sparks"),G.XP,G.Alloy,G.Sparks);
    break;
   }
   case Confluence::Basin:{
    const bool Fresh=P.EstuaryPaid==7;
    int At=T.Chest?P.EstuaryParcel-1:0;
    while(!T.Chest&&At<2&&(P.EstuaryPaid&EstuaryBook::Bit(At)))++At;
    D.Name=TEXT("Hanging Estuary");
    D.Activity=T.Chest?FString(TEXT("Saved chest")):
      FString::Printf(TEXT("Circuit    /    %d of 3 chests"),EstuaryBook::Total(P.EstuaryPaid));
    D.Task=T.Chest?TEXT("Return to the gold marker. Collect the chest."):Fresh?
      TEXT("Start a new circuit, then hunt any warden."):TEXT("Choose a path. Hunt its warden and open the chest.");
    D.Prize=Fresh?FString(TEXT("Three fresh weapon offers")):
      Weapon(T.Chest?P.EstuaryGun:EstuaryBook::Focus(P,At));
    D.Detail=T.Chest?TEXT("Your prize is held until you collect it."):
      TEXT("One weapon, weapon XP and Alloy per chest.");
    break;
   }
   case Confluence::Opera:{
    D.Name=TEXT("Flooded Theatre");
    D.Activity=T.Act==4?FString(TEXT("Saved chest")):T.Act==3?FString(TEXT("Boss checkpoint")):
     FString::Printf(TEXT("Performance    /    Act %d of 3"),T.Act<0?1:T.Act+1);
    D.Task=T.Act==4?TEXT("Return to the chest and choose a weapon."):
     TEXT("Defeat the final boss, then choose a reward.");
    D.Prize=FOperaTravel::Reward(P);
    D.Detail=TEXT("Each cleared act saves your place.");
    break;
   }
   case Confluence::Wardrobe:{
    int Area=0;
    for(int A=0;A<3;++A)if(!(P.PassageChain&PassageBook::Flag(A))){Area=A;break;}
    const int Id=T.Room?Gear.Target:
      PassageBook::Default(PassageBook::Bag(P),PassageBook::Pin(P),Area,P.CampaignSeed);
    D.Name=TEXT("Passages");
    D.Activity=T.Room==3?TEXT("Saved chest"):T.Room==2?TEXT("Duel checkpoint"):T.Room?TEXT("Route checkpoint"):TEXT("Armor hunt");
    D.Task=T.Room==3?TEXT("Return to the chest to collect your reward."):
     T.Room?TEXT("Win the duel and claim the chest."):Gear.Missing?
     TEXT("Pick a missing piece. Win the duel and open the chest."):TEXT("Choose a training weapon and open the chest.");
    D.Prize=FPassageTravel::Part(Id);
    D.Detail=Gear.Missing?FString::Printf(TEXT("%d Passage armor pieces still missing."),Gear.Missing):
     FString(TEXT("Collection complete. Train a weapon for a bonus."));
    break;
   }
   case Confluence::Beacon:{
    int Frame=T.Voyage?P.BeaconPick-1:0;
    if(!T.Voyage)for(int A=0;A<3;++A)if(!BeaconBook::Has(P,A)){Frame=A;break;}
    D.Name=TEXT("The Last Signal");
    D.Activity=FString::Printf(TEXT("Voyage    /    Floor %d of 4"),T.Voyage?P.BeaconStep+1:1);
    D.Task=TEXT("Silence the bells and defeat Palinor.");
    D.Prize=FString::Printf(TEXT("%s    /    %s"),BeaconBook::Name(Frame),BeaconBook::ClassName(Frame));
    D.Detail=BeaconBook::Has(P,Frame)?TEXT("Replay the voyage to improve your weapon."):
      TEXT("Finish the voyage to unlock this weapon frame.");
    break;
   }
   case Confluence::Battery:{
    const int Wave=Gear.Wave?Gear.Wave:1;
    const int Boss=Wave+(6-Wave%6)%6;
    D.Name=TEXT("Redoubt");
    D.Activity=Gear.Wave?FString::Printf(TEXT("Defense    /    Wave %d of %d"),Wave,Gear.Length):
     FString(TEXT("Defense    /    6 or 18 waves"));
    D.Task=FString::Printf(TEXT("Protect the core. Defeat the boss on wave %d."),Boss);
    D.Prize=Weapon(Gear.Wave?Gear.Gun:RedoubtBank::Choices(P,0).Id[0]);
    D.Detail=Gear.Wave?TEXT("Your saved weapon target carries over."):TEXT("Change your target at the defense desk.");
    break;
   }
   case Confluence::Vault:Dungeon(D,P,S,Z,T.Clears[Z]);break;
   case Confluence::Peak:Peak(D,P,S,Z,T.Offers[Z]);break;
   case Trailhead::Score:Challenge(D,F);break;
  }
 }
}
