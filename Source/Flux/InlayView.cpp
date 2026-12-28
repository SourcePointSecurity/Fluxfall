#include "Inlay.h"
#include "Field.h"
#include "CrewRules.h"
#include "Hero.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"

namespace InlayArt
{
 // Spread first-open image decoding over several frames. Always prioritize
 // the highlighted piece. A failed import is tried once and shown as a sigil.
 static bool Image(AFluxHUD& H,int Id,float X,float Y,float Side,bool Bright,int& Budget)
 {
  static TStrongObjectPtr<UTexture2D> Icons[Filigree::Pieces];
  static bool Tried[Filigree::Pieces]={};
  if(!Tried[Id]&&Budget>0){
   --Budget;Tried[Id]=true;
   Icons[Id].Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Portraits")/
     FString::Printf(TEXT("Inlay%d.png"),Id)));
  }
  auto* T=Icons[Id].Get();
  if(!IsValid(T)||!T->GetSizeX()||!T->GetSizeY())return false;
  H.DrawTexture(T,X,Y,Side,Side,0,0,1,1,Bright?FLinearColor::White:FLinearColor(.75f,.8f,.86f,.76f));
  return true;
 }
}

FLinearColor FInlay::Tint(int Set)
{
 static const FLinearColor Hues[]={{.15f,.78f,.78f},{1,.33f,.09f},{.55f,.35f,1},
  {1,.74f,.24f},{.33f,.78f,.19f},{.18f,.52f,1}};
 return Set>=0&&Set<Filigree::Sets?Hues[Set]:FLinearColor(.71f,.82f,.87f);
}
const TCHAR* FInlay::Name(int Set)
{
 static const TCHAR* const Sets[]={TEXT("Quay"),TEXT("Kiln"),TEXT("Loom"),TEXT("Choir"),TEXT("Reef"),TEXT("Gale")};
 return Set>=0&&Set<Filigree::Sets?Sets[Set]:TEXT("None");
}
namespace InlayNotes
{
 static const TCHAR* SocketName(int I){
  static const TCHAR* const Names[]={TEXT("clasp"),TEXT("cuff"),TEXT("gorget"),TEXT("greave")};
  return I>=0&&I<4?Names[I]:TEXT("");
 }
 struct FInfo {const TCHAR* Title;const TCHAR* Pair;const TCHAR* Effect;const TCHAR* Full;const TCHAR* Detail;};
 static const FInfo Info[]={
  {TEXT("Harbor lock"),TEXT("Hold aim for 0.5s. Hit a regular foe."),TEXT("Stagger that enemy for 0.7s."),
   TEXT("Stagger up to 4 foes within 4.5 m."),TEXT("Bosses ignore this effect.")},
  {TEXT("Fire ring"),TEXT("Reload at least half a magazine."),TEXT("Hit within 5s to ignite a target."),
   TEXT("Burn the ground for two pulses."),TEXT("Hit up to 4 foes within 4.2 m.")},
  {TEXT("Double weave"),TEXT("Cast two different spells within 6s."),TEXT("Recover up to 8 mana."),
   TEXT("Also shorten the first spell's wait"),TEXT("by up to 1.8s. At least 0.25s stays.")},
  {TEXT("Quiet peal"),TEXT("While power recharges, land two"),TEXT("crits in 4s. Cut the wait by up to 1.6s."),
   TEXT("Also clear up to 3 hostile bolts"),TEXT("within 5.75 m of you.")},
  {TEXT("Living shell"),TEXT("Dash within 4s of losing health."),TEXT("Undo the last hit up to 6% max HP."),
   TEXT("Also shield up to 8% of max HP."),TEXT("Shield gains stop at 50% max HP.")},
  {TEXT("Second wind"),TEXT("Dash and land a shot within 2.5s."),TEXT("Return up to a sixth of a magazine."),
   TEXT("Also ready your next dash."),TEXT("Gain one extra dash per activation.")}
 };
 static FString ActiveSets(int Code){
  FString S;
  for(int Set=0;Set<Filigree::Sets;++Set){
   const int N=Filigree::Tier(Code,Set);
   if(N){
    if(!S.IsEmpty())S+=TEXT("   +   ");
    S+=FString::Printf(TEXT("%s %s"),FInlay::Name(Set),N==4?TEXT("full"):TEXT("pair"));
   }
  }
  return S.IsEmpty()?FString(TEXT("No active bonus")):S;
 }
}
FString FInlay::Summary(int Code)
{
 return InlayNotes::ActiveSets(Code);
}
const TCHAR* FInlay::SocketName(int Slot)
{
 return InlayNotes::SocketName(Slot);
}
bool FInlay::Portrait(AFluxHUD& H,int Id,float X,float Y,float Side,bool Bright,int& Budget)
{
 return Filigree::Valid(Id)&&InlayArt::Image(H,Id,X,Y,Side,Bright,Budget);
}
FString FInlay::Item(int Id)
{
 return Filigree::Valid(Id)?FString::Printf(TEXT("%s %s"),Name(Filigree::Group(Id)),InlayNotes::SocketName(Filigree::Socket(Id))):FString(TEXT("None"));
}

void FInlay::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 using namespace Filigree;
 if(!F.P||!Active||!Valid(Cursor.AtId)||C.SizeX<1||C.SizeY<1)return;
 const auto& P=*F.P;
 const int Id=Cursor.AtId,Set=Group(Id),Slot=Socket(Id),Worn=Kit(P),Bag=P.InlayBag;
 const bool Own=Has(Bag,Id),On=At(Worn,Slot)==Id;
 const int Project=Toggle(Worn,Id),N=Count(Worn,Set),After=Count(Project,Set);
 const int Goal=Pin(Bag,P.InlayPin),NextId=Next(Bag,Goal,P.CampaignSeed);
 const bool Focused=Goal==Id;
 const int NewTarget=Pin(Bag,Id);
 const auto& Info=InlayNotes::Info[Set];
 const FLinearColor Ink(.002f,.006f,.014f),Card(.01f,.023f,.042f),Tile(.019f,.046f,.071f),Deep(.006f,.014f,.029f);
 const FLinearColor White(.95f,.98f,1),Mute(.51f,.67f,.77f),Line(.06f,.12f,.16f),Gold(1,.67f,.21f);
 const FLinearColor Mint(.13f,.93f,.78f),Accent=Tint(Set);
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 const float L=(C.SizeX-1280*U)*.5f,T=(C.SizeY-720*U)*.5f;
 auto Box=[&](float X,float Y,float W,float Height,FLinearColor Color){
  H.DrawRect(Color,L+X*U,T+Y*U,W*U,Height*U);
 };
 auto Text=[&](const FString& S,float X,float Y,float SizePx,FLinearColor Color,bool Mid=false){
  FluxText(&C,S,L+X*U,T+Y*U,SizePx*U,Color,Mid);
 };
 int Imports=3;
 auto Icon=[&](int J,float X,float Y,float Side,bool Bright){
  if(InlayArt::Image(H,J,L+X*U,T+Y*U,Side*U,Bright,Imports))return;
  const auto Hue=Tint(Group(J));
  for(int I=0;I<4;I++){
   const float SizePx=(I==Socket(J)?.45f:.19f)*Side;
   Box(X+(.21f+.17f*I)*Side,Y+(Side-SizePx)*.5f,.085f*Side,SizePx,Hue);
  }
 };
 const FString StatusText=On?TEXT("EQUIPPED"):Own?TEXT("OWNED"):Focused?TEXT("TARGETED"):TEXT("LOCKED");
 const FString Recovery=Beat.Delay[Set]>0?FString::Printf(TEXT("%.1fs left of %.0fs"),Beat.Delay[Set],Rest(Set)):FString::Printf(TEXT("%.0fs recovery"),Rest(Set));
 const FString PairText=Set==Kiln?FString::Printf(TEXT("Hit in 5s to deal %.1f twice."),Ember(P.Level)):FString(Info.Effect);
 const FString Gain=Set==Gale?FString::Printf(TEXT("+%d ammo or up to 0.45s off reload."),WindRounds(P.Magazine())):PairText;
 if(Viewer.Viewing){
  Box(-L/U,-T/U,456+L/U,720+2*T/U,Ink);Box(456,-T/U,824+L/U,82+T/U,Card);Box(456,620,824+L/U,100+T/U,Card);
  Box(39,41,54,4,Accent);
  Text(TEXT("ATELIER     /     INSPECTION"),39,63,17,Accent);
  Text(Item(Id),37,100,41,White);
  Text(StatusText+TEXT("     /     ")+Recovery,40,165,17,Gold);
  Box(40,206,374,1,Line);
  Text(TEXT("2 PIECES"),40,231,16,Accent);
  Text(Info.Pair,40,262,18,White);Text(Gain,40,288,18,White);
  Text(FString(TEXT("4 PIECES    /    "))+Info.Title,40,346,16,Accent);
  Text(Info.Full,40,377,18,White);Text(Info.Detail,40,403,18,White);
  Box(40,470,374,1,Line);
  Text(TEXT("YOUR FIT"),40,500,16,Mute);
  Text(InlayNotes::ActiveSets(Worn),40,529,22,White);
  Text(TEXT("Inspecting leaves your kit unchanged."),40,653,17,Mute);
  Text(FString::Printf(TEXT("PIECE     %02d    OF    24"),Id+1),866,31,18,Accent,true);
  Text(TEXT("Right stick   /   Arrows   /   Drag      Rotate"),865,638,19,White,true);
  Text(TEXT("B   /   Esc   /   Right click      Back"),865,672,17,Mute,true);
  return;
 }
 H.DrawRect(Ink,0,0,float(C.SizeX),float(C.SizeY));
 Box(38,20,54,4,Mint);
 Text(TEXT("Armor Atelier"),36,30,42,White);
 Text(FString::Printf(TEXT("EXPEDITION    /    %s"),Crew::Name(P.Hero)),352,49,18,Mint);
 Text(TEXT("COLLECTION"),798,24,15,Mute);
 Text(FString::Printf(TEXT("%02d / 24"),Size(Bag)),920,20,21,White);
 for(int I=0;I<Pieces;++I)Box(798+I*18.5f,58,16,6,Has(Bag,I)?Tint(Group(I)):Line);
 Text(FString::Printf(TEXT("Keep %d"),(FMath::Max(1,P.Wave)-1)/4+1),1156,24,16,Mute,true);
 Box(39,87,1202,1,Line);
 Text(TEXT("SETS"),47,107,16,Mute);
 for(int K=0;K<Slots;K++){
  const float X=178+124*K;
  Text(InlayNotes::SocketName(K),X+58,104,19,K==Slot?White:Mute,true);
  if(K==Slot)Box(X+40,130,36,2,Accent);
 }
 // Spotlight the item first so the selected piece never waits on the grid.
 Box(691,104,550,453,Card);
 Box(691,104,4,129,Accent);
 Box(707,114,125,115,Deep);
 Icon(Id,711,113,117,true);
 Text(Item(Id),855,117,34,White);
 Text(StatusText,857,165,16,On?Mint:Own?White:Gold);
 Text(Recovery,1039,165,16,Mute);
 Text(FString::Printf(TEXT("%d of 4 worn"),N),857,199,17,Accent);
 for(int I=0;I<4;++I)Box(994+I*53,205,46,7,I<N?Accent:Line);
 Box(710,244,507,1,Line);
 Text(TEXT("PAIR    /    2 PIECES"),716,259,16,N==2||N==3?Mint:Accent);
 Text(Info.Pair,716,284,19,White);Text(Gain,716,307,19,White);
 Text(FString(TEXT("4 PIECES    /    "))+Info.Title,716,351,16,N==4?Mint:Accent);
 Text(Info.Full,716,376,19,White);Text(Info.Detail,716,399,19,White);
 Box(706,441,520,101,Deep);
 Text(TEXT("ACTIVE"),722,456,15,Mute);
 Text(InlayNotes::ActiveSets(Worn),861,451,21,White);
 Text(On?TEXT("IF REMOVED"):Own?TEXT("IF FITTED"):TEXT("PREVIEW"),722,487,15,Mute);
 Text(InlayNotes::ActiveSets(Project),861,482,21,Accent);
 const FString ChangeText=FString::Printf(TEXT("%s    %d / 4    to    %d / 4"),Name(Set),N,After);
 Text(ChangeText,722,515,16,Mute);
 if(!On&&Valid(At(Worn,Slot)))Text(FString(TEXT("Replaces "))+Item(At(Worn,Slot)),1002,515,16,Gold);
 else if(N<2&&After<2)Text(TEXT("Match two for a bonus."),1002,515,16,Gold);
 else if(After==4)Text(TEXT("Full replaces pair."),1002,515,16,Gold);
 else if(N==4)Text(TEXT("Back to pair."),1002,515,16,Gold);
 for(int S=0;S<Sets;++S){
  const auto Hue=Tint(S);
  const float Y=138+70.5f*S;
  const int Equipped=Count(Worn,S);
  Box(40,Y,132,65,S==Set?Tile:Card);
  Box(40,Y,4,65,Hue);
  Text(Name(S),57,Y+6,22,Hue);
  Text(Equipped==4?TEXT("FULL SET"):Equipped>=2?TEXT("PAIR"):Equipped==1?TEXT("1 worn"):TEXT("0 worn"),
    58,Y+36,15,Equipped>=2?White:Mute);
  for(int K=0;K<Slots;++K){
   const float X=178+124*K;
   const int J=S*4+K;
   const bool Pick=Id==J,Have=Has(Bag,J),Wear=At(Worn,K)==J,Aim=Goal==J;
   Box(X,Y,118,65,Pick?White:Wear?Hue:Aim?Gold:Have?Tile:Card);
   if(Pick||Wear||Aim){
    const float B=Pick?3.f:1.f;
    Box(X+B,Y+B,118-B*2,65-B*2,Pick?FLinearColor(.046f,.114f,.17f):Deep);
   }
   Icon(J,X+4,Y+4,57,Have||Pick);
   Text(Wear?TEXT("On"):Have?TEXT("Fit"):Aim?TEXT("Pin"):TEXT("Lock"),X+87,Y+22,16,Wear?Mint:Aim?Gold:Have?White:Mute,true);
   if(Wear||Aim||Pick)Box(X+73,Y+48,28,3,Wear?Mint:Aim?Gold:White);
  }
 }
 Box(40,573,1201,65,Tile);
 Box(40,573,4,65,Gold);
 if(NoticeTime>0&&NoticeId==Id){
  Text(Notice,60,584,19,White);
 }else if(NextId>=0){
  Text((Goal<0?FString(TEXT("Next find     /     ")):FString(TEXT("Pinned first     /     ")))+Item(NextId),60,584,19,Gold);
 }else Text(TEXT("Collection complete     /     All six sets"),60,584,19,Gold);
 if(NextId<0)Text(TEXT("Each operator keeps a separate fit, including when you recall a saved build."),60,610,16,Mute);
 else{
  Text(TEXT("Earn a piece in districts 1 and 3 of each keep, at its warden or from a paid side victory."),60,610,16,Mute);
  Text(Goal>=0?TEXT("Your set fills first."):TEXT("Pin a piece to get it next."),853,585,17,White);
  Text(TEXT("Every award is a new piece."),853,610,16,Mute);
 }
 Text(TEXT("D-pad / Arrows    Select"),41,651,16,Mute);
 Text(TEXT("LB RB / Q E    Owned"),296,651,16,Mute);
 Text(TEXT("Wheel    Browse all"),520,651,16,Mute);
 Text(TEXT("Use two pairs or one full set. Your plate stays on."),790,651,16,Mute);
 Text(On?TEXT("A / Enter / Click    Remove"):Own?TEXT("A / Enter / Click    Fit"):TEXT("A / Enter    Locked"),41,681,18,Own?Mint:Mute);
 Text(NewTarget<0?TEXT("Set complete"):NewTarget==Goal?TEXT("X / R    Unpin"):TEXT("X / R    Pin"),296,681,18,NewTarget<0?Mute:Gold);
 Text(Redo?TEXT("Y / C    Redo"):TEXT("Y / C    Undo"),520,681,18,Change.ValidFor(P)?White:Mute);
 Text(TEXT("R3 / I / MMB    Inspect"),790,681,18,White);
 Text(TEXT("B / Esc / RMB    Back"),1062,681,17,White);
}
