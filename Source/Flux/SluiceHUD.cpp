#include "Sluice.h"
#include "Field.h"
#include "Cistern.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace ValveMap
{
 const FLinearColor Ink(.003f,.009f,.021f),Panel(.012f,.034f,.054f,.97f),Paper(.93f,.96f,1),
  Sea(.10f,.94f,.91f),Pearl(.73f,.58f,1),Amber(1,.67f,.19f),Soft(.57f,.76f,.84f),Shale(.23f,.38f,.46f);
 struct FPen
 {
  AFluxHUD& H;
  UCanvas& Canvas;
  float U,C,M;
  FPen(AFluxHUD& HUD,UCanvas& Sheet):H(HUD),Canvas(Sheet)
  {
   U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
   C=.5f*Canvas.SizeX/U;M=.5f*Canvas.SizeY/U;
  }
  void Text(const FString& S,float X,float Y,float Size,FLinearColor Tint,bool Center=false)const
  {
   FluxText(&Canvas,S,X*U,Y*U,Size*U,Tint,Center);
  }
  void Box(float X,float Y,float W,float Height,FLinearColor Tint)const
  {H.DrawRect(Tint,X*U,Y*U,W*U,Height*U);}
  static constexpr float K=548.f/(FluxWorldHalf*2);
  FVector2D Point(FVector P)const{return FVector2D(C+220+P.Y*K,M-P.X*K);}
  void Line(FVector2D A,FVector2D B,FLinearColor Tint,float Width=1.5f)const
  {H.DrawLine(A.X*U,A.Y*U,B.X*U,B.Y*U,Tint,Width*U);}
  void Edge(FVector2D A,FVector2D B,bool Solid)const
  {
   if(Solid){Line(A,B,Sea);return;}
   const int N=FMath::Clamp(FMath::CeilToInt((B-A).Size()/7.),1,100);
   for(int J=0;J<N;++J)Line(A+(B-A)*(double(J)/N),A+(B-A)*((J+.42)/N),Shale);
  }
  void Floor(const FCistern& P,bool Top)const
  {
   if(Top)Box(C-54,M-274,548,548,FLinearColor(.001f,.006f,.016f,.87f));
   for(const auto& R:P.Pads){
    const auto A=Point(R.Center+FVector(R.Half.X,-R.Half.Y,0));
    const auto B=Point(R.Center+FVector(-R.Half.X,R.Half.Y,0));
    if(Top)Box(A.X,A.Y,B.X-A.X,B.Y-A.Y,FLinearColor(.02f,.17f,.20f));
    if(!P.Deck(R.Center+FVector(R.Half.X+1.,0,0)))Edge(A,FVector2D(B.X,A.Y),Top);
    if(!P.Deck(R.Center-FVector(0,R.Half.Y+1.,0)))Edge(A,FVector2D(A.X,B.Y),Top);
    if(!P.Deck(R.Center+FVector(0,R.Half.Y+1.,0)))Edge(B,FVector2D(B.X,A.Y),Top);
    if(!P.Deck(R.Center-FVector(R.Half.X+1.,0,0)))Edge(B,FVector2D(A.X,B.Y),Top);
   }
   for(const auto& R:P.Ramps){
    const auto A=Point(R.Low),B=Point(R.High),D=(B-A).GetSafeNormal(),N=FVector2D(D.Y,-D.X);
    const double W=R.HalfWidth*K;
    Line(A,B,Ink,2.f*W+3);Line(A,B,FLinearColor(.19f,.11f,.04f),2.f*W);
    for(int J:{-1,1}){
     const auto S=N*(J*W);
     Line(A+S,B+S,Amber,1.35f);
     Line(B-D*1.2,B-D*8.+N*(J*5.),Amber,2.6f);
     Line(B-D*9.,B-D*15.+N*(J*5.),Amber,2.f);
    }
    Line(A-N*(W-.7),A+N*(W-.7),Amber);
   }
   const auto At=Point(P.Hero);
   for(int J:{-1,1}){
    Line(At+FVector2D(0,-9),At+FVector2D(9*J,0),Soft,1.5f);
    Line(At+FVector2D(0,9),At+FVector2D(9*J,0),Soft,1.5f);
   }
  }
  void Token(FVector Site,int I,bool Here,bool Tracked,bool Available,FVector Player)const
  {
   const auto A=Point(Site);
   const FLinearColor Accent=Available?(I==0?Sea:I==1?Amber:Pearl):Soft;
   auto At=A;
   if((A-Point(Player)).Size()<23.){
    At.X+=A.X<C+220?23.:-23.;
    Line(A,At,Accent);
   }
   const float Radius=Tracked?14.f:11.f;
   if(Tracked)Box(At.X-16,At.Y-16,32,32,Ink);
   Box(At.X-Radius,At.Y-Radius,2*Radius,2*Radius,Accent);
   if(!Here||!Available)Box(At.X-Radius+1,At.Y-Radius+1,2*Radius-2,2*Radius-2,Ink);
   Text(I==0?TEXT("I"):I==1?TEXT("G"):TEXT("P"),At.X,At.Y-9,17,Here&&Available?Ink:Accent,true);
  }
 };
 static FString Extras(const Canal::FQuote& Q)
 {
  FString Parts=FString::Printf(TEXT("+%d XP"),Q.Gain);
  if(Q.Alloy)Parts+=FString::Printf(TEXT("    +%d alloy"),Q.Alloy);
  if(Q.Sparks)Parts+=FString::Printf(TEXT("    +%d sparks"),Q.Sparks);
  return Parts;
 }
}

bool FSluice::Ground(const AField& F)const
{
 const auto* Plan=FluxCistern(F.GetWorld());
 return !Plan||Canal::Layer(Layer,Plan->Upper(F.GetActorLocation()))==Canal::Lower;
}
bool FSluice::Selected(const AField& F,const FVector& P)const
{
 const auto* Plan=FluxCistern(F.GetWorld());
 if(!Plan)return true;
 return Plan->Upper(P)==(Canal::Layer(Layer,Plan->Upper(F.GetActorLocation()))==Canal::Upper);
}
bool FSluice::Segment(const AField& F,FVector& A,FVector& B)const
{
 const auto* Plan=FluxCistern(F.GetWorld());
 if(!Plan)return true;
 const bool Top=Canal::Layer(Layer,Plan->Upper(F.GetActorLocation()))==Canal::Upper;
 const bool From=Plan->Upper(A);
 if(From==Plan->Upper(B))return From==Top;
 // A straight leg can cross a long flat, climb, then continue on the deck.
 // Split at the physical ramp midpoint instead of bisecting the whole leg.
 FVector Start=A,End=B;
 for(int N=0;N<12;++N){
  const auto M=(Start+End)*.5;
  if(Plan->Upper(M)==From)Start=M;else End=M;
 }
 if(From==Top)B=Start;else A=End;
 return true;
}

void FSluice::Chart(AFluxHUD& H,AField& F,UCanvas& C,const FCistern& Plan,bool Foreground)const
{
 using namespace ValveMap;
 FPen D(H,C);
 const FVector Player=F.GetActorLocation();
 const bool High=Plan.Upper(Player);
 const bool Top=Canal::Layer(Layer,High)==Canal::Upper;
 if(!Foreground){D.Floor(Plan,Top);return;}
 if(F.Soundings.Panel||F.TrailHunt.Details||F.Foundry.Panel||F.Dossier.Active)return;
 const int State=Canal::Read(Wave,F.P->SluiceWave,F.P->SluiceState);
 const bool Open=District==Plan.Id&&Wave==F.P->Wave&&State<Canal::GunPaid;
 const auto InkTop=Top?Pearl:Sea;
 const float X=D.C-327,Y=D.M-32;
 D.Box(X,Y,262,152,Panel);D.Box(X,Y,3,152,InkTop);
 D.Text(FString::Printf(TEXT("R3 / N   %s%s"),Layer==0?TEXT("Auto   "):TEXT("View   "),Top?TEXT("UPPER"):TEXT("LOWER")),X+11,Y+6,17,InkTop);
 D.Text(High?TEXT("You are upstairs"):TEXT("You are downstairs"),X+11,Y+30,15,Paper);
 D.Text(TEXT("Gold arrows lead up ramps"),X+11,Y+52,15,Amber);
 D.Box(X+11,Y+76,236,1,Shale);
 if(Plan.Aerie()){
  const auto& Site=Plan.Air;
  const bool Gyres=F.Trek.Mode(F)&&!F.Practice&&!F.Proof.Active&&!F.Automation;
  const int Paid=Site.CollectedMask;
  int Found=0;
  for(int I=0;I<3;++I)Found+=(Paid>>I)&1;
  D.Text(Gyres?FString::Printf(TEXT("Gyres     %d / 3"),Found):FString(TEXT("Upper gallery")),X+11,Y+82,16,Sea);
  D.Text(Gyres?TEXT("Jump to a floating ring"):TEXT("Gold line marks a gap"),X+11,Y+104,15,Paper);
  D.Text(TEXT("Sprint jump or walk around"),X+11,Y+126,15,Amber);
  if(Top){
   const auto A=D.Point(Site.Launch),B=D.Point(Site.Land);
   const auto Axis=(B-A).GetSafeNormal(),Side=FVector2D(-Axis.Y,Axis.X);
   D.Line(A,B,Ink,6);D.Line(A,B,Amber,2);
   for(int S:{-1,1})D.Line(B,B-Axis*7.+Side*(S*4.),Amber,2);
   if(Gyres)for(int I=0;I<3;++I){
    const auto At=D.Point(Site.Seal[I]);
    const bool Has=(Paid&(1<<I))!=0;
    for(int J=0;J<8;++J){
     const double T=J*PI*.25;
     const auto Spot=[&](double V){return At+FVector2D(FMath::Cos(V),FMath::Sin(V))*9.;};
     D.Line(Spot(T),Spot(T+PI*.25),Ink,5);
     D.Line(Spot(T),Spot(T+PI*.25),Has?Shale:Sea,2.5f);
    }
    if(Has)D.Line(At-FVector2D(3,0),At+FVector2D(3,0),Soft,2);
   }
  }
 }else if(Plan.Garden()){
  D.Text(TEXT("Seeds    /    Aim + jump"),X+11,Y+82,16,Sea);
  D.Text(TEXT("Fire from a marked circle"),X+11,Y+104,15,Paper);
  D.Text(TEXT("Leave amber to avoid drain"),X+11,Y+126,15,Amber);
  for(int I=0;I<Plan.Sites.Num();++I)if(Top==(I==2)){
   auto Site=D.Point(Plan.Sites[I]);
   D.Box(Site.X-9,Site.Y-9,18,18,Sea);D.Box(Site.X-7,Site.Y-7,14,14,Ink);
   D.Text(TEXT("S"),Site.X,Site.Y-8,14,Paper,true);
  }
 }else if(Open){
  D.Text(State==Canal::Dry?TEXT("I    Open inlet below"):TEXT("Choose one valve"),X+11,Y+82,16,Paper);
  D.Text(TEXT("G   Gun below    P   Tome above"),X+11,Y+104,15,Soft);
  D.Text(F.Courier.Running()?TEXT("Finish the relay to pin"):F.Guideway.Classic?TEXT("Aim at a wheel to use it"):
    Pin<0?TEXT("UP / U   Pin a valve"):Pin==0?TEXT("UP / U   Unpin inlet"):Pin==1?TEXT("UP / U   Switch to pearl"):TEXT("UP / U   Unpin pearl"),
    X+11,Y+126,15,Sea);
  for(int I=0;I<3;++I){
   if(I==0&&State==Canal::Primed)continue;
   const bool ThisFloor=Top==(I==2);
   if(ThisFloor||I==Pin)D.Token(Plan.Sites[I],I,ThisFloor,Pin==I,Canal::Open(State,I),Player);
  }
 }else{
  D.Text(District<0?TEXT("Training view"):TEXT("Twin valves    /    Closed"),X+11,Y+85,16,Soft);
  D.Text(State==Canal::GunPaid?TEXT("Weapon reward collected"):State==Canal::BookPaid?TEXT("Tome reward collected"):
    TEXT("No rewards on this run"),X+11,Y+110,15,Paper);
 }
 // Hollow player marker when inspecting the other floor.
 if(High!=Top){
  const auto At=D.Point(Player);
  D.Box(At.X-6,At.Y-6,12,12,Sea);D.Box(At.X-4,At.Y-4,8,8,Ink);
 }
}

void FSluice::Draw(AFluxHUD& H,AField& F,UCanvas& C)const
{
 if(!F.Menu&&F.Ready&&!F.Dead&&!F.Clear&&!F.Practice&&!F.Proof.Active&&F.P&&!F.Cabinet.Near){
  if(const auto* Mill=FluxWaterway(F.GetWorld());Mill&&Mill->Plan.Garden()){
   const auto& Bed=Mill->Bed;
   const int At=Bed.Nearby(F,Mill->Plan);
   const auto& T=Bed.Timer;
   const FVector Away=F.GetActorLocation()-Bed.Origin;
   const bool Exit=T.Current>=0&&T.Since<Glasshouse::Purge&&
     Glasshouse::FClock::Above(Away.SizeSquared2D(),Away.Z-96.,Glasshouse::BackwashRadius);
   if(Exit||(At>=0&&T.Current<0&&!F.Firing&&F.Hurt<=0&&F.SinceHit>.35f)){
    ValveMap::FPen Pen(H,C);
    const FLinearColor Tint=Exit?ValveMap::Amber:ValveMap::Sea;
    const float Y=Pen.M-121;
    const FString Prompt=Exit?FString::Printf(TEXT("Exit amber ring   %.1fs   /   -18 shield or mana"),Glasshouse::Purge-T.Since):
      T.Ready(At)?FString(TEXT("Seed volley   /   LT + A   or   Aim + Space")):
      FString::Printf(TEXT("Seed bed   /   %.1fs to refill"),T.Rest[At]);
    Pen.Box(Pen.C-214,Y,428,30,ValveMap::Panel);
    Pen.Box(Pen.C-214,Y,3,30,Tint);Pen.Text(Prompt,Pen.C,Y+4,16,Tint,true);
   }
   return;
  }
 }
 if((Near<0&&Hint<0)||!F.P||F.Dead||F.Clear||F.Menu||F.Cabinet.Near||F.Firing||F.Hurt>0||F.Slide>0||F.SinceHit<.35f)return;
 using namespace ValveMap;
 FPen D(H,C);
 if(Near<0){
  D.Box(D.C-187,D.M-109,374,32,Panel);
  D.Text(Hint==0?TEXT("INLET    /    Approach and face the wheel"):Hint==1?
    TEXT("GILDED    /    Approach and face the wheel"):TEXT("PEARL    /    Approach and face the wheel"),
    D.C,D.M-102,16,Hint==0?Sea:Hint==1?Amber:Pearl,true);
  return;
 }
 const auto& Q=Offer;
 const float L=D.C-276,T=D.M-161;
 const auto Hue=Near==0?Sea:Near==1?Amber:Pearl;
 D.Box(L,T,552,129,Panel);D.Box(L,T,552,3,Hue);
 const bool Closed=Q.Site<0,Full=!Closed&&!Q.Valid();
 FString Head,Change;
 if(Closed){
  Head=TEXT("Locked    /    Twin valves");Change=TEXT("Turn the inlet below first. Pin it on your map.");
 }else if(!Near){
  Head=TEXT("Inlet    /    Optional route");Change=TEXT("Open both valves. Claim one reward this sector.");
 }else if(Full){
  Head=TEXT("No space for this reward");Change=Near==1?TEXT("Switch guns or choose a tome upstairs."):TEXT("Change your left spell or claim a gun reward below.");
 }else if(Near==1){
  Head=FString(TEXT("Gilded    /    "))+F.P->Gun(Q.Id).Name;
  const int After=1+FMath::FloorToInt((FMath::Sqrt(49.+.4*(Q.XP+Q.Gain))-7.)*.5);
  Change=FString::Printf(TEXT("MK %d > %d     /     %s"),Q.MK,After,*Extras(Q));
 }else{
  Head=FString(TEXT("Pearl    /    "))+F.P->SpellName(Q.Id)+TEXT("    /    Left spell");
  Change=FString::Printf(TEXT("Tome %d > %d    %s"),Q.Rank,Q.Rank+Q.Pages,*Extras(Q));
 }
 D.Text(Head,D.C,T+10,20,Hue,true);
 D.Text(Change,D.C,T+40,Change.Len()>48?15:17,Paper,true);
 if(!Closed&&!Full){
  D.Text(!Near?TEXT("G   Weapon XP and alloy below      P   Legendary tome above"):
    Q.Converted()?TEXT("Capped gains converted where possible"):
    Near==1?TEXT("This closes the upper tome valve"):
    Q.Grade==3?TEXT("Legendary upgrade closes the lower gun valve"):
    TEXT("Unlock Starshard and close the lower gun valve"),D.C,T+66,15,Soft,true);
  D.Text(!Safe?TEXT("Stand still and stop firing"):Held&&!Turn.Armed?TEXT("Release aim, then hold again"):
   TEXT("Hold LT / Right mouse for 1.1s"),D.C,T+93,18,Hue,true);
  D.Box(L,T+124,552*float(Turn.Progress/Canal::HoldTime),5,Hue);
 }else D.Text(TEXT("RIGHT / M    Sector map"),D.C,T+86,17,Sea,true);
}
