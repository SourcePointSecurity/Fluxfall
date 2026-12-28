#include "Soundings.h"
#include "Field.h"
#include "Arena.h"
#include "Engine/Canvas.h"
#include "Type.h"

namespace SurveyHUD
{
 static constexpr const TCHAR* Names[]={TEXT("Primary trait"),TEXT("Second trait"),TEXT("Weapon mastery"),TEXT("Forge alloy")};
 static const FLinearColor Night(.006f,.016f,.034f,.98f),Edge(.084f,.154f,.23f),Card(.019f,.039f,.069f),
  Mist(.53f,.67f,.79f),Snow(.93f,.98f,1),Aqua(.20f,.88f,1),Mint(.34f,1,.64f),Gold(1,.69f,.26f);
 struct FScreen
 {
  AFluxHUD* HUD;UCanvas* Canvas;float U,C,M;
  FScreen(AFluxHUD* H,UCanvas* S):HUD(H),Canvas(S){
   U=FMath::Min(S->SizeX/1280.f,S->SizeY/720.f);C=.5f*S->SizeX/U;M=.5f*S->SizeY/U;
  }
  void Box(float X,float Y,float W,float H,FLinearColor Color)const{HUD->DrawRect(Color,U*X,U*Y,W*U,H*U);}
  void Line(float X,float Y,float A,float B,float Width,FLinearColor Color)const{HUD->DrawLine(X*U,Y*U,A*U,B*U,Color,Width*U);}
  void Text(const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false)const{
   FluxText(Canvas,S,X*U,Y*U,Size*U,Color,Center);
  }
  void Pin(float X,float Y,int Number,bool Visited,bool Marked,float Radius)const{
   const auto Color=Visited?Mint:Marked?Gold:Aqua;
   if(Marked)Box(X-Radius-3,Y-Radius-3,Radius*2+6,Radius*2+6,Gold);
   Box(X-Radius,Y-Radius,Radius*2,Radius*2,Color);
   Box(X-Radius+2,Y-Radius+2,Radius*2-4,Radius*2-4,Night);
   if(Visited){Line(X-6,Y,X-1,Y+4,2,Mint);Line(X-1,Y+4,X+6,Y-5,2,Mint);}
   else Text(FString::FromInt(Number),X,Y-8,16,Color,true);
  }
 };
 static FString Reason(const Sounding::FOffer& A){
  if(A.Kind<=Sounding::Secondary&&!A.Before)return A.Kind==0?TEXT("Find a rolled copy of this gun first."):TEXT("Needs a rolled second trait at Rare or higher.");
  if(A.Kind<=Sounding::Secondary&&!A.Ceiling)return TEXT("No eligible trait here. Choose another reward.");
  return TEXT("At cap. Select another reward or gun.");
 }
 static FString Values(const Sounding::FOffer& A,const UFluxSave& P){
  if(A.Kind==Sounding::Mastery){
   const int Next=1+FMath::FloorToInt((FMath::Sqrt(49.+.4*A.After())-7.)/2.);
   return FString::Printf(TEXT("MK %d  >  %d      /      %d  >  %d XP"),P.GunLevel(A.Gun),Next,A.Before,A.After());
  }
  if(A.Kind==Sounding::Alloy)return FString::Printf(TEXT("%d  >  %d alloy"),A.Before,A.After());
  if(!A.Before||!A.Ceiling)return Reason(A);
  const auto Now=UFluxSave::FormatAffix(A.Stat,A.Before),Then=UFluxSave::FormatAffix(A.Stat,A.After());
  return FString::Printf(TEXT("%s  >  %s"),*Now.Left(Now.Find(TEXT("%"))+1),*Then);
 }
}
FString FSoundings::NavHint(const AField& F)const
{
 if(!Valid(F)||!Track||Next<0||Next>=Count)return TEXT("RIGHT / M    Map");
 const FVector Delta=(F.Guideway.Guided(Site[Next])?F.Guideway.Path.Legs[1]:Site[Next])-F.GetActorLocation();
 const float Turn=float(FRotator::NormalizeAxis(Delta.Rotation().Yaw-F.GetControlRotation().Yaw));
 const TCHAR* Hint=FMath::Abs(Turn)>147?TEXT("Behind"):Turn>18?TEXT("Right"):Turn<-18?TEXT("Left"):TEXT("Ahead");
 return FString::Printf(TEXT("RIGHT/M   S%d  %s %dm"),Next+1,Hint,FMath::RoundToInt32((F.Guideway.Guided(Site[Next])?F.Guideway.Path.Length:Delta.Size2D())/100.));
}
void FSoundings::Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const
{
 using namespace SurveyHUD;
 if(!HUD||!Canvas||F.Menu||!Valid(F))return;
 const FScreen S(HUD,Canvas);
 if(F.Age<ShowUntil&&!Receipt.IsEmpty()&&F.BossReportTime<=0&&F.ToastTime<=0&&!F.SaveFail){
  S.Box(S.C-221,132,442,35,Night);S.Text(Receipt,S.C,140,17,Mint,true);
 }
 if(Next<0||Next>=Count||!LineOfSight||F.P->SurveyLog().Paid)return;
 const auto At=HUD->Project(Site[Next]+FVector(0,0,144));
 if(At.Z<=0)return;
 const float X=float(At.X/S.U),Y=float(At.Y/S.U);
 if(X<122||X>2*S.C-122||Y<158||Y>2*S.M-192)return;
 if(Hold.Nearby<0&&FMath::Abs(X-S.C)<50&&FMath::Abs(Y-S.M)<68)return;
 const int Distance=FMath::RoundToInt(FVector::Dist2D(F.GetActorLocation(),Site[Next])*.01);
 if(Hold.Nearby>=0||Distance<=4){
  const float Fill=float(Hold.Elapsed/Sounding::Duration);
  S.Box(X-117,Y-17,234,36,Night);S.Box(X-117,Y+14,234*Fill,4,Aqua);
  S.Text(Hold.Nearby>=0?FString::Printf(TEXT("Scanning %d     /     %d%%"),Next+1,FMath::RoundToInt(100*Fill)):FString(TEXT("Stand close to scan")),X,Y-11,17,Snow,true);
 }else if(Track||Distance<10){
  S.Pin(X,Y,Next+1,false,Track,12);
  S.Box(X-65,Y+18,130,24,Night);
  S.Text(FString::Printf(TEXT("SURVEY   %dm"),Distance),X,Y+21,15,Aqua,true);
 }
}
void FSoundings::Chart(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const
{
 using namespace SurveyHUD;
 if(!HUD||!Canvas||!Valid(F)||!F.Chart||F.TrailHunt.Details||F.Foundry.Panel)return;
 const FScreen S(HUD,Canvas);const auto& P=*F.P;const auto Log=P.SurveyLog();
 const int Tier=Sounding::Bits(Log.Mask);const float K=548.f/(FluxWorldHalf*2);
 // Offset labels rather than hiding a cache, a hostile or the player.
 float Xs[3]{},Ys[3]{};
 if(!Log.Paid&&F.Sluice.Ground(F))for(int I=0;I<Count;I++){
  const auto At=Site[I];
  const float X=S.C+220+float(At.Y)*K,Y=S.M-float(At.X)*K;
  auto Good=[&](float A,float B){
   if(FMath::Abs(A-S.C-220)>256||FMath::Abs(B-S.M)>256)return false;
   for(int J=0;J<I;J++)if(FMath::Abs(A-Xs[J])<32&&FMath::Abs(B-Ys[J])<32)return false;
   auto Near=[&](const FVector& Pt,float Range){
    return FMath::Abs(A-(S.C+220+float(Pt.Y)*K))<Range&&FMath::Abs(B-(S.M-float(Pt.X)*K))<Range;
   };
   if(Near(F.GetActorLocation(),27))return false;
   for(const auto& Item:F.Supplies)if(Item.Type>=3&&Near(Item.Pos,19))return false;
   for(const auto& Bot:F.Bots)if(Near(Bot.Pos,21))return false;
   for(int J=I+1;J<Count;J++)if(Near(Site[J],18))return false;
   return true;
  };
  Xs[I]=X;Ys[I]=Y;
  if(!Good(X,Y)){
   for(int J=0;J<36;J++){
    const float Phi=J*.523599f,Radius=28+16.f*(J/12);
    const float A=X+Radius*FMath::Cos(Phi),B=Y-Radius*FMath::Sin(Phi);
    if(!Good(A,B))continue;
    Xs[I]=A;Ys[I]=B;S.Line(X,Y,A,B,1,Aqua);break;
   }
  }
  S.Pin(Xs[I],Ys[I],I+1,(Log.Mask&Sounding::Bit(I))!=0,Track&&Next==I,11);
 }
 if(!Panel){
  if(Log.Paid)S.Text(TEXT("SOUNDINGS    /    Reward banked"),S.C-514,S.M+278,16,Mint);
  else if(Count)S.Text(Tier?FString::Printf(TEXT("LB / Q    Soundings  %d/%d    Choose reward"),Tier,Count):
   Track?FString(TEXT("LB / Q    Stop tracking     /     Stand by a pin to scan")):
    FString(TEXT("LB / Q    Track survey     /     Scan numbered sites")),S.C-514,S.M+278,16,Aqua);
  return;
 }
 const float X=S.C-519,Y=S.M-285;
 S.Box(X-18,Y-16,472,604,Night);S.Box(X-18,Y-16,472,4,Aqua);
 S.Text(TEXT("SOUNDINGS"),X,Y,26,Snow);
 S.Text(FString::Printf(TEXT("%d / %d   SCANNED"),Tier,Count),X+285,Y+6,16,Mint);
 S.Text(FString::Printf(TEXT("%s     /     MK %d"),P.Gun().Name,P.GunLevel(P.Equipped)),X,Y+38,19,Aqua);
 if(Log.Paid){
  S.Text(TEXT("REWARD BANKED"),X,Y+135,24,Mint);
  S.Text(Receipt,X,Y+181,17,Snow);
  S.Text(TEXT("One claim per sector. Other finds are unchanged."),X,Y+224,16,Mist);
  S.Text(F.SaveFail?TEXT("Save failed. Retry before leaving."):TEXT("B / ESC    Map"),X,Y+533,17,F.SaveFail?Gold:Snow);
  return;
 }
 S.Text(TEXT("Pick one reward. Claiming ends this sector's survey."),X,Y+74,17,Snow);
 for(int I=0;I<4;I++){
  const float A=Y+109+I*83.f;
  const auto D=P.SurveyOffer(I);
  const bool Hot=I==Cursor,OK=D.Gain()>0;
  const auto Color=Hot?Confirm?Gold:Aqua:Edge;
  S.Box(X-3,A,441,75,Color);S.Box(X,A+2,436,71,Card);
  S.Text(Names[I],X+12,A+9,18,Hot?Color:OK?Snow:Mist);
  FString Pay;
  if(I<2&&D.Before&&D.Ceiling>0)Pay=FString::Printf(TEXT("+%d of %d  /  cap %d pt"),D.Gain(),D.Face(),D.Ceiling);
  else if(OK)Pay=FString::Printf(TEXT("+%d%s"),D.Gain(),I==2?TEXT(" XP"):TEXT(" alloy"));
  else Pay=TEXT("LOCKED");
  S.Text(Pay,X+327,A+11,16,OK?Mint:Gold,true);
  S.Text(Values(D,P),X+12,A+42,16,OK?Snow:Mist);
 }
 const auto D=P.SurveyOffer(Cursor);
 FString Prompt=Note;
 if(Prompt.IsEmpty()){
  if(Confirm)Prompt=FString::Printf(TEXT("Claim %s now? Press A / Enter again."),Names[Cursor]);
  else if(!D.Gain())Prompt=Reason(D);
  else if(D.Gain()<D.Face())Prompt=TEXT("Limited by cap. Unused strength is lost.");
  else if(Cursor<2)Prompt=TEXT("Raises this roll's value. Trait identity stays the same.");
  else Prompt=TEXT("Switch guns in Armory to change the recipient.");
 }
 S.Text(Prompt,X,Y+450,16,Confirm?Gold:Snow);
 const int Auto=P.SurveyOffer(Sounding::Alloy).Gain();
 S.Text(FString::Printf(TEXT("Unclaimed on victory    /    +%d alloy"),Auto),X,Y+479,16,Mist);
 if(Tier<Count){
  S.Text(FString::Printf(TEXT("Next site    +%d trait  /  %d XP  /  %d alloy"),
   Tier+1,Sounding::Amount(2,Tier+1,Wave),Sounding::Amount(3,Tier+1,Wave)),X,Y+507,16,Mint);
 }else S.Text(TEXT("Complete set    /    Best offers unlocked"),X,Y+507,16,Mint);
 S.Text(TEXT("UP / DOWN    Move        A / ENTER    Choose"),X,Y+540,16,Snow);
 S.Text(Next<0?TEXT("All sites scanned"):Track?TEXT("X / R    Stop tracking"):TEXT("X / R    Track next"),X,Y+567,16,Next<0?Mist:Aqua);
 S.Text(Confirm?TEXT("B / ESC    Cancel"):TEXT("B / ESC    Map"),X+268,Y+567,16,Snow);
}
