#include "Wayfinder.h"
#include "Field.h"
#include "Type.h"
#include "Campaign.h"
#include "Engine/Canvas.h"

namespace DriftboundDesk { const TCHAR* Trigger(int What); }

namespace RouteChart
{
 using namespace RouteCompass;
 constexpr const TCHAR* Names[]={TEXT("Discovery"),TEXT("Mastery"),TEXT("Solo dungeons"),
    TEXT("Summits"),TEXT("Scored keep"),TEXT("Journey ranks")};
 constexpr const TCHAR* Peaks[]={TEXT("Salt Cathedral"),TEXT("Hollow Dynamo"),TEXT("Celestial Loom")};
 constexpr const TCHAR* Pools[]={TEXT("Precision and shards"),TEXT("Heavy and scatter"),TEXT("Burst and energy")};
 constexpr const TCHAR* TaskText[]={TEXT("Defeat foes"),TEXT("Clear keeps"),TEXT("Clear different dungeons"),
  TEXT("Clear different Summits"),TEXT("Clear different dungeons and Summits"),TEXT("Earn second traits"),TEXT("Win Summit fights")};
 constexpr const TCHAR* Why[]={
  TEXT("Clear three districts and a warden. Defeat 10 enemies for rank one."),
  TEXT("Beat the warden in the fourth room to finish your first keep."),
  TEXT("Finish three keeps to open Salt Cathedral and earn rank three."),
  TEXT("Resume your saved chamber with the caches you already found."),
  TEXT("An earned parcel is ready. Open Journey ranks to claim it."),
  TEXT("Clear a new dungeon to advance your rank and take home a signature gun."),
  TEXT("Earn a second trait on a repeat clear with all three caches or on Veteran."),
  TEXT("A new Summit victory counts toward your next rank."),
  TEXT("Clear more keeps to open your next Summit. Three keeps make a chapter."),
  TEXT("Build Summit progress. Six steps guarantee Polaris or better."),
  TEXT("Try a personal best with captains, score bonuses and a recovery perk.")};
 struct FPage
 {
  FString Title,Kicker,Cue,Step[3],Sub[3],Prize,Line,Foot;
  int Mark=0;
  bool Locked=false;
 };
 static FString Hint(const FWayfinder& W,const AField& F,int I){
  const auto& S=W.Survey;
  switch(I){
   case Discovery:return S.HaveFind?TEXT("Find a new gun"):TEXT("Study both spells");
   case Mastery:return TEXT("Train an owned gun");
   case Dungeon:
    for(int X:S.Room)if(X)return TEXT("Checkpoint saved");
    return FString::Printf(TEXT("%d / 3 open"),int(S.Accessible[0])+int(S.Accessible[1])+int(S.Accessible[2]));
   case Summit:return FString::Printf(TEXT("%d / 3 open"),FMath::Min(3,SummitRules::Chapters(S.Sector)));
   case Scored:return F.Vigil.SelectedTier()==2?TEXT("Overcurrent set"):F.Vigil.SelectedTier()?TEXT("Watch set"):TEXT("Optional challenge");
   default:{
    const int Due=S.Journey.Rank-S.Journey.Paid;
    if(Due>0)return FString::Printf(TEXT("%d to claim"),Due);
    return S.Journey.Rank>=Rankbook::Last?TEXT("All parcels claimed"):
     FString::Printf(TEXT("Rank %d / %d"),S.Journey.Rank,Rankbook::Last);
   }
  }
 }
 static FPage KeepPage(const FWayfinder& W,const AField& F){
  FPage D;
  const auto& P=*F.P;
  const bool Search=W.Focus.Row==Discovery;
  const int Lane=Search?Driftbound::Collection:Driftbound::Temper;
  const int K=F.Trek.Target(P,Lane);
  D.Kicker=Search?TEXT("DISCOVERY    /    WARDEN"):TEXT("MASTERY    /    WARDEN");
  D.Title=FluxRun::Name(F.Trek.Boss(Lane));
  D.Cue=FString::Printf(TEXT("Optional seal in district one    /    %s   x%d"),DriftboundDesk::Trigger(F.Trek.Plan.Task(Lane)),
    Driftbound::Need(F.Trek.Plan.Task(Lane)));
  D.Step[0]=TEXT("Sign a contract");D.Sub[0]=Search?TEXT("Pick Discovery"):TEXT("Pick Mastery");
  D.Step[1]=TEXT("Clear 3 districts");D.Sub[1]=TEXT("One seal per goal");
  D.Step[2]=TEXT("Break the guard");D.Sub[2]=DriftboundDesk::Trigger(F.Trek.Plan.Rule(Lane));
  D.Prize=FString::Printf(TEXT("%s    /    Epic or better"),P.Gun(K).Name);
  D.Line=FString::Printf(TEXT("%d to %d gun XP and 25 to 70 Alloy. Bank seals for more."),
    Driftbound::XP(Lane,0),Driftbound::XP(Lane,3));
  D.Foot=Search?(W.Survey.HaveFind?TEXT("Found it early? Another eligible gun or 100 XP per equipped spell."):
   TEXT("No new guns in range. Each equipped spell also gets up to 100 XP.")):
   TEXT("Pick the gun with LB / RB or Q / E before signing. Both traits can improve.");
  return D;
 }
 static FPage VaultPage(const FWayfinder& W,const AField& F){
  FPage D;
  const int Z=W.Focus.Site;
  const auto& S=W.Survey;
  const auto& P=*F.P;
  const auto* R=FDungeonTrail::Checkpoint(P,Z);
  const int Wins=FDungeonTrail::Wins(P,Z);
  D.Mark=R?R->Chamber:0;
  D.Locked=!S.Accessible[Z];
  D.Title=AuroraBook::Site(Z);
  D.Kicker=FString::Printf(TEXT("DUNGEON   %d / 3    /    %s"),Z+1,D.Locked?TEXT("LOCKED"):
    R?TEXT("RESUME"):Wins?TEXT("REPLAY"):TEXT("FIRST CLEAR"));
  if(D.Locked)D.Cue=FString::Printf(TEXT("Clear %s or reach sector %d."),AuroraBook::Site(Z-1),1+Z*4);
  else if(R)D.Cue=FString::Printf(TEXT("%s    /    Room %d of 3    /    %d of 3 caches"),
   R->Grade?TEXT("Veteran"):TEXT("Standard"),R->Chamber+1,AuroraRoute::CountBits(R->Cabinets));
  else D.Cue=TEXT("Hold LT or right mouse at stations. Each gate saves your place.");
  D.Step[0]=TEXT("One station");D.Sub[0]=TEXT("Beat both guards");
  D.Step[1]=TEXT("Three stations");D.Sub[1]=TEXT("Follow the order");
  D.Step[2]=FluxRun::Name(33+Z);D.Sub[2]=TEXT("Win and cross exit");
  D.Prize=FString::Printf(TEXT("%s    /    %s"),P.Gun(AuroraBook::Weapon(Z)).Name,AuroraBook::Perk(Z,Wins>0));
  D.Line=FString::Printf(TEXT("%s    %s"),!Wins?TEXT("First clear."):S.Stage[Z]<2?TEXT("Second trait."):TEXT("Enhanced."),AuroraBook::Effect(Z,Wins>0));
  D.Foot=!Wins?TEXT("One secret cache in each room. Win again to chase the second trait."):
   S.Stage[Z]<2?TEXT("Repeat on Veteran or open all three caches in one repeat clear."):
   Wins<6?FString::Printf(TEXT("%d of 6 wins. The sixth clear guarantees Aurora rarity."),Wins):
   FString(TEXT("Aurora earned. Replays keep your mastery and improve traits up to cap."));
  return D;
 }
 static FPage SummitPage(const FWayfinder& W,const AField& F){
  FPage D;
  const int Z=W.Focus.PeakSite;
  const auto& S=W.Survey;
  const int Needed=(FirstSector(Z)-1)/Driftbound::Rooms;
  D.Locked=!SummitRules::Unlocked(S.Sector,Z);
  D.Kicker=FString::Printf(TEXT("SUMMIT   %d / 3    /    %s"),Z+1,D.Locked?TEXT("LOCKED"):S.Wins[Z]?TEXT("REPLAY"):TEXT("FIRST CLEAR"));
  D.Title=Peaks[Z];
  D.Cue=D.Locked?FString::Printf(TEXT("Finish chapter %d to enter at sector %d.    Keeps %d / %d"),Z+1,FirstSector(Z),
    (S.Sector-1)/Driftbound::Rooms,Needed):FString::Printf(TEXT("%s    /    %d wins    /    Polaris %d of 6"),Pools[Z],S.Wins[Z],S.Stars[Z]);
  D.Step[0]=TEXT("Target a weapon");D.Sub[0]=TEXT("LB / RB or Q / E");
  D.Step[1]=TEXT("Light 3 seals");D.Sub[1]=TEXT("Optional +1 step");
  D.Step[2]=FluxRun::Name(33+Z);D.Sub[2]=TEXT("Win the duel");
  D.Prize=W.Offers[Z]>=0?FString::Printf(TEXT("%s    /    %s"),F.P->Gun(W.Offers[Z]).Name,Pools[Z]):FString(Pools[Z]);
  D.Line=TEXT("On Ascent each win adds 1 step. At 6 you earn Polaris or better.");
  D.Foot=D.Locked?TEXT("Regular contracts advance chapters. Detours keep your place."):
   S.Wins[Z]?FString::Printf(TEXT("Earned crest. Choose a harder duel for up to %d steps before seals."),1+SummitRules::Rank(S.Wins[Z])):
   FString(TEXT("Win once to unlock this crest and the Rival difficulty."));
  return D;
 }

 static FPage ScorePage(const FWayfinder& W,const AField& F){
  FPage D;
  const auto& V=F.P->VigilRecord;
  const int Selected=F.Vigil.SelectedTier();
  const bool Elite=ZenithRun::Unlocked(V.Wins,Driftbound::Hall(W.Survey.Sector),2);
  D.Kicker=FString::Printf(TEXT("CHALLENGE   /   CURRENTLY %s"),Selected==2?TEXT("OVERCURRENT"):Selected?TEXT("WATCH"):TEXT("STANDARD"));
  D.Title=TEXT("Score your next keep");
  D.Cue=Elite?FString::Printf(TEXT("Personal best    /    Watch %d of 800    /    Overcurrent %d of 1000"),V.Best,V.Peak):
    TEXT("Finish Watch or chapter one to open Overcurrent.");
  D.Step[0]=Selected==2?TEXT("Overcurrent"):TEXT("Pick Watch");D.Sub[0]=TEXT("Add a recovery perk");
  D.Step[1]=TEXT("Sign either route");D.Sub[1]=TEXT("Contract still pays");
  D.Step[2]=TEXT("Counter captains");D.Sub[2]=TEXT("Bank seals for score");
  const int Top=Elite?1000:800;
  D.Prize=FString::Printf(TEXT("Up to %d extra gun XP"),ZenithRun::XP(Top));
  D.Line=FString::Printf(TEXT("Best %s payout also adds %d Alloy and %d spell XP."),
   Elite?TEXT("Overcurrent"):TEXT("Watch"),ZenithRun::Alloy(Top),ZenithRun::Study(Top));
  D.Foot=TEXT("For a regular keep choose Standard. During defeat, L3 / C drops scoring.");
  return D;
 }
 static FPage RankPage(const FWayfinder& W,const AField& F){
  FPage D;
  const auto& R=W.Survey.Journey;
  const auto& A=W.Parcel;
  const bool Claimable=R.Paid<R.Rank,Finished=R.Paid==Rankbook::Last;
  const auto Task=Next(R);
  D.Kicker=FString::Printf(TEXT("JOURNEY    /    %d OF %d PARCELS CLAIMED"),R.Paid,Rankbook::Last);
  D.Title=FString::Printf(TEXT("Rank %d of %d"),R.Rank,Rankbook::Last);
  D.Cue=Claimable?FString::Printf(TEXT("Rank %d is ready. Open the desk and press X / F to claim."),R.First()):
    Finished?FString(TEXT("All journey milestones complete. You keep every reward.")):
    FString::Printf(TEXT("Next goal    /    %s    %d of %d"),TaskText[Task.Type],R.Value(Task),Task.Need);
  for(int I=0;I<3;++I){
   const int N=I*3;
   D.Step[I]=FString::Printf(TEXT("Ranks %d to %d"),N+1,N+3);
   D.Sub[I]=FString::Printf(TEXT("%d of 3 earned"),FMath::Clamp(R.Rank-N,0,3));
  }
  D.Mark=FMath::Min(2,R.Paid/3);
  if(A.Number&&!Finished){
   D.Prize=FString::Printf(TEXT("%s    /    %s"),F.P->Gun(A.Id).Name,A.Fresh?TEXT("New gun"):TEXT("Training"));
   D.Line=FString::Printf(TEXT("Parcel %d forecast    /    %d gun XP    /    %d Alloy    /    %d Sparks"),A.Number,A.XP,A.Alloy,A.Sparks);
   D.Foot=TEXT("Gear depends on your collection at claim time. Signature guns come from dungeons.");
  }else{
   D.Prize=Finished?TEXT("Journey complete"):TEXT("See Journey ranks");
   D.Line=Finished?TEXT("Try a higher Summit difficulty or a scored keep for more gear."):
    TEXT("Review your live rank requirements and available parcels.");
   D.Foot=TEXT("Active in this Expedition profile. Earned milestones never expire.");
  }
  return D;
 }
 static FPage Page(const FWayfinder& W,const AField& F){
  switch(W.Focus.Row){
   case Dungeon:return VaultPage(W,F);
   case Summit:return SummitPage(W,F);
   case Scored:return ScorePage(W,F);
   case Parcels:return RankPage(W,F);
   default:return KeepPage(W,F);
  }
 }
}

void FWayfinder::Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const
{
 if(Finder.Open||Finder.Waiting){Finder.Draw(Hud,F,C);return;}
 if(Hub.Nav.Open){Hub.Draw(Hud,F,C);return;}
 if(Crests.Open){Crests.Draw(Hud,F,C);return;}
 if(Notes.Open()){Notes.Draw(Hud,C);return;}
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f),L=(C.SizeX-1280*U)*.5f,T=(C.SizeY-720*U)*.5f;
 using Color=FLinearColor;
 const Color Ink(.004f,.009f,.017f),Paper(.011f,.027f,.046f),Matte(.016f,.043f,.069f),Grid(.044f,.096f,.14f),
  Mist(.53f,.70f,.80f),Snow(.96f,.99f,1),Gold(1,.65f,.19f),Mint(.13f,.95f,.77f);
 const Color Palette[]={Mint,Gold,Color(.68f,.49f,1),Color(.23f,.74f,1),Color(1,.41f,.26f),Color(.87f,.82f,.36f)};
 const Color Hue=Palette[Focus.Row];
 auto Box=[&](float X,float Y,float W,float H,Color K){Hud.DrawRect(K,L+X*U,T+Y*U,W*U,H*U);};
 auto Rule=[&](float X,float Y,float X1,float Y1,Color K,float Size=2){
  Hud.DrawLine(L+X*U,T+Y*U,L+X1*U,T+Y1*U,K,FMath::Max(1.f,Size*U));
 };
 auto Print=[&](const FString& S,float X,float Y,float Size,Color K,bool Center=false){
  FluxText(&C,S,L+X*U,T+Y*U,Size*U,K,Center);
 };
 auto Fit=[&](const FString& S,float X,float Y,float W,float H,Color K,bool Center=false){
  const float Size=FMath::Clamp(W/(.525f*FMath::Max(1,S.Len())),16.f,H);
  Print(S,X,Y+(H-Size)*.5f,Size,K,Center);
 };
 auto Ring=[&](float X,float Y,float R,Color K,float Width=2.f){
  float A=X+R,B=Y;
  for(int I=1;I<=24;++I){
   const float Theta=.261799388f*I;
   const float J=X+R*FMath::Cos(Theta),H=Y+R*FMath::Sin(Theta);
   Rule(A,B,J,H,K,Width);A=J;B=H;
  }
 };
 auto Seal=[&](int Index,float X,float Y,Color K){
  auto Pen=[&](float A,float B,float D,float E){Rule(X+A,Y+B,X+D,Y+E,K,2.4f);};
  switch(Index){
   case RouteCompass::Discovery:
    Ring(X,Y,14,K);Pen(-6,8,-3,-3);Pen(-3,-3,7,-9);Pen(7,-9,3,3);Pen(3,3,-6,8);break;
   case RouteCompass::Mastery:
    Pen(-14,-1,0,-12);Pen(0,-12,14,-1);Pen(-14,7,0,-4);Pen(0,-4,14,7);Pen(0,3,0,14);break;
   case RouteCompass::Dungeon:
    Pen(-13,11,-13,-6);Pen(-13,-6,0,-15);Pen(0,-15,13,-6);Pen(13,-6,13,11);
    Pen(-6,11,-6,-2);Pen(-6,-2,0,-6);Pen(0,-6,6,-2);Pen(6,-2,6,11);Pen(10,11,16,11);Pen(-16,11,-10,11);break;
   case RouteCompass::Summit:
    Pen(-16,10,-3,-13);Pen(-3,-13,9,10);Pen(2,-3,8,-9);Pen(8,-9,17,10);Pen(-16,10,17,10);Pen(-8,-3,2,-3);break;
   case RouteCompass::Scored:
    Pen(-13,-10,13,-10);Pen(-13,-10,-10,5);Pen(13,-10,10,5);Pen(-10,5,0,14);Pen(0,14,10,5);
    Pen(0,-6,0,6);Pen(-6,0,6,0);break;
   default:
    Ring(X,Y-4,10,K);Pen(-7,4,-9,15);Pen(-9,15,0,10);Pen(0,10,9,15);Pen(9,15,7,4);Box(X-3,Y-7,6,6,K);break;
  }
 };
 const auto D=RouteChart::Page(*this,F);
 const bool Paged=Focus.Page();
 Hud.DrawRect(Ink,0,0,float(C.SizeX),float(C.SizeY));
 if(!F.Trek.BonusCard.Summary(Hud,F,C))Print(TEXT("PVE EXPEDITION     /     JUNCTION"),44,17,16,Mint);
 Print(TEXT("Route atlas"),42,36,40,Snow);
 Box(264,33,173,22,Matte);
 Print(TEXT("RB / E    Field notes"),350,35,16,Mint,true);
 if(FTrailhead::Available(F)){
  Box(264,57,173,23,Mint);
  Print(TEXT("RT / H    Trip finder"),350,59,17,Ink,true);
 }
 Fit(FString::Printf(TEXT("Sector %d   /   Chapter %d   /   Keep %d of 3"),Survey.Sector,
  Driftbound::Trip(Survey.Sector),1+Driftbound::Leg(Survey.Sector)),641,35,382,20,Snow,true);
 for(int I=0;I<3;++I){
  const float X=458+124.f*I;
  for(int K=0;K<4;++K)Box(X+29*K,68,25,4,I<Driftbound::Leg(Survey.Sector)?Mint:
    I==Driftbound::Leg(Survey.Sector)?Gold:Grid);
 }
 Box(848,25,263,54,Gold);
 Print(TEXT("LT / L     Departures"),980,31,22,Ink,true);
 const auto& Saved=Hub.Gear;
 const TCHAR* Return=Saved.Room==3?TEXT("Passage chest ready"):Saved.Room&&Saved.Wave?
  TEXT("Resume Passage or Redoubt"):Saved.Room?TEXT("Resume Passage"):Saved.Wave?
  TEXT("Resume Redoubt"):Survey.Sector>=5?TEXT("Loadouts > R3 / G   Spell Loom"):TEXT("Loadouts and side trips");
 Print(Return,980,57,15,Ink,true);
 Box(1127,26,111,51,Paper);
 Print(FString::Printf(TEXT("Rank %d / %d"),Survey.Journey.Rank,Rankbook::Last),1182,30,16,Gold,true);
 Print(TEXT("R3 / T  Crests"),1182,52,15,Mint,true);

 Box(42,88,1196,48,Matte);Box(42,88,4,48,Gold);
 Print(TEXT("SUGGESTED"),63,104,17,Gold);
 const TCHAR* Place=Tip.Row==RouteCompass::Dungeon?AuroraBook::Site(Tip.Site):
  Tip.Row==RouteCompass::Summit?RouteChart::Peaks[Tip.Site]:RouteChart::Names[Tip.Row];
 Fit(Place,194,101,205,21,Snow);
 Fit(F.SaveFail?FString(TEXT("Save failed. Progress is in memory only. Retry saving before leaving.")):
    FString(RouteChart::Why[Tip.Why]),412,103,802,19,F.SaveFail?Gold:Mist);
 for(int I=0;I<RouteCompass::Total;++I){
  const bool On=I==Focus.Row;
  const float Y=146+65.f*I;
  Box(42,Y,339,58,On?Hue:Paper);
  Seal(I,79,Y+29,On?Ink:Palette[I]);
  Print(RouteChart::Names[I],114,Y+4,22,On?Ink:Snow);
  Print(RouteChart::Hint(*this,F,I),114,Y+33,17,On?Ink:Mist);
  if(I==Tip.Row&&((I!=RouteCompass::Dungeon&&I!=RouteCompass::Summit)||
      (I==RouteCompass::Dungeon?Focus.Site:Focus.PeakSite)==Tip.Site)){
   Box(306,Y+15,59,29,On?Ink:Matte);
   Print(TEXT("NEXT"),336,Y+21,15,Gold,true);
  }
 }
 Box(398,146,840,383,Paper);Box(398,146,840,4,Hue);
 Print(D.Kicker,426,159,17,D.Locked?Gold:Hue);
 if(Paged){
  Print(TEXT("Left / Right    Site"),1116,158,17,Mist,true);
  for(int I=0;I<3;++I)Box(1040+54.f*I,181,47,4,I==Focus.Zone()?Hue:Grid);
 }
 Fit(D.Title,424,185,770,34,Snow);
 Fit(D.Cue,426,226,775,20,D.Locked?Gold:Mist);
 Box(416,258,804,123,Ink);
 for(int I=0;I<=24;++I)Box(422+33.f*I,258,1,123,Paper);
 for(int I=0;I<5;++I)Box(416,259+30.f*I,804,1,Paper);
 for(int I=0;I<3;++I){
  const float X=554+264.f*I;
  const bool Active=!D.Locked&&D.Mark==I,Past=D.Mark>I;
  const auto Tick=Active?Hue:Past?Mint:Mist;
  if(I<2){
   Rule(X+27,291,X+236,291,Past?Mint:Grid,2);
   Rule(X+127,285,X+134,291,Tick);Rule(X+127,297,X+134,291,Tick);
   for(int N=0;N<4;++N)Box(X+52+55*N,289,4,4,Tick);
  }
  if(Active){
   Ring(X,291,29,Hue,1.5f);
   Box(X-18,273,36,36,Hue);
  }else{
   Rule(X-23,291,X,268,Tick);Rule(X,268,X+23,291,Tick);Rule(X+23,291,X,314,Tick);Rule(X,314,X-23,291,Tick);
  }
  if(Past){
   Rule(X-9,291,X-2,298,Mint,3);Rule(X-2,298,X+9,284,Mint,3);
  }else Print(FString::FromInt(I+1),X,279,21,Active?Ink:Tick,true);
  Fit(D.Step[I],X,325,244,21,Snow,true);
  Fit(D.Sub[I],X,351,242,18,Mist,true);
 }
 Print(TEXT("REWARD"),426,401,17,Hue);
 Fit(D.Prize,542,395,666,26,Snow);
 Fit(D.Line,427,443,778,20,Snow);
 Fit(D.Foot,427,484,778,19,Mist);
 F.Trek.BonusCard.Strip(Hud,F,C);
 Box(42,621,1196,1,Grid);
 Print(TEXT("Up / Down    Route"),44,650,19,Mist);
 Print(TEXT("Y / F    Suggested"),284,650,19,Gold);
 Box(550,637,405,48,Hue);
 Print(D.Locked?TEXT("A / Enter    Inspect lock"):Focus.Row<=RouteCompass::Mastery?
  TEXT("A / Enter    Highlight contract"):TEXT("A / Enter    Open details"),752,649,20,Ink,true);
 Print(TEXT("B / Esc    Contracts"),1136,650,19,Snow,true);
}
