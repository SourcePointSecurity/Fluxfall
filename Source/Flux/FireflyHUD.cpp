#include "Firefly.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"

void FFirefly::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
 if((!Running&&Result<=0)||F.Menu||!F.Ready||F.Wait>0||F.Dead||F.Clear||!F.P||F.P->Hero!=Kit.Hero)return;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 if(U<=0)return;
 const float H=Canvas.SizeY/U,C=Canvas.SizeX/(2.f*U),Y=H-243;
 const bool FoxMode=Kit.Hero==Crew::Rill;
 const FLinearColor Ink(.004f,.010f,.023f,.96f),Paper(.87f,.95f,1),Warm(1.f,.65f,.22f);
 const auto Dye=FoxMode?FLinearColor(1.f,.37f,.24f):FLinearColor(.68f,.57f,1.f);
 auto Box=[&](float X,float Top,float W,float Height,FLinearColor Color){
  if(W>0)HUD.DrawRect(Color,X*U,Top*U,W*U,Height*U);
 };
 auto Say=[&](const FString& Line,float X,float Row,float Size,FLinearColor Color){
  FluxText(&Canvas,Line,X*U,(Y+Row)*U,Size*U,Color,false);
 };
 Box(30,Y,310,47,Ink);Box(30,Y,3,47,Dye);
 Say(FoxMode?TEXT("FOXFIRE"):TEXT("PEAL"),43,3,15,Dye);
 if(!Running){
  Say(FString::Printf(TEXT("%d %s"),Hits,Hits==1?TEXT("HIT"):TEXT("HITS")),212,3,15,Paper);
  const FString Label=FoxMode?(Kit.Mode==2?
    FString::Printf(TEXT("Returned  +%d shield   +%.0f mana"),FMath::CeilToInt(Granted),Restored):
    FString::Printf(TEXT("Recalled    %d diverted"),Diverted)):
    FString::Printf(TEXT("Finale    %d / %d notes"),Notes(),Kit.Shots);
  Say(Label,43,23,14,Paper);return;
 }
 const float Left=FMath::Max(0.f,Kit.Duration-Elapsed);
 if(FoxMode){
  Say(FString::Printf(TEXT("%d/%d lured    %.1fs"),Diverted,Kit.Capacity,Left),154,3,15,Paper);
  Say(Elapsed<FireflyRules::RecallAt?TEXT("Sending the fox"):
    Kit.Mode==2?TEXT("Down / Z     Recall for shelter"):TEXT("Down / Z     Ignite at fox"),43,21,14,Paper);
  Box(43,Y+41,281*Left/Kit.Duration,2,Dye);return;
 }
 const int I=FireflyRules::FScore::Index(Kit,Elapsed);
 const bool Center=FireflyRules::FScore::Inside(Kit,Elapsed,false);
 const bool Can=I>=0&&!(Score.Scored&(1<<I));
 Say(FString::Printf(TEXT("%d/%d notes    %.1fs"),Notes(),Kit.Shots,Left),154,3,15,Paper);
 if(I<0){Say(TEXT("Aim the finale"),43,23,15,Warm);return;}
 auto Dial=[&](float X,float Top,float W){
  Box(X-2,Top-4,W+4,15,Ink);
  Box(X,Top+2,W,2,FLinearColor(.23f,.29f,.42f));
  const float Wide=W*Kit.Mark/Kit.Interval;
  Box(X+W*.5f-Wide,Top,2*Wide,6,Dye);
  const float Inner=Kit.Mode==2?Wide:Wide*.5f;
  Box(X+W*.5f-Inner,Top-2,2*Inner,10,Warm);
  const float Hand=X+W*FMath::Clamp(Elapsed/Kit.Interval-I,0.f,1.f);
  Box(Hand-2,Top-4,5,15,Ink);Box(Hand-1,Top-4,2,15,Paper);
 };
 Dial(44,Y+30,117);
 Say(!Can?TEXT("Scored"):Center?TEXT("Hit now"):Window()?TEXT("Critical hit"):Kit.Mode==2?TEXT("Time a hit"):TEXT("Center or crit"),174,23,14,Paper);
 if(Can&&F.Tune[6]>.5f)Dial(C-33,H*.5f+43,66);
}
