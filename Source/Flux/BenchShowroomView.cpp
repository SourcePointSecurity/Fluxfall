#include "BenchShowroom.h"
#include "BenchDesk.h"
#include "Field.h"
#include "Finish.h"
#include "TideplateStudio.h"
#include "FluxGlassHUD.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace BenchShelf
{
 using FluxTitle::FRect;
 // Show a shared on-hit or timing effect once. Base bonuses and penalties
 // are still cumulative even when two sockets set the same effect bit.
 static constexpr int Other(int64 Fit,int Here){
  using namespace BenchRules;
  const int I=Read(Fit,Here);
  if(Here<0||Here>=Functional||!Valid(Here,I)||I==0)return INDEX_NONE;
  const auto Event=Guide[Here][I-1].Effect;
  if(Event==Plain)return INDEX_NONE;
  for(int S=0;S<Functional;S++){
   if(S==Here)continue;
   const auto V=Read(Fit,S);
   if(V>0&&V<=Items&&Guide[S][V-1].Effect==Event)return S;
  }
  return INDEX_NONE;
 }
 FString SharedPerk(int64 Fit,int Here){
  const int S=Other(Fit,Here);
  return S<0?FString():FString::Printf(TEXT("    Shared with %s. This perk applies once."),
   *BenchText::Name(S,BenchRules::Read(Fit,S)));
 }
 static_assert(Other(0,1)==INDEX_NONE&&Other(0x11,0)==INDEX_NONE);
 static_assert(Other(BenchRules::Set(BenchRules::Set(0,BenchRules::Sensor,3),BenchRules::TriggerGroup,8),BenchRules::Sensor)==int(BenchRules::TriggerGroup));
 static const FLinearColor Ink(.003f,.008f,.016f),Deep(.007f,.018f,.032f),Sheet(.015f,.037f,.062f),
   Line(.042f,.088f,.13f),White(.93f,.97f,1),Faint(.51f,.68f,.77f),Dull(.32f,.45f,.53f),
   Gold(1,.67f,.22f),Mint(.2f,.98f,.8f),Selected(.022f,.134f,.156f),Red(1,.32f,.23f);
 struct FPage {
  AFluxHUD& H;
  UCanvas& C;
  const FluxTitle::FPointer& Cursor;
  float Scale,X0,Y0;
  FPage(AFluxHUD& Hud,UCanvas& Canvas,const FluxTitle::FPointer& Pointer):H(Hud),C(Canvas),Cursor(Pointer){
   Scale=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
   X0=(C.SizeX-1280*Scale)*.5f;Y0=(C.SizeY-720*Scale)*.5f;
  }
  void Box(float X,float Y,float W,float Height,FLinearColor Color)const{
   H.DrawRect(Color,X0+X*Scale,Y0+Y*Scale,W*Scale,Height*Scale);
  }
  void Panel(const FRect& R,FLinearColor Color)const{Box(R.X,R.Y,R.W,R.H,Color);}
  bool Over(const FRect& R)const{return R.Has(Cursor.X,Cursor.Y);}
  void Text(const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false)const{
   FluxText(&C,S,X0+X*Scale,Y0+Y*Scale,Size*Scale,Color,Center);
  }
  void Button(const FRect& R,const FString& S,FLinearColor Color,bool Hot=false,int Size=16)const{
   bool Mark=Hot||Over(R);
   Panel(R,Mark?Selected:Sheet);
   if(Mark)Box(R.X,R.Y+R.H-3,R.W,3,Color);
   Text(S,R.Center(),R.Y+(R.H-Size)*.45f,Size,Color,true);
  }
  void Window(const FRect& R,FLinearColor Trim)const{
   const float X=X0+R.X*Scale,Y=Y0+R.Y*Scale,W=R.W*Scale,Height=R.H*Scale;
   H.DrawRect(Ink,0,0,C.SizeX,Y);
   H.DrawRect(Ink,0,Y,X,Height);
   H.DrawRect(Ink,X+W,Y,C.SizeX-X-W,Height);
   H.DrawRect(Ink,0,Y+Height,C.SizeX,C.SizeY-Y-Height);
   for(int Side:{0,1})for(int Edge:{0,1}){
    Box(R.X+Side*(R.W-23),R.Y+Edge*(R.H-2),23,2,Trim);
    Box(R.X+Side*(R.W-2),R.Y+Edge*(R.H-15),2,15,Trim);
   }
  }
 };
 static FString Requirement(const UFluxSave& P,int Index){
  if(Tideplate::Printed(Index))return Tideplate::Requirement(P,Index);
  if(Index>=SkyRuns::Coats){
   static const TCHAR* const Names[]={TEXT("Bellweather Rise"),TEXT("Ochre Falls"),TEXT("Neon Night Market"),TEXT("all three Passages")};
   return FString::Printf(TEXT("Clear %s on Heroic. Open Departures with X / R."),Names[Index-SkyRuns::Coats]);
  }
  if(Index>=SkyRuns::OldCoats){
   const int Route=Index-SkyRuns::OldCoats;
   return FString::Printf(TEXT("%s     /     %d of 2 routes      Launch to both decks."),FCircuit::Trade(Route),SkyRuns::Wins(P.SkyMap,Route));
  }
  return FString::Printf(TEXT("Complete contracts to unlock this finish.    %d / %d"),P.Contracts,Enamel::Coats[Index].Need);
 }
 static FString Number(float V,int Digits){
  if(V>=1000000)return FString::Printf(TEXT("%.1fM"),V/1000000);
  if(V>=10000)return FString::Printf(TEXT("%.1fk"),V/1000);
  return Digits==0?FString::Printf(TEXT("%.0f"),V):Digits==1?FString::Printf(TEXT("%.1f"),V):FString::Printf(TEXT("%.2f"),V);
 }
 static void Stats(const FPage& Page,const UFluxSave& P,const UFluxSave& Preview,int Gun){
  Page.Box(899,374,332,196,Deep);
  Page.Text(TEXT("STATS"),909,376,13,Dull);
  Page.Text(TEXT("FITTED"),1018,376,13,Dull);
  Page.Text(TEXT("PREVIEW"),1087,376,13,Dull);
  Page.Text(TEXT("DELTA"),1171,376,13,Dull);
  auto Row=[&](int I,const TCHAR* Label,float Base,float Value,int Digits,bool Lower=false){
   const float Y=396+19*I;
   const float Difference=FMath::IsNearlyZero(Base)?0:100.f*(Value/Base-1.f);
   const bool Same=FMath::Abs(Difference)<.05f;
   const auto Tone=Same?Faint:((Difference<0)==Lower?Mint:Red);
   if(I&1)Page.Box(900,Y-1,330,18,Sheet);
   Page.Text(Label,909,Y,14,Faint);
   Page.Text(Number(Base,Digits),1018,Y,14,White);
   Page.Text(Number(Value,Digits),1087,Y,14,Tone);
   Page.Text(Same?FString(TEXT("-")):FString::Printf(TEXT("%+.0f%%"),Difference),1171,Y,14,Tone);
  };
  const auto Live=P.Bench.Stats(Gun),Draft=Preview.Bench.Stats(Gun);
  Row(0,TEXT("Hit / pellet"),P.DamageFor(Gun),Preview.DamageFor(Gun),1);
  Row(1,TEXT("Rounds / min"),60/P.IntervalFor(Gun),60/Preview.IntervalFor(Gun),0);
  Row(2,TEXT("Magazine"),P.MagazineFor(Gun),Preview.MagazineFor(Gun),0);
  Row(3,TEXT("Reload, s"),P.ReloadFor(Gun),Preview.ReloadFor(Gun),2,true);
  Row(4,TEXT("Spread, deg"),P.SpreadFor(Gun),Preview.SpreadFor(Gun),2,true);
  Row(5,TEXT("Aim speed %"),Live.Aim()*100,Draft.Aim()*100,0);
  Row(6,TEXT("Kick %"),Live.Recoil()*100,Draft.Recoil()*100,0,true);
  Row(7,TEXT("Move speed %"),Live.Movement()*100,Draft.Movement()*100,0);
  Row(8,TEXT("Sustained DPS"),P.DPSFor(Gun),Preview.DPSFor(Gun),1);
 }
}

void FBenchShowroom::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
 using namespace BenchShelf;
 namespace L=BenchLayout;
 namespace R=BenchRules;
 const FPage Page(HUD,Canvas,F.Pointer);
 const auto& P=*F.P;
 const auto& D=F.BenchDesk;
 const auto& B=P.Bench;
 const bool Gesture=D.Prompt!=FBenchDesk::EPrompt::None;
 const bool Dirty=D.Draft!=B.Get(Gun);
 const int Used=R::Spend(D.Draft),Budget=B.Capacity(P,Gun),Projected=R::Spend(D.Proposal);
 const int S=D.Slot,I=D.Item;
 const bool Hardware=S<R::Functional&&I>0;
 const int Grade=B.Tier(S,I),Fitted=Enamel::Index(&P,Gun);
 const bool Pin=R::Collectible(S,I)&&B.Tracked==R::Key(S,I);
 const auto Tone=P.LootColor(Gun);
 const auto& PaintNow=Enamel::Coats[Coat];
 const auto Accent=Enamel::RGB(PaintNow.Detail);
 const auto& Pane=Palette?L::Full:L::Front;
 Page.Window(Pane,Palette?Accent:Tone);
 Page.Box(48,25,4,47,Tone);
 Page.Text(TEXT("GUNSMITH"),65,16,27,White);
 if(Palette)Page.Text(TEXT("SKIN STUDIO"),67,53,15,Mint);
 else if(!Gesture)Page.Button({67,53,190,30},TEXT("Start / I    Inspect"),Mint,false,15);
 const FString Weapon=P.Gun(Gun).Name;
 Page.Text(Weapon,278,18,Weapon.Len()>29?18:22,White);
 Page.Box(279,54,5,14,Tone);
 Page.Text(FString::Printf(TEXT("%s    /    MK %d    /    %s"),P.RarityName(Gun),P.GunLevel(Gun),
    B.Loan?TEXT("LOAN"):Dirty?TEXT("DRAFT"):TEXT("INSTALLED")),293,50,15,Tone);
 if(!Gesture)Page.Button(L::Finish,Palette?TEXT("LT / U    Parts"):TEXT("LT / U    Skins"),Palette?Mint:Gold,Palette);
 Page.Text(FString::Printf(TEXT("%d / %d   POINTS"),Used,Budget),831,20,16,Mint);
 for(int K=0;K<R::Cap;++K){
  const auto Mark=K<Used?Mint:K<Projected?(Projected>Budget?Red:Gold):K<Budget?Dull:Sheet;
  Page.Box(830+K*20,43,16,7,Mark);
 }
 const int Next=R::NextMark(P.GunLevel(Gun),P.Rarity(Gun));
 Page.Text(!B.Loan&&Next?FString::Printf(TEXT("+1 fitting point at MK %d"),Next):
   FString(B.Loan?TEXT("Range loan    /    Unsaved"):TEXT("Full fitting budget")),830,56,14,Faint);
 Page.Button(L::Back,Gesture?TEXT("B   Cancel"):TEXT("B / Esc   Back"),Faint);
 Page.Text(TEXT("Right stick   /   WASD   /   Drag to rotate"),334,104,14,White);
 Page.Text(Close?TEXT("Z / Wheel    Zoom out"):TEXT("Z / Wheel    Zoom in"),932,104,14,Faint);
 Page.Box(1090,106,9,11,Enamel::RGB(PaintNow.Body));Page.Box(1099,106,9,11,Accent);
 Page.Text(PaintNow.Name,1116,103,14,White);
 Page.Box(48,578,1183,1,Line);

 if(Palette){
  const bool Isles=Tideplate::Printed(Pick);
  const int Count=Isles?Tideplate::Count:Enamel::Styles(&P);
  Page.Button(Tideplate::BenchShift,Isles?TEXT("L3 / V    Standard skins"):TEXT("L3 / V    Tideplates"),Gold,Isles,15);
  if(Isles)Tideplate::Plaque(HUD,F,Canvas,Pick);
  int Owned=0;
  for(int K=0;K<Count;++K){
   const int FinishId=K+(Isles?Tideplate::First:0);
   const bool Here=FinishId==Pick,Have=Enamel::Owned(&P,FinishId),On=FinishId==Fitted;
   Owned+=Have;
   const auto Row=L::Skin(K,Count);
   const auto& Swatch=Enamel::Coats[FinishId];
   Page.Panel(Row,Here?Selected:Page.Over(Row)?Line:K%2?Sheet:Deep);
   if(Here)Page.Box(Row.X,Row.Y,4,Row.H,Mint);
   Page.Box(61,Row.Y+4,16,Row.H-8,Enamel::RGB(Swatch.Body));
   Page.Box(77,Row.Y+4,8,Row.H-8,Enamel::RGB(Swatch.Detail));
   Page.Text(Swatch.Name,95,Row.Y+(Row.H-15)*.42f,15,Here||Have?White:Faint);
   Page.Text(On?TEXT("ON"):Have?TEXT("OWNED"):TEXT("LOCKED"),247,Row.Y+(Row.H-13)*.42f,13,On?Mint:Have?Faint:Gold);
  }
  Page.Text(FString::Printf(TEXT("SKINS    /    %d OF %d OWNED"),Owned,Count),48,101,15,Mint);
  const bool Available=Enamel::Owned(&P,Pick);
  Page.Text(Compare?TEXT("INSTALLED GUN"):Pick==Fitted?TEXT("CURRENT SKIN"):Available?TEXT("PREVIEW"):TEXT("LOCKED PREVIEW"),335,508,14,Available?Mint:Gold);
  Page.Text(PaintNow.Name,334,526,25,White);
  Page.Text(TEXT("D-pad / Arrows    Browse    +    LB / RB    Owned only"),833,533,15,Faint);
  FString Note=D.Notice;
  if(Compare)Note=TEXT("Showing the installed skin and attachments. Y / C returns to your preview.");
  else if(!Available)Note=Requirement(P,Pick);
  else if(Note.IsEmpty())Note=Pick==Fitted?TEXT("Already fitted. Browse a different skin to preview it on your draft."):
      TEXT("Apply changes only the skin on this weapon. Your draft attachments stay separate.");
  Page.Text(Note,48,592,17,!Available&&!Compare?Gold:White);
  Page.Button(L::Previous,TEXT("LB / Q    Prev owned"),Faint);
  Page.Button(L::Next,TEXT("RB / E    Next owned"),Faint);
  Page.Button(L::Compare,Compare?TEXT("Y / C    Preview"):TEXT("Y / C    Compare"),Gold,Compare);
  Page.Button(L::Center,TEXT("R3 / R    Reset"),Faint);
  Page.Button(L::CloseUp,Close?TEXT("X / Z    Zoom out"):TEXT("X / Z    Zoom in"),Faint,Close);
  Page.Button(L::Apply,Compare?TEXT("A / Enter    Preview"):!Available?TEXT("Locked"):Pick==Fitted?TEXT("Equipped"):TEXT("A / Enter    Apply skin"),
      Compare||Available?Mint:Dull,Compare||(Available&&Pick!=Fitted));
  return;
 }

 Page.Text(TEXT("SOCKETS    /    UP + DOWN"),48,101,14,Faint);
 Page.Text(FString::Printf(TEXT("%d / %d"),B.Total(),R::Inventory),249,101,14,Mint);
 for(int K=0;K<R::Sockets;++K){
  const bool Here=K==S;
  const int V=R::Read(D.Draft,K);
  const FRect Row{48,138.f+R::CardPitch*K,263,R::CardHeight};
  Page.Panel(Row,Here?Selected:Page.Over(Row)?Line:K%2?Sheet:Deep);
  if(Here)Page.Box(48,Row.Y,4,Row.H,Mint);
  if(B.TrackedSlot()==K)Page.Box(149,Row.Y+8,7,7,Gold);
  if(V!=B.Part(Gun,K))Page.Box(305,Row.Y+2,3,Row.H-4,Gold);
  Page.Text(BenchText::Slot(K),59,Row.Y+3,14,Here?White:Faint);
  const auto Title=BenchText::Name(K,V);
  Page.Text(Title,165,Row.Y+3,Title.Len()>14?13:14,V?BenchText::Color(B.Tier(K,V)):Dull);
 }
 if(!Gesture){
  Page.Button(L::Reset,TEXT("Home    Reset"),Faint,false,14);
  if(!B.Loan)Page.Button(L::Track,Pin?TEXT("RT / T   Untrack"):TEXT("RT / T   Track"),Pin?Gold:R::Collectible(S,I)&&Grade<R::Tiers?Mint:Dull,Pin,14);
 }
 Page.Box(318,374,575,47,Deep);
 const bool Glass=S==R::Optic||S==R::Reticle||S==R::Tint;
 const bool Decorative=S==R::Reticle||S==R::Tint;
 auto Tile=[&](UTexture2D* Texture,int Row,int Rows){
  if(Texture&&I>0)HUD.DrawTexture(Texture,Page.X0+322*Page.Scale,Page.Y0+375*Page.Scale,84*Page.Scale,45*Page.Scale,
    float(I-1)/8.f,float(Row)/Rows,1.f/8,1.f/Rows);
 };
 bool Picture=true;
 if(Glass){
  FluxGlass::Preview(HUD,Canvas,R::Read(D.Proposal,R::Optic),R::Read(D.Proposal,R::Reticle),
   R::Read(D.Proposal,R::Tint),FVector2D(Page.X0+364*Page.Scale,Page.Y0+397*Page.Scale),22*Page.Scale);
 }else if(S==R::Charm&&I)Tile(D.Tokens.Get(),0,1);
 else if(Hardware&&S<6)Tile(D.Atlas.Get(),S,6);
 else if(Hardware&&S>=R::Legacy)Tile(D.Mechanisms.Get(),S-R::Legacy,5);
 else Picture=false;
 const int Left=Picture?416:330;
 const int Cost=R::Price(S,I);
 const FString Quality=!I?FString(TEXT("Factory")):Decorative?FString(TEXT("Free")):Grade?FString(BenchText::Grade(Grade)):
    FString::Printf(TEXT("%s  /  LV %d"),BenchText::Grade(S==R::Charm?Keepsakes::Base(I):R::GradeFloor(I)),B.Need(S,I));
 Page.Text(FString::Printf(TEXT("%s    /    %s"),BenchText::Slot(S),*BenchText::Name(S,I)),Left,376,16,White);
 Page.Text(Quality,759,377,15,Grade&&!Decorative?BenchText::Color(Grade):I&&!Decorative?Gold:Faint);
 FString Caption=TEXT("Use left / right to preview a part. A adds it to this draft.");
 if(Hardware){
  const auto& Part=R::Guide[S][I-1];
  Caption=FString::Printf(TEXT("%d pt    /    +%d%% %s     -%d%% %s"),Cost,R::GradeBonus(Part,Grade?Grade:R::GradeFloor(I)),
   BenchText::Axis(Part.Gain),Part.Drawback,BenchText::Axis(Part.Lose));
 }else if(I&&S==R::Charm)Caption=BenchText::TokenBonus(I,Grade?Grade:Keepsakes::Base(I));
 else if(Decorative)Caption=TEXT("Free choice. Works with every sight.");
 Page.Text(Caption,Left,398,14,Faint);

 for(int K=0;K<=R::Items;++K){
  const auto Row=L::Part(K);
  const bool Have=B.Tier(S,K)>0,Chosen=R::Read(D.Draft,S)==K;
  const bool Free=!R::Collectible(S,K);
  const bool Tracked=!Free&&R::Key(S,K)==B.Tracked;
  const auto Rank=Free?Faint:Have?BenchText::Color(B.Tier(S,K)):Dull;
  const auto Title=BenchText::Name(S,K);
  Page.Panel(Row,K==I?Selected:Page.Over(Row)?Line:Sheet);
  Page.Box(Row.X,Row.Y,K==I?5:3,Row.H,K==I?Mint:Rank);
  if(Tracked)Page.Box(Row.X+Row.W-5,Row.Y,4,Row.H,Gold);
  Page.Text(Title,Row.X+11,Row.Y+4,Title.Len()>15?14:16,K==I?White:Have||Free?White:Faint);
  if(Chosen)Page.Text(TEXT("+"),Row.X+Row.W-18,Row.Y+3,16,Mint);
  const auto Detail=Free?FString(K?TEXT("Free choice"):TEXT("No cost")):Have?FString(BenchText::Grade(B.Tier(S,K))):
      FString::Printf(TEXT("Locked  LV %d"),B.Need(S,K));
  Page.Text(Detail,Row.X+11,Row.Y+25,13,Rank);
  const int Points=R::Price(S,K);
  if(Points)Page.Text(FString::Printf(TEXT("%d pt"),Points),Row.X+142,Row.Y+25,13,K==I?Mint:Faint);
 }
 Stats(Page,P,*D.Trial.Get(),Gun);
 FString Hint=D.Notice;
 bool Repeated=false;
 if(Hint.IsEmpty()&&Pin){
  Hint=P.Level<B.TrackLevel()?FString::Printf(TEXT("Tracking %s. Next tier at operator level %d."),*BenchText::Name(S,I),B.TrackLevel()):
       FString::Printf(TEXT("Tracking %s. Next tier within %d drops or on a boss win."),*BenchText::Name(S,I),B.Goal()-B.Tracker);
 }
 if(Hint.IsEmpty()&&S==R::Optic&&I)Hint=FluxGlass::Description(I);
 if(Hint.IsEmpty()&&Hardware){
  const auto Effect=R::Guide[S][I-1].Effect;
  Hint=BenchText::Event(Effect);
  if(Effect>=R::FirstRound&&Effect!=R::Counterload&&Effect!=R::ArcBrake)Hint+=TEXT("    Timing bonuses share an 18% cap.");
 }
 if(Hardware&&!Gesture&&D.Notice.IsEmpty()&&!Pin&&Projected<=Budget){
  const FString Shared=SharedPerk(D.Proposal,S);
  Repeated=!Shared.IsEmpty();
  if(Repeated){
   Hint=S==R::Optic?FluxGlass::Description(I):BenchText::Event(R::Guide[S][I-1].Effect);
   Hint+=Shared;
  }
 }
 if(Hint.IsEmpty()&&S==R::Charm)Hint=FString::Printf(TEXT("%d / 8 charms    /    Land hits, then reload to activate a charm."),B.CharmsFound());
 if(Hint.IsEmpty())Hint=TEXT("Left / right    Browse     +    In draft     LB / RB    Jump three sockets     X    Install");
 if(Projected>Budget&&!Gesture&&!Pin&&D.Notice.IsEmpty())Hint=TEXT("Over budget. Remove a part or raise weapon mastery.");
 Page.Text(Hint,48,591,16,Gesture||Repeated?Gold:White);
 const FString CostNote=B.Loan?FString(TEXT("Loan")):FString::Printf(TEXT("%d springs"),B.Spares);
 Page.Text(FString::Printf(TEXT("%s    /    Preview %d of %d pt"),*CostNote,Projected,Budget),975,592,15,Projected>Budget?Red:Mint);
 if(Gesture){
  Page.Button({808,633,196,48},TEXT("A / Enter    Confirm"),Gold,true);
  Page.Text(TEXT("B / Esc    Cancel"),1030,649,16,Faint);return;
 }
 Page.Button({48,633,164,48},TEXT("Y / K    Kit Bag"),Faint);
 Page.Button({220,633,174,48},TEXT("L3 / P    Designs"),Faint);
 const int Price=B.Price(S,I);
 const auto Action=Price?FString::Printf(TEXT("R3 / R    %s    %d"),Grade?TEXT("Upgrade"):TEXT("Craft"),Price):
    Grade==R::Tiers?FString(TEXT("Max tier")):FString(TEXT("No craft needed"));
 Page.Button({402,633,215,48},Action,Price?Gold:Dull);
 Page.Button({625,633,175,48},TEXT("View / V    Ideas"),Faint);
 Page.Button({808,633,196,48},I&&I==R::Read(D.Draft,S)?TEXT("A    Remove"):TEXT("A / Enter    Add"),Mint,true);
 Page.Button({1012,633,219,48},TEXT("X / F    Install"),Dirty?Gold:Dull,Dirty);
}
