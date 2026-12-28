#include "DungeonTrail.h"
#include "Field.h"
#include "VaultPlan.h"
#include "Campaign.h"
#include "AuroraBook.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "ImageUtils.h"

namespace AuroraDesk
{
 UTexture2D* Cover()
 {
  static TStrongObjectPtr<UTexture2D> Atlas;
  static bool Tried=false;
  if(!Tried){
   Tried=true;
   const FString File=FPaths::ProjectContentDir()/TEXT("Portraits/Vaults.png");
   if(FPaths::FileExists(File))Atlas.Reset(FImageUtils::ImportFileAsTexture2D(File));
  }
  return Atlas.Get();
 }
 const FLinearColor Ink(.003f,.006f,.014f),Deep(.012f,.023f,.039f),Base(.019f,.039f,.063f),
  White(.92f,.98f,1),Grey(.52f,.66f,.77f),Dull(.08f,.145f,.21f),Gold(1,.64f,.23f);
 const FLinearColor Hues[]={FLinearColor(.17f,1.f,.75f),FLinearColor(1.f,.44f,.17f),FLinearColor(.31f,.68f,1.f)};
 struct FPanel
 {
  AFluxHUD& H;
  UCanvas& C;
  float S,L,T;
  FPanel(AFluxHUD& HIn,UCanvas& CIn):H(HIn),C(CIn){
   S=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);L=(C.SizeX-1280*S)*.5f;T=(C.SizeY-720*S)*.5f;
  }
  void Rect(float X,float Y,float W,float Height,FLinearColor Tint){
   H.DrawRect(Tint,L+X*S,T+Y*S,W*S,Height*S);
  }
  void Type(const FString& Text,float X,float Y,float Size,FLinearColor Tint,bool Center=false){
   FluxText(&C,Text,L+X*S,T+Y*S,Size*S,Tint,Center);
  }
 };
}

void FDungeonTrail::Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const
{
 using namespace AuroraDesk;
 const auto& P=*F.P;
 FPanel D(Hud,C);
 const auto Tint=Hues[Row];
 const auto* Stop=Checkpoint(P,Row);
 const int Stage=P.DungeonStage(Row);
 const bool Access=Available(P,Row);
 Hud.DrawRect(Ink,0,0,float(C.SizeX),float(C.SizeY));
 D.Rect(0,0,1280,4,Tint);
 D.Type(TEXT("EXPEDITION    /    SIDE ROUTES"),50,22,18,Tint);
 D.Type(TEXT("Solo dungeons"),48,45,41,White);
 D.Type(TEXT("Three rooms. Each gate saves your place."),477,54,19,Grey);
 D.Rect(1006,41,221,41,Tint);
 D.Type(Risk?TEXT("VETERAN"):TEXT("STANDARD"),1116,50,19,Ink,true);
 auto* CoverImage=Cover();
 for(int Z=0;Z<3;++Z){
  const bool Pick=Row==Z,Enter=Available(P,Z);
  const auto* Prev=Checkpoint(P,Z);
  const auto Hue=Hues[Z];
  const int ClearCount=Wins(P,Z);
  const float X=50+398*Z;
  D.Rect(X-2,106,384,296,Pick?Hue:Dull);
  D.Rect(X,108,380,292,Pick?Base:Deep);
  if(CoverImage){
   const FLinearColor Amount=Pick?FLinearColor::White:Enter?FLinearColor(.58f,.66f,.74f):FLinearColor(.32f,.4f,.47f);
   Hud.DrawTexture(CoverImage,D.L+X*D.S,D.T+108*D.S,380*D.S,175*D.S,0,(Z*512.f+18.f)/1536.f,1,476.f/1536.f,Amount);
  }
  D.Rect(X,283,380,Pick?5.f:2.f,Pick?Hue:Dull);
  D.Rect(X+12,120,123,29,Ink);
  D.Type(!Enter?TEXT("LOCKED"):Prev?TEXT("RESUME"):ClearCount?TEXT("REPLAY"):TEXT("NEW"),X+73,125,16,Enter?Hue:Grey,true);
  D.Type(VaultPlan::Name(Z),X+18,299,26,Enter?White:Grey);
  D.Type(FString::Printf(TEXT("%s   /   %s"),P.Gun(AuroraBook::Weapon(Z)).Name,
   Z==0?TEXT("Bow"):Z==1?TEXT("Arc welder"):TEXT("Flak LMG")),X+18,335,19,Hue);
  if(Prev)D.Type(FString::Printf(TEXT("Room %d     /     %d caches     /     %s"),Prev->Chamber+1,
    AuroraRoute::CountBits(Prev->Cabinets),Prev->Grade?TEXT("Veteran"):TEXT("Standard")),X+18,367,16,Grey);
  else if(!Enter)D.Type(FString::Printf(TEXT("Previous dungeon or sector %d"),1+Z*4),X+18,367,17,Grey);
  else D.Type(FString::Printf(TEXT("%s     /     %d clears"),FluxRun::Name(33+Z),ClearCount),X+18,367,17,Grey);
 }
 D.Rect(49,422,1178,175,Deep);D.Rect(49,422,4,175,Tint);
 if(Honours){
  const auto Marks=P.DungeonStops.IsValidIndex(Row)?P.DungeonStops[Row].Stamps:0;
  constexpr const TCHAR* Titles[]={TEXT("Gatebreaker"),TEXT("Archivist"),TEXT("Unbroken"),TEXT("Night watch"),TEXT("Full circuit"),TEXT("Aurora")};
  constexpr const TCHAR* Rules[]={TEXT("Clear the dungeon"),TEXT("All three caches in one run"),TEXT("No falls in a full run"),
   TEXT("Win on Veteran"),TEXT("All three boss stations"),TEXT("All five goals on one Veteran run")};
  for(int J=0;J<6;++J){
   const float X=75+386*(J%3),Y=435+76*(J/3);
   const bool Owned=(Marks&(1<<J))!=0;
   D.Rect(X,Y+5,19,19,Owned?Tint:Dull);
   if(!Owned)D.Rect(X+3,Y+8,13,13,Deep);
   D.Type(Titles[J],X+33,Y,22,Owned?Tint:White);
   D.Type(Rules[J],X+33,Y+30,17,Grey);
  }
 }else{
  const TCHAR* Rule=Row==0?TEXT("Shutters boost critical hits."):Row==1?TEXT("Valves recharge mana."):TEXT("Locks restore shields.");
  const TCHAR* Danger=Row==0?TEXT("Evade crosswise flares."):Row==1?TEXT("Sidestep furnace blasts."):TEXT("Escape the three-way surge.");
  const FString Next=VaultPlan::Name(Row,Stop?Stop->Chamber:0);
  D.Type(Stop?TEXT("CHECKPOINT"):TEXT("ENTRY"),76,436,16,Tint);
  D.Type(Next,76,460,25,White);
  D.Type(Rule,76,501,18,White);
  D.Type(Risk?Danger:TEXT("Hold LT / right mouse at stations."),76,528,17,Grey);
  D.Type(Risk?TEXT("Stronger foes and regular pulses."):TEXT("One hidden cache per room."),76,558,17,Grey);
  D.Rect(426,442,1,132,Dull);D.Rect(819,442,1,132,Dull);
  for(int I=0;I<2;++I){
   const float X=450+395*I;
   const bool Earned=Stage>I;
   D.Type(I?(Earned?TEXT("ENHANCED"):TEXT("SECOND TRAIT")):(Earned?TEXT("OWNED"):TEXT("GUARANTEED ON FIRST CLEAR")),X,436,16,Earned?Tint:Gold);
   D.Type(AuroraBook::Perk(Row,I!=0),X,460,25,White);
   D.Type(AuroraBook::Effect(Row,I!=0),X,502,17,White);
   if(I)D.Type(TEXT("Repeat on Veteran or open"),X,533,17,Grey);
   else D.Type(FString::Printf(TEXT("%d%% base power. Full at LV 120."),
     FMath::RoundToInt(100*AuroraBook::Attunement(1,AuroraBook::Weapon(Row),P.Level))),X,533,17,Grey);
   D.Type(I?TEXT("all 3 caches on a repeat run."):TEXT("Win 6 times for Aurora rarity."),X,558,17,Grey);
  }
 }
 const bool Retry=Stop&&Stop->Grade;
 const FString Foot=Warning>0?Notice:Honours?FString(TEXT("Y / F    Show rewards")):Retry?
   FString(TEXT("X / R twice    Lower to Standard and keep your checkpoint")):
   FString(TEXT("Left / Right    Destination          Up / Down    Difficulty          Y / F    Honours"));
 D.Type(F.SaveFail?TEXT("Save failed. Progress is held in this session only."):Foot,640,612,18,F.SaveFail||Warning>0?Gold:Grey,true);
 D.Rect(0,652,1280,68,Base);
 D.Type(Honours?TEXT("Y / F    Rewards"):!Access?TEXT("LOCKED"):Stop?TEXT("A / Enter    Resume"):TEXT("A / Enter    Deploy"),52,672,22,Tint);
 D.Type(TEXT("B / Esc    Return to contracts"),1028,674,19,White,true);
}

void FDungeonTrail::Results(AFluxHUD& Hud,const AField& F,UCanvas& C)const
{
 using namespace AuroraDesk;
 FPanel D(Hud,C);
 const FLinearColor Hue=Hues[Visit.Zone];
 D.Rect(0,0,1280,720,FLinearColor(.002f,.008f,.016f,.43f));
 D.Rect(187,208,906,304,Deep);D.Rect(187,208,906,5,Hue);
 D.Type(VaultPlan::Name(Visit.Zone).ToUpper(),640,236,21,Hue,true);
 if(F.Dead){
  D.Type(TEXT("Retrying this room"),640,290,41,Gold,true);
  D.Type(TEXT("Your gear, stations, guard keys and caches stay with you."),640,361,21,White,true);
  D.Type(TEXT("B / Esc    Leave this checkpoint and return to the junction"),640,419,19,Grey,true);
 }else if(!Paid){
  D.Type(Result,640,290,41,White,true);
  D.Type(FString::Printf(TEXT("Entering room  %d / 3"),Visit.Room+2),640,360,23,Hue,true);
  D.Type(TEXT("Return from a junction to continue this run."),640,417,19,Grey,true);
 }else{
  D.Type(Result,640,274,31,F.P->LootColor(AuroraBook::Weapon(Visit.Zone)),true);
  D.Type(FString::Printf(TEXT("+%d weapon XP     /     +%d Alloy     /     Clear %d"),Mastery,Metal,Wins(*F.P,Visit.Zone)),640,323,20,White,true);
  const bool Advanced=F.P->DungeonStage(Visit.Zone)>1;
  D.Type(FString::Printf(TEXT("%s%s     %s"),NewTrait?TEXT("Unlocked   /   "):TEXT(""),
    AuroraBook::Perk(Visit.Zone,Advanced),AuroraBook::Effect(Visit.Zone,Advanced)),640,365,20,Gold,true);
  const TCHAR* Names[]={TEXT("Clear"),TEXT("All caches"),TEXT("No falls"),TEXT("Veteran"),TEXT("Circuit"),TEXT("Aurora")};
  for(int I=0;I<6;++I){
   const bool Done=(Medal&(1<<I))!=0;
   const float X=222+140*I;
   D.Rect(X,415,132,4,Done?Hue:Dull);
   D.Type(Names[I],X+66,430,17,Done?White:Grey,true);
  }
 }
 if(F.SaveFail)D.Type(TEXT("Save failed. Check free space."),640,472,17,Gold,true);
}
