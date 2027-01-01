#include "Honors.h"
#include "Progress.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/HUD.h"

namespace Heirloom
{
 FRecord Inspect(const UFluxSave& P)
 {
  FRecord R;
  bool Seen[Arsenal::End]{},Family[Models]{};
  int Guns=0,Variants=0,Best=0,Books=0,Seals=0;
  for(const int I:P.Owned){
   if(I<0||I>=P.GunCount()||I>=Arsenal::End||Seen[I])continue;
   Seen[I]=true;++Guns;
   const int M=P.Gun(I).Model;
   if(M>=0&&M<Models&&!Family[M]){Family[M]=true;++Variants;}
   const int Rank=P.GunLevel(I);
   if(Rank>Best)Best=Rank;
  }
  for(int I=0;I<UFluxSave::SchoolCount;++I)if(P.SpellMK(I)>=5)++Books;
  for(int I=0;I<4;++I)if(P.SigilKnown&(1<<I))++Seals;
  // Original catalog goals remain stable as later collections grow.
  R.Add(0,Guns,3); R.Add(1,P.HonorClaims&1,1); R.Add(2,(P.HonorClaims>>1)&1,1); R.Add(3,Best,12);
  R.Add(4,Guns,40); R.Add(5,P.BossKills,6); R.Add(6,Books,6); R.Add(7,Seals,4);
  const int VeteranModels=P.OriginalAwards&1?47:P.OriginalAwards&4?53:P.OriginalAwards&16?57:P.OriginalAwards&64?61:P.OriginalAwards&256?Arsenal::FirstModel:P.OriginalAwards&1024?Arsenal::TideModel:Models;
  const int VeteranGuns=P.OriginalAwards&2?400:P.OriginalAwards&8?448:P.OriginalAwards&32?480:P.OriginalAwards&128?512:P.OriginalAwards&512?Arsenal::First:P.OriginalAwards&2048?Arsenal::Tide:Arsenal::End;
  R.Add(8,Variants,Variants<Models?VeteranModels:Models);R.Add(9,Guns,200);R.Add(10,Best,100);
  R.Add(11,Guns,Guns<Arsenal::End?VeteranGuns:Arsenal::End);
  return R;
 }
 struct FBadge
 {
  const TCHAR* Name;
  const TCHAR* Goal;
  const TCHAR* Tip;
  // Normalized crest in a 9x9 grid. A space lifts the pen between strokes.
  const char* Stroke;
 };
 static const FBadge Sheet[Count]={
  {TEXT("First flight"),TEXT("Own 3 different weapons."),TEXT("Defeat enemies for a new drop."),"042240628454483404 4048 244464"},
  {TEXT("Wayfinder"),TEXT("Open a gear cache."),TEXT("Walk into a gear crate in a sector."),"02408286480602 024482 4448 243563"},
  {TEXT("Gilt key"),TEXT("Claim an indoor strongbox."),TEXT("Claim either offer from sector 2."),"072534305071735534 0718 1627 2536 5263"},
  {TEXT("Edgecraft"),TEXT("Reach MK 12 on one weapon."),TEXT("Use it or train it in the Forge."),"266180713625 1447 2608 0728"},
  {TEXT("Quartermaster"),TEXT("Collect 40 weapons."),TEXT("New finds fill your armory."),"02408286480602 024482 4448 124372 1624 7664"},
  {TEXT("Breaker"),TEXT("Defeat 6 campaign wardens."),TEXT("Gauntlet duels are practice."),"401204264866846240 134373 254565 4043"},
  {TEXT("Sixth sense"),TEXT("Reach MK 5 in 6 schools."),TEXT("Each cast earns school XP."),"4048 1276 1672 42232546656342"},
  {TEXT("Night watch"),TEXT("Find all 4 elite sigils."),TEXT("Hunt Vanguard elites from sector 6."),"042241628466482604 2442644624 4042 4648"},
  {TEXT("Polyphony"),TEXT("Own all 168 weapon models."),TEXT("Variants count once per family."),"0440844804 2325 4246 6365"},
  {TEXT("Meridian"),TEXT("Collect 200 weapons."),TEXT("Keep one of every new find."),"0440844804 4048 0484 22426266462622"},
  {TEXT("Sun lance"),TEXT("Reach MK 100 on one weapon."),TEXT("Masterclass opens at MK 12."),"40246440 4448 15365575 0223 8263"},
  {TEXT("Crown jewel"),TEXT("Collect 1,400 weapons   /   100%."),TEXT("Last weapon enters drops at LV 1200."),"0233405382662602 3442544634 274867"}
 };
 static FLinearColor Metal(int Id)
 {
  if(Id==12)return FLinearColor(1,.63f,.12f);
  if(Id<=4)return FLinearColor(.15f,.87f,.81f);
  if(Id<=8)return FLinearColor(.50f,.67f,1);
  return FLinearColor(.9f,.48f,1);
 }
 void Badge(AHUD& H,int Id,float X,float Y,float Radius,bool Lit)
 {
  if(Id<1||Id>Count)return;
  const FLinearColor Rim=Lit?Metal(Id):FLinearColor(.13f,.20f,.26f);
  const FLinearColor Ink=Lit?FLinearColor(1,.93f,.74f):FLinearColor(.3f,.43f,.52f);
  auto Line=[&](float A,float B,float C,float D,FLinearColor Color,float W){
   H.DrawLine(X+A*Radius,Y+B*Radius,X+C*Radius,Y+D*Radius,Color,FMath::Max(1.f,W*Radius));
  };
  for(float S:{-1.f,1.f}){
   Line(0,-1,.78f*S,-.65f,Rim,.047f);
   Line(.78f*S,-.65f,.78f*S,.34f,Rim,.047f);
   Line(.78f*S,.34f,0,1,Rim,.047f);
   Line(.93f*S,-.39f,.93f*S,.1f,Rim,.045f);
   Line(.93f*S,.1f,1.05f*S,-.1f,Rim,.045f);
   Line(.22f*S,.9f,.61f*S,.57f,Rim,.04f);
   Line(0,-.86f,.33f*S,-.71f,Ink,.031f);
  }
  float A=0,B=0;bool Start=true;
  for(const char* P=Sheet[Id-1].Stroke;*P;){
   if(*P==' '){Start=true;++P;continue;}
   const float C=(*P++-'4')*.137f,D=(*P++-'4')*.142f;
   if(!Start)Line(A,B,C,D,Ink,.068f);
   Start=false;A=C;B=D;
  }
 }
 void Draw(AHUD& H,UCanvas& C,const FRecord& Stats,int Id,int Worn)
 {
  const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
  const float L=(C.SizeX-1280*U)*.5f,T=(C.SizeY-720*U)*.5f;
  const FLinearColor BG(.004f,.01f,.021f),Panel(.012f,.028f,.05f),On(.024f,.11f,.14f),
   White(.93f,.97f,1),Mint(.13f,.96f,.8f),Grey(.54f,.7f,.82f),Gold(1,.67f,.22f),Edge(.05f,.11f,.16f);
  auto Box=[&](float X,float Y,float W,float Height,FLinearColor Color){
   H.DrawRect(Color,L+X*U,T+Y*U,W*U,Height*U);
  };
  auto Label=[&](FString S,float X,float Y,float Size,FLinearColor Ink,bool Center=false){
   FluxText(&C,S,L+X*U,T+Y*U,Size*U,Ink,Center);
  };
  H.DrawRect(BG,0,0,C.SizeX,C.SizeY);
  Box(42,30,1196,4,Mint);
  Label(TEXT("CAMPAIGN    /    VAULT"),51,49,16,Mint);
  Label(TEXT("Insignia"),49,73,36,White);
  Label(FString::Printf(TEXT("%d / %d   EARNED"),Stats.Earned,Count),274,87,18,Gold);
  Label(Worn?FString::Printf(TEXT("Wearing    %s"),Sheet[Worn-1].Name):FString(TEXT("No insignia equipped")),519,87,18,White);
  Label(TEXT("Cosmetic    /    Armory display"),906,87,18,Grey);
  for(int I=0;I<Count;++I){
   const int K=I+1;
   const bool Have=Stats.CanWear(K);
   const float X=48+193*(I%Columns),Y=134+157*(I/Columns);
   const auto Dye=Metal(K);
   Box(X,Y,185,149,Id==K?On:Panel);
   if(Id==K){Box(X,Y,185,3,Mint);Box(X,Y,3,149,Mint);}
   Label(FString::Printf(TEXT("%02d"),K),X+13,Y+11,14,Grey);
   Badge(H,K,L+(X+92)*U,T+(Y+48)*U,34*U,Have);
   Label(Sheet[I].Name,X+92,Y+89,17,Have?White:Grey,true);
   Label(Worn==K?FString(TEXT("WORN")):Have?FString(TEXT("EARNED")):
    FString::Printf(TEXT("%d / %d"),Stats.Have[I],Stats.Need[I]),X+92,Y+113,15,Worn==K?Gold:Have?Dye:Grey,true);
   Box(X+13,Y+137,159,3,Edge);
   if(Stats.Have[I])Box(X+13,Y+137,159.f*Stats.Have[I]/Stats.Need[I],3,Dye);
  }
  const bool Ready=Stats.CanWear(Id);
  const auto& Row=Sheet[Id-1];
  Box(836,134,396,463,Panel);Box(836,134,396,3,Metal(Id));
  Badge(H,Id,L+1034*U,T+245*U,82*U,true);
  Label(Row.Name,1034,339,28,White,true);
  Label(Worn==Id?TEXT("WORN"):Ready?TEXT("EARNED"):TEXT("LOCKED"),1034,379,16,Ready?Gold:Grey,true);
  Label(((Id==9&&Stats.Need[8]==47)||(Id==12&&Stats.Need[11]==400))?TEXT("Original set complete."):Row.Goal,1034,419,18,White,true);
  Label(Row.Tip,1034,450,17,Grey,true);
  Box(863,501,342,1,Edge);
  Label(Stats.Next?TEXT("CLOSEST GOAL"):TEXT("COMPLETE"),1034,521,14,Mint,true);
  Label(Stats.Next?FString::Printf(TEXT("%s     %d / %d"),Sheet[Stats.Next-1].Name,Stats.Have[Stats.Next-1],
   Stats.Need[Stats.Next-1]):FString(TEXT("All twelve insignia earned")),1034,548,18,White,true);
  Box(49,629,1182,2,Edge);
  Label(TEXT("D-PAD / ARROWS    Browse"),52,654,17,White);
  Label(!Ready?TEXT("Earn this insignia to wear it"):Worn==Id?TEXT("A / ENTER    Remove"):TEXT("A / ENTER    Wear"),479,654,17,Ready?Mint:Grey);
  Label(TEXT("B / ESC    Back to Vault"),991,654,17,White);
 }
}
