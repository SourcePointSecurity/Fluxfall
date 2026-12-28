#include "Zenith.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace ZenithDesk
{
 constexpr const TCHAR* Titles[]={
  TEXT("Rookie"),TEXT("Trail scout"),TEXT("Gatebreaker"),TEXT("Pathfinder"),TEXT("Vault diver"),
  TEXT("Climber"),TEXT("Cartographer"),TEXT("Delver"),TEXT("Wayfinder"),TEXT("Zenith")
 };
 constexpr const TCHAR* Types[]={
  TEXT("Foes defeated"),TEXT("Keeps cleared"),TEXT("Different dungeons cleared"),
  TEXT("Different Summits cleared"),TEXT("Different dungeons and Summits"),
  TEXT("Ascended dungeon weapons"),TEXT("Summit victories in total")
 };
 constexpr const TCHAR* Grades[]={
  TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Legendary"),TEXT("Mythic"),
  TEXT("Astral"),TEXT("Eclipse"),TEXT("Zenith"),TEXT("Polaris"),TEXT("Aurum"),TEXT("Aurora")
 };
 constexpr const TCHAR* Peak[]={TEXT("Salt Cathedral"),TEXT("Hollow Dynamo"),TEXT("Celestial Loom")};
 static FString Guide(const UFluxSave& P,const Rankbook::FRecord& R,int Row){
  if(Row==1)return TEXT("Defeat foes on any Expedition route. Defeats carry over after a fall.");
  if(Row==2||Row==3)return TEXT("Pick a contract and beat its fourth room. Three keeps make a chapter.");
  if(Row==4||Row==7||(Row==6&&R.Counts[Rankbook::Dungeons]<3)){
   for(int I=0;I<3;++I)if(!P.DungeonReceipts.IsValidIndex(I)||!P.DungeonReceipts[I]){
    return FString::Printf(TEXT("At the junction   /   View or V   /   Clear %s."),AuroraBook::Site(I));
   }
   return TEXT("Each of the three dungeons counts once. Replays can improve your gear.");
  }
  if(Row>=8&&R.Counts[Rankbook::Ascended]<Rankbook::Requirements(Row).A.Need)
   return TEXT("Repeat a dungeon on Veteran or collect all 3 caches on the repeat win.");
  for(int I=0;I<3;++I)if(!P.PeakWins.IsValidIndex(I)||P.PeakWins[I]<1){
   return FString::Printf(TEXT("At the junction   /   X or R   /   %s opens after chapter %d."),Peak[I],I+1);
  }
  return TEXT("Enter any Summit with X or R at the junction. Repeat wins count.");
 }
}

bool FZenith::Draw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const
{
 if(!Open||!Junction(F)||Row<1||Row>Rankbook::Last)return false;
 using namespace ZenithDesk;
 const auto& P=*F.P;
 const auto R=Rankbook::History(P);
 const float U=FMath::Min(float(Canvas.SizeX)/1280.f,float(Canvas.SizeY)/720.f);
 const float L=(Canvas.SizeX-1280.f*U)*.5f,T=(Canvas.SizeY-720.f*U)*.5f;
 const FLinearColor Ink(.005f,.015f,.035f),Card(.012f,.038f,.057f),Line(.046f,.103f,.146f);
 const FLinearColor Focus(.026f,.096f,.127f),Mint(.22f,.95f,.81f),Gold(1.f,.68f,.22f);
 const FLinearColor Light(.93f,.96f,1.f),Muted(.46f,.66f,.78f),Sky(.38f,.73f,1.f);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Tint){
  if(W>0&&H>0)Hud.DrawRect(Tint,L+U*X,T+U*Y,U*W,U*H);
 };
 auto Label=[&](const FString& S,float X,float Y,float H,FLinearColor Tint,bool Center=false){
  FluxText(&Canvas,S,L+X*U,T+Y*U,H*U,Tint,Center);
 };
 auto Stroke=[&](float X,float Y,float X2,float Y2,FLinearColor Tint,float Width){
  Hud.DrawLine(L+X*U,T+Y*U,L+X2*U,T+Y2*U,Tint,Width*U);
 };
 Hud.DrawRect(FLinearColor(.001f,.006f,.015f,.985f),0,0,float(Canvas.SizeX),float(Canvas.SizeY));
 // Three rising peaks. Each ridge represents a complete set of three ranks.
 for(int I=0;I<3;++I){
  const float X=52.f+I*17.f,Y=63.f-I*10.f;
  Stroke(X,80,X+18,Y,I*3<R.Rank?Mint:Sky,4);
  Stroke(X+18,Y,X+35,80,I*3<R.Rank?Mint:Sky,4);
 }
 Label(TEXT("PVE EXPEDITION    /    PERMANENT"),148,23,16,Mint);
 Label(TEXT("Journey ranks"),146,43,40,Light);
 Label(FString::Printf(TEXT("Rank %d of 9     /     %s"),R.Rank,Titles[R.Rank]),482,33,23,Light);
 for(int I=0;I<Rankbook::Last;++I)Box(483+I*49.f,70,44,7,I<R.Paid?Mint:I<R.Rank?Gold:Line);
 Label(R.Rank>R.Paid?FString::Printf(TEXT("%d to claim"),R.Rank-R.Paid):R.Paid==9?
  FString(TEXT("All claimed")):FString(TEXT("Up to date")),1106,42,24,R.Rank>R.Paid?Gold:Mint,true);
 for(int I=1;I<=9;++I){
  const bool On=I==Row,Claimed=I<=R.Paid,Unlocked=I<=R.Rank;
  const float Y=112+I*58.f-58.f;
  const auto Hue=Claimed?Mint:Unlocked?Gold:On?Sky:Muted;
  Box(52,Y,374,52,On?Hue:Card);
  if(On){Box(55,Y+2,369,48,Focus);Box(52,Y,6,52,Hue);}
  Label(FString::Printf(TEXT("%02d"),I),76,Y+14,21,Hue);
  Label(Titles[I],119,Y+13,22,On||Unlocked?Light:Muted);
  Label(Claimed?TEXT("CLAIMED"):Unlocked?I==R.Paid+1?TEXT("READY"):TEXT("EARNED"):
   R.Complete(I)?TEXT("MET"):TEXT("LOCKED"),363,Y+16,15,Hue,true);
 }
 const bool Paid=Row<=R.Paid,Ready=Row==R.Paid+1&&Row<=R.Rank;
 const auto Hue=Paid?Mint:Ready?Gold:Sky;
 Box(448,112,780,285,Card);Box(448,112,780,3,Hue);
 Label(FString::Printf(TEXT("RANK %02d     /     %s"),Row,Paid?TEXT("RECEIVED"):
  Ready?TEXT("READY TO CLAIM"):Row<=R.Rank?TEXT("EARNED"):TEXT("GOAL")),478,132,16,Hue);
 Label(Titles[Row],477,155,32,Light);
 const auto G=Rankbook::Requirements(Row);
 const Rankbook::FTask Items[]={G.A,G.B,G.C};
 for(int I=0;I<3;++I){
  const auto Step=Items[I];
  if(!Step.Need)continue;
  const int Count=R.Value(Step);
  const float Y=205.f+I*42.f;
  Label(Types[Step.Type],478,Y,20,Light);
  Box(906,Y+9,170,6,Line);Box(906,Y+9,170.f*Count/Step.Need,6,Count==Step.Need?Mint:Sky);
  Label(FString::Printf(TEXT("%d / %d"),Count,Step.Need),1153,Y,20,Count==Step.Need?Mint:Light,true);
 }
 if(Row==6){
  for(int I=0;I<6;++I){
   const auto& Data=I<3?P.DungeonReceipts:P.PeakWins;
   const bool Won=Data.IsValidIndex(I%3)&&Data[I%3]>0;
   Box(478+I*120.f,261,112,49,Won?Focus:Ink);
   Box(478+I*120.f,261,112,3,Won?Mint:Line);
   Label(FString::Printf(TEXT("%s %d"),I<3?TEXT("Dungeon"):TEXT("Summit"),I%3+1),534+I*120.f,276,17,Won?Mint:Muted,true);
  }
 }else if(Row>=4&&Row<=7){
  const auto& Progress=Row==5?P.PeakWins:P.DungeonReceipts;
  for(int I=0;I<3;++I){
   const bool Won=Progress.IsValidIndex(I)&&Progress[I]>0;
   Box(478+I*240.f,261,225,49,Won?Focus:Ink);
   Box(478+I*240.f,261,225,3,Won?Mint:Line);
   Label(Row==5?Peak[I]:AuroraBook::Site(I),590+I*240.f,276,17,Won?Mint:Muted,true);
  }
 }
 Label(Guide(P,R,Row),478,335,18,Light);
 Label(Row>R.Rank+1?TEXT("Goals count early. Finish earlier ranks to unlock this one."):
  TEXT("Progress is shared by all operators in this Expedition."),478,362,17,Muted);


 Box(448,410,780,218,Card);
 const bool Exact=(Received||!Paid)&&Preview.Id>=0&&Preview.Number==Row;
 const int Grade=Exact?Preview.Grade:Row+1;
 Label(Received?TEXT("ADDED TO YOUR ARMORY"):Paid?TEXT("PARCEL CLAIMED"):Exact?
  Preview.Fresh?Preview.NewFamily?TEXT("NEW WEAPON FAMILY"):TEXT("NEW WEAPON"):
  TEXT("ALL CURRENT DROPS OWNED    /    DOUBLE MASTERY"):TEXT("PARCEL PREVIEW"),478,429,16,Hue);
 Label(Exact?P.Gun(Preview.Id).Name:Paid?TEXT("Permanent gear"):TEXT("Missing weapon first"),477,452,28,Light);
 Label(FString::Printf(TEXT("%s%s"),Grades[Grade],Exact?TEXT(""):TEXT(" or higher")),1097,451,22,Gold,true);
 const int XP=Exact?Preview.XP:Row*80,Stock=Exact?Preview.Alloy:Row*20;
 const int Sparks=Exact?Preview.Sparks:FMath::Max(0,(Row-3)*2);
 Label(FString::Printf(TEXT("%s%d weapon XP       +%d Alloy       +%d Sparks"),Exact?TEXT("+"):TEXT("Base    +"),
  XP,Stock,Sparks),478,493,20,Exact?Mint:Muted);
 Box(478,533,718,1,Line);
 const FString Info=Changed?TEXT("Preview refreshed. Review the new parcel before claiming."):
  Received?TEXT("View the receipt in your Armory. Your equipped weapon stays the same."):
  Paid?TEXT("Your weapon and supplies stay with this Expedition."):
  Exact?Preview.Fresh?TEXT("Only level-eligible drops. Dungeon signatures stay in their dungeons."):
  TEXT("Gain mastery on your equipped gun. Its rarity never drops."):
  TEXT("New families first. A full pool upgrades the equipped gun instead.");
 Label(Info,478,548,18,Light);
 const FString Action=Paid?R.Paid<9?FString::Printf(TEXT("Next parcel    /    Rank %d"),R.Paid+1):
  FString(TEXT("All nine parcels claimed")):Row>R.Paid+1?
  FString::Printf(TEXT("Finish rank %d first"),R.Paid+1):Ready&&Exact?
  FString(TEXT("X / F    Claim this parcel")):FString(TEXT("Finish the goal to claim this parcel"));
 Label(Action,478,581,21,Hue);
 Box(52,649,1176,1,Line);
 Label(TEXT("D-pad or arrows   Browse"),53,669,18,Muted);
 Label(TEXT("LB RB / Q E   Jump 3"),389,669,18,Muted);
 Label(TEXT("X / F   Claim"),751,669,18,Ready?Gold:Muted);
 Label(TEXT("B / Esc   Junction"),1038,669,18,Light);
 return true;
}
