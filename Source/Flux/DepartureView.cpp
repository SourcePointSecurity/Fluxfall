#include "Wayfinder.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"

namespace Departure
{
static bool Picture(AFluxHUD& H,int N,float X,float Y,float W,float Height)
{
 static TStrongObjectPtr<UTexture2D> Images[Count];
 static bool Tried[Count]={};
 auto& Image=Images[N];
 if(!Tried[N]){
  Tried[N]=true;
  Image.Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Portraits")/
   FString::Printf(TEXT("Departure%d.png"),N+1)));
 }
 if(!Image.IsValid()||Image->GetSizeX()<=0||Image->GetSizeY()<=0)return false;
 const float Ratio=float(Image->GetSizeX())/Image->GetSizeY();
 const float U=FMath::Min(1.f,W/(Height*Ratio)),V=FMath::Min(1.f,Height*Ratio/W);
 H.DrawTexture(Image.Get(),X,Y,W,Height,(1-U)*.5f,(1-V)*.5f,U,V);
 return true;
}
}

void FDepartures::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 using namespace Departure;
 if(!Nav.Open||!F.P||Nav.Place<0||Nav.Place>=Count)return;
 const float K=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 const float L=(C.SizeX-K*1280)*.5f,T=(C.SizeY-K*720)*.5f;
 const FLinearColor Ink(.004f,.012f,.023f),Tile(.012f,.036f,.057f),Rule(.047f,.106f,.14f),
  Pale(.47f,.69f,.76f),White(.92f,.97f,1),Mint(.19f,.96f,.79f),Gold(1,.68f,.22f),
  Peach(1,.46f,.28f),Accent(.036f,.22f,.23f);
 const auto Box=[&](float X,float Y,float W,float Height,FLinearColor Tint){
  H.DrawRect(Tint,L+K*X,T+K*Y,W*K,Height*K);
 };
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor Tint,bool Mid=false){
  FluxText(&C,S,L+K*X,T+K*Y,Size*K,Tint,Mid);
 };
 auto Art=[&](int I,float X,float Y,float W,float High){
  if(Picture(H,I,L+K*X,T+K*Y,W*K,High*K))return;
  // Missing optional art leaves the entire menu usable.
  Box(X,Y,W,High,Rule);
  for(int J=0;J<13;++J){
   const float Rise=(1+(J*J+3*I+8)%13)*High/15.f;
   Box(X+W*J/13,Y+High-Rise,W/13+.1f,Rise,J%2?Tile:Ink);
  }
  Text(FString::Printf(TEXT("%02d"),I+1),X+W*.5f,Y+.29f*High,.42f*High,Mint,true);
 };
 const bool ReadOnly=F.P->ReadOnly();
 H.DrawRect(Ink,0,0,float(C.SizeX),float(C.SizeY));
 Box(40,27,5,55,Mint);
 Text(TEXT("PVE EXPEDITION"),61,23,17,Mint);
 Text(Nav.Help?TEXT("How progress works"):TEXT("Departures"),60,42,36,White);
 const int Secured=(F.P->Wave-1)/Driftbound::Rooms;
 Text(FString::Printf(TEXT("Sector %d     /     %d %s secured"),F.P->Wave,Secured,
      Secured==1?TEXT("keep"):TEXT("keeps")),510,23,19,Pale);
 Text(ReadOnly?TEXT("Read only    /    Travel unavailable"):F.SaveFail?TEXT("Save failed    /    Check storage"):
  Nav.Help?TEXT("Progress belongs to this expedition."):Secured==0?TEXT("Finish a keep to open sector 5."):
  Secured<9?FString::Printf(TEXT("%d more %s to open %s."),3-Secured%3,Secured%3==2?TEXT("keep"):TEXT("keeps"),
       Secured<3?TEXT("Salt Cathedral"):Secured<6?TEXT("Hollow Dynamo"):TEXT("Celestial Loom")):
       FString(TEXT("All three Summits are open.")),510,50,19,ReadOnly||F.SaveFail?Peach:White);
 Box(996,29,244,47,Nav.Help?Mint:Rule);
 Text(Nav.Help?TEXT("B / Esc    Departures"):TEXT("Y / F    How it works"),1118,41,21,Nav.Help?Ink:White,true);
 Box(40,643,1200,2,Rule);
 if(Nav.Help){
  const auto Lesson=[&](int N,int I,const TCHAR* Name,const TCHAR* Key,const TCHAR* A,const TCHAR* B,const TCHAR* D,
                         const TCHAR* Sub,const TCHAR* E,const TCHAR* G,const TCHAR* J){
   const float X=40+N*404;
   Box(X,106,392,511,Tile);Art(I,X,106,392,160);
   Box(X,264,392,3,N==1?Gold:Mint);
   Text(Name,X+21,282,27,White);
   Text(Key,X+21,332,17,Mint);
   Text(A,X+21,359,20,White);Text(B,X+21,385,20,White);Text(D,X+21,411,20,White);
   Text(Sub,X+21,466,17,Gold);
   Text(E,X+21,493,20,White);Text(G,X+21,519,20,White);Text(J,X+21,545,20,White);
  };
  Lesson(0,Keeps,TEXT("01    Start a keep"),TEXT("PICK YOUR REWARD"),
   TEXT("Discovery seeks a missing gun."),TEXT("Mastery trains a gun you own."),TEXT("Sign at the contract desk."),
   TEXT("MOVE FORWARD"),TEXT("Clear three districts and a warden."),TEXT("One keep opens sector 5."),TEXT("Three keeps finish a chapter."));
  Lesson(1,Theatre,TEXT("02    Retry and resume"),TEXT("AFTER DEFEAT"),
   TEXT("Retry the current keep sector."),TEXT("Keep earned gear and XP."),TEXT("Your contract stays signed."),
   TEXT("OPTIONAL TRIPS"),TEXT("Look for a saved room or act."),TEXT("Return to claim a saved chest."),TEXT("Only keeps advance your sector."));
  Lesson(2,Rewards,TEXT("03    Plan your next trip"),TEXT("BEFORE YOU SIGN"),
   TEXT("Compare gear in Loadouts."),TEXT("In Loadouts, L3 / T suggests a kit."),TEXT("Set a scored keep for bonus XP."),
   TEXT("COLLECT YOUR REWARDS"),TEXT("Check Journey ranks for parcels."),TEXT("Open a card for full details."),TEXT("Confirm at the activity desk."));
  Text(TEXT("Atlas shortcuts"),40,664,19,Mint);
  Text(TEXT("LB / Q    The Last Signal"),235,664,19,White);
  Text(TEXT("X / R    Hanging Estuary"),558,664,19,White);
  Text(TEXT("RB / E    Field notes"),896,664,19,White);
  return;
 }
 for(int I=0;I<Count;++I){
  const bool Selected=I==Nav.Place;
  const auto& Card=Cards[I];
  const float X=40+244*(I%3),Y=101+149*(I/3);
  if(Selected)Box(X-4,Y-4,240,144,Mint);
  Box(X,Y,232,136,Selected?Accent:Tile);
  Art(I,X,Y,232,73);
  const bool Next=Suggested(I);
  if(Next||Card.Ready){
   Box(X+8,Y+8,81,25,Next?Gold:Mint);
   Text(Next?TEXT("NEXT"):TEXT("READY"),X+48,Y+11,16,Ink,true);
  }
  if(Selected){
   Box(X+190,Y+8,34,25,Mint);
   Box(X+198,Y+19,14,3,Ink);
   for(int J=0;J<=5;J++)Box(X+207+J,Y+14+J,2,13-2*J,Ink);
  }
  Text(Card.Name,X+13,Y+77,23,White);
  Text(Card.State,X+13,Y+106,18,Card.Locked?Gold:Card.Ready?Mint:Selected?White:Pale);
 }
 const auto& D=Cards[Nav.Place];
 Box(780,101,460,434,Tile);
 Art(Nav.Place,780,101,460,139);
 Box(794,115,190,29,Ink);
 Text(D.Locked?TEXT("LOCKED"):Suggested(Nav.Place)?TEXT("SUGGESTED"):D.Ready?TEXT("READY"):TEXT("ACTIVITY"),
  889,120,17,D.Locked||Suggested(Nav.Place)?Gold:Mint,true);
 const int Options=Choices(Nav.Place);
 if(Options>1){
  Box(1088,197,138,31,Ink);
  Text(FString::Printf(TEXT("Option  %d / %d"),Nav.Slot[Nav.Place]+1,Options),1157,202,18,White,true);
 }
 Box(780,239,460,3,D.Locked?Gold:Mint);
 Text(D.Title,802,250,28,White);
 Text(D.Action,802,288,20,D.Locked?Gold:White);
 Text(D.Advice,802,315,20,Pale);
 Box(802,349,416,1,Rule);
 Text(Nav.Place==Builds?TEXT("EQUIPPED"):Nav.Place==Rewards&&!D.Ready?TEXT("NEXT MILESTONE"):
   Nav.Place==Wetlands||Nav.Place==Lantern?TEXT("REWARD PREVIEW"):TEXT("REWARD"),802,360,16,Gold);
 Text(D.Prize,802,384,D.Prize.Len()>30?21:24,White);
 Text(D.Detail,802,416,19,Pale);
 Box(801,465,418,51,ReadOnly?Rule:D.Locked?Gold:Mint);
 Text(ReadOnly?FString(TEXT("Read only")):FString::Printf(TEXT("A / Enter     %s"),*D.Button),1010,478,22,ReadOnly?Pale:Ink,true);

 // Persistent side trips have their own shortcut and do not change D-pad wrapping.
 auto Shortcut=[&](float X,const TCHAR* Key,const TCHAR* Name,const FString& Detail,
                   bool Open,bool Saved,FLinearColor Tone){
  const FLinearColor Color=ReadOnly?Pale:Tone;
  Box(X,555,592,74,Tile);
  Box(X,555,4,74,Color);
  Box(X+16,565,88,26,ReadOnly?Rule:Color);
  Text(ReadOnly?TEXT("Info"):Key,X+60,568,17,ReadOnly?Pale:Ink,true);
  Text(Name,X+118,565,21,White);
  Text(ReadOnly?TEXT("Read only"):!Open?TEXT("Sector 5"):Saved?TEXT("Saved"):TEXT("Open"),
       X+531,568,17,!Open||Saved?Gold:Pale,true);
  Text(Detail,X+17,597,18,!ReadOnly&&Saved?Color:Pale);
 };
 Shortcut(40,TEXT("X / R"),TEXT("Passages    /    Armor"),PartsLine,Gear.PartsOpen,Gear.Room>0,Mint);
 Shortcut(648,TEXT("L3 / T"),TEXT("Redoubt    /    Weapons"),DefenseLine,Gear.DefenseOpen,Gear.Wave>0,Gold);
 Text(TEXT("D-pad / Arrows    Browse"),40,665,18,White);
 Text(Options>1?TEXT("LB RB / Q E    Change option"):TEXT("Y / F    How progress works"),339,665,18,Options>1?Gold:Pale);
 Text(ReadOnly?TEXT("Travel unavailable"):TEXT("Choose here. Confirm at the desk."),677,665,18,Pale);
 Text(TEXT("B / Esc   Atlas"),1078,665,18,White);
}
