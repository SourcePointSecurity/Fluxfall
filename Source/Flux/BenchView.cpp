#include "BenchDesk.h"
#include "BenchGuide.h"
#include "Field.h"
#include "FluxGlass.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

void FBenchDesk::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)
{
 if(!Trial.IsValid())return;
 if(Card.Active){Card.Draw(*this,HUD,F,Canvas);return;}
 if(Studio.Active){Studio.Draw(HUD,F,Canvas);return;}
 if(Showroom.Stage.Active&&!Plans&&!Ideas){Showroom.Draw(HUD,F,Canvas);return;}
 const auto& P=*F.P;
 const auto& Bank=P.Bench;
 const auto& Candidate=*Trial.Get();
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Ink(.003f,.008f,.016f),Deep(.007f,.018f,.032f),Sheet(.015f,.037f,.062f),
  Line(.042f,.088f,.13f),White(.93f,.97f,1),Faint(.51f,.68f,.77f),Dull(.29f,.42f,.5f),
  Gold(1,.67f,.22f),Mint(.2f,.98f,.8f),Pick(.022f,.134f,.156f),Red(1,.32f,.23f);
 const int Used=BenchRules::Spend(Draft),Budget=Bank.Capacity(P,Gun);
 const int Projected=BenchRules::Spend(Proposal);
 const bool Dirty=Draft!=Bank.Get(Gun),Gesture=Prompt!=EPrompt::None;
 const bool Catalog=Plans||Ideas;
 const bool Pin=BenchRules::Collectible(Slot,Item)&&Bank.Tracked==BenchRules::Key(Slot,Item);
 const auto& Pointer=F.Pointer;
 auto Box=[&](float X,float Y,float W,float H,FLinearColor C){HUD.DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Label=[&](const FString& S,float X,float Y,float Size,FLinearColor C,bool Center=false){
  FluxText(&Canvas,S,X0+X*U,Y0+Y*U,Size*U,C,Center);
 };
 auto Btn=[&](float X,float Y,float W,float H,const FString& S,FLinearColor C,bool Sel=false){
  const bool Hot=Pointer.Over(X,Y,W,H);
  Box(X,Y,W,H,Sel||Hot?Pick:Sheet);
  if(Sel||Hot)Box(X,Y+H-3,W,3,C);
  Label(S,X+W*.5f,Y+(H-16)*.45f,16,C,true);
 };
 HUD.DrawRect(Ink,0,0,Canvas.SizeX,Canvas.SizeY);
 Box(48,29,5,45,Gold);
 Label(TEXT("GUNSMITH"),67,18,29,White);
 if(!Gesture)Btn(67,55,190,28,TEXT("Start / I   Inspect"),Mint);
 Label(FString::Printf(TEXT("%s    /    MK %d"),P.Gun(Gun).Name,P.GunLevel(Gun)),299,32,21,P.LootColor(Gun));
 Label(Bank.Loan?FString(TEXT("LOAN KIT    /    ALL PARTS + CHARMS    /    UNSAVED")):
   FString::Printf(TEXT("%d / %d PARTS   %d / 8 CHARMS   %d SPRINGS"),Bank.Total(),BenchRules::Inventory,Bank.CharmsFound(),Bank.Spares),300,60,14,Faint);
 if(!Catalog&&!Bank.Loan&&!Gesture){
  const bool Eligible=BenchRules::Collectible(Slot,Item)&&Bank.Tier(Slot,Item)<BenchRules::Tiers;
  Btn(648,30,160,41,Pin?TEXT("RT / T   Untrack"):TEXT("RT / T   Track"),Pin?Gold:Eligible?Mint:Dull,Pin);
 }
 Label(FString::Printf(TEXT("%d / %d   POINTS"),Used,Budget),831,30,16,Mint);
 for(int I=0;I<BenchRules::Cap;++I){
  const bool ActivePoint=I<Used;
  const bool PreviewPoint=I>=Used&&I<Projected;
  Box(830+I*20,54,16,7,ActivePoint?Mint:PreviewPoint?(Projected>Budget?Red:Gold):I<Budget?Dull:Sheet);
 }
 const int NextBudget=BenchRules::NextMark(P.GunLevel(Gun),P.Rarity(Gun));
 if(!Bank.Loan&&NextBudget)
  Label(FString::Printf(TEXT("+1 fitting point at MK %d"),NextBudget),830,65,14,Faint);
 else Label(TEXT("Full fitting budget"),830,65,14,Faint);
 Btn(1097,30,134,40,Gesture?TEXT("B   Cancel"):TEXT("B / Esc   Back"),Faint);
 Box(48,91,1183,1,Line);
 Label(Ideas?TEXT("SUGGESTED PARTS"):Plans?TEXT("SAVED SOCKETS"):TEXT("DRAFT   /   UP + DOWN"),48,105,15,Faint);
 Label(Ideas?TEXT("BUILD IDEAS   /   UP + DOWN"):Plans?TEXT("DESIGNS   /   SELECT A SLOT"):TEXT("PARTS   /   LEFT + RIGHT"),325,105,15,Faint);
 Label(Ideas?TEXT("BUILD   VS   INSTALLED"):Plans?TEXT("SAVED DESIGN   VS   INSTALLED"):TEXT("PREVIEW   VS   INSTALLED"),708,105,15,Gold);
 Label(Dirty?TEXT("UNAPPLIED"):TEXT("INSTALLED"),1126,105,14,Dirty?Gold:Mint);
 for(int S=0;S<BenchRules::Sockets;++S){
  const int Selected=BenchRules::Read(Catalog?Proposal:Draft,S);
  const bool Here=Slot==S&&!Catalog;
  const float Y=138+BenchRules::CardPitch*S;
  constexpr int Height=BenchRules::CardHeight;
  Box(48,Y,263,Height,Here?Pick:!Catalog&&Pointer.Over(48,Y,263,Height)?Line:Deep);
  if(Here)Box(48,Y,4,Height,Mint);
  if(!Catalog&&Bank.TrackedSlot()==S)Box(150,Y+8,7,7,Gold);
  const bool Changed=Selected!=Bank.Part(Gun,S);
  if(Changed)Box(305,Y+2,3,Height-4,Gold);
  Label(BenchText::Slot(S),59,Y+3,14,Here?White:Faint);
  FString Mount=BenchText::Name(S,Selected);
  Label(Mount,167,Y+3,Mount.Len()>14?13:14,Selected?BenchText::Color(Bank.Tier(S,Selected)):Dull);
 }
 if(Ideas){
  for(int J=0;J<BenchGuide::Roles;++J){
   const int Y=138+54*J;
   Box(324,Y,366,50,J==Idea?Pick:Pointer.Over(324,Y,366,50)?Line:Sheet);
   if(J==Idea)Box(324,Y,5,50,Mint);
   Label(FString::Printf(TEXT("%02d"),J+1),342,Y+16,15,J==Idea?Mint:Dull);
   Label(BenchGuide::Role(J),378,Y+14,18,White);
   Label(BenchGuide::Focus(J),548,Y+16,15,J==Idea?Mint:Faint);
  }
 }else if(Plans){
  for(int I=0;I<3;++I){
   const int64 Plan=Bank.Pattern(Gun,I);
   const int Y=142+133*I;
   Box(324,Y,366,124,I==Page?Pick:Pointer.Over(324,Y,366,124)?Line:Sheet);
   Label(FString::Printf(TEXT("DESIGN    %02d"),I+1),342,Y+18,18,Page==I?Mint:White);
   if(Plan==INDEX_NONE)Label(TEXT("Empty    /    Save the current draft"),342,Y+65,17,Faint);
   else{
    Label(FString::Printf(TEXT("%d / %d   points"),BenchRules::Spend(Plan),Budget),532,Y+20,15,Gold);
    const int Glass=BenchRules::Read(Plan,BenchRules::Optic),Tube=BenchRules::Read(Plan,BenchRules::Barrel);
    Label(FString::Printf(TEXT("%s   /   %s"),*BenchText::Name(BenchRules::Optic,Glass),*BenchText::Name(BenchRules::Barrel,Tube)),342,Y+55,17,Faint);
    Label(Plan==Bank.Get(Gun)?TEXT("INSTALLED"):Plan==Draft?TEXT("IN DRAFT"):TEXT("AVAILABLE"),342,Y+88,15,White);
   }
  }
 }else{
  for(int I=0;I<=8;++I){
   const int Y=138+48*I;
   const int Grade=Bank.Tier(Slot,I),Price=BenchRules::Price(Slot,I);
   const bool Here=I==Item,Chosen=I==BenchRules::Read(Draft,Slot);
   const bool Free=!BenchRules::Collectible(Slot,I);
   const auto C=Free?Faint:BenchText::Color(Grade);
   Box(324,Y,366,44,Here?Pick:Pointer.Over(324,Y,366,44)?Line:Sheet);
   Box(324,Y,Here?6:3,44,Here?Mint:C);
   if(!Free&&BenchRules::Key(Slot,I)==Bank.Tracked)Box(679,Y+7,4,30,Gold);
   if(Chosen)Label(TEXT("+"),337,Y+10,17,Mint);
   Label(BenchText::Name(Slot,I),356,Y+11,17,Here?White:Grade?C:Free?Faint:Dull);
   if(!Free){
    const FString Mark=Grade?BenchText::Grade(Grade):FString::Printf(TEXT("LV %d"),Bank.Need(Slot,I));
    Label(Mark,545,Y+13,14,C);
   }
   Label(Price?FString::Printf(TEXT("%d pt"),Price):FString(TEXT("Free")),639,Y+12,15,Here?Mint:Faint);
  }
 }
 Box(706,138,525,432,Deep);
 const int I=Catalog?BenchRules::Read(Proposal,BenchRules::Optic):Item;
 const int S=Catalog?BenchRules::Optic:Slot;
 const int Grade=Bank.Tier(S,I);
 const bool Hardware=S<BenchRules::Functional&&I!=0;
 const bool Charm=S==BenchRules::Charm;
 const bool Scope=S==BenchRules::Optic||S==BenchRules::Reticle||S==BenchRules::Tint||Catalog;
 const int E=Hardware?FMath::Max(Grade,BenchRules::GradeFloor(I)):1;
 Label(Ideas?FString(BenchGuide::Role(Idea)):Plans?FString::Printf(TEXT("Design %02d"),Page+1):BenchText::Name(S,I),726,153,22,White);
 if(Scope){
  FluxGlass::Preview(HUD,Canvas,BenchRules::Read(Proposal,BenchRules::Optic),BenchRules::Read(Proposal,BenchRules::Reticle),
   BenchRules::Read(Proposal,BenchRules::Tint),FVector2D(X0+1156*U,Y0+202*U),43*U);
 }else if(Charm&&I&&Tokens.IsValid()){
  HUD.DrawTexture(Tokens.Get(),X0+1035*U,Y0+139*U,185*U,98.66f*U,float(I-1)/8.f,0,1.f/8,1);
 }else if(I&&S<6&&Atlas.IsValid()){
  HUD.DrawTexture(Atlas.Get(),X0+1035*U,Y0+139*U,185*U,98.66f*U,float(I-1)/8.f,float(S)/6.f,1.f/8,1.f/6);
 }else if(Hardware&&S>=BenchRules::Legacy&&Mechanisms.IsValid()){
  HUD.DrawTexture(Mechanisms.Get(),X0+1035*U,Y0+139*U,185*U,98.66f*U,float(I-1)/8.f,float(S-BenchRules::Legacy)/5.f,1.f/8,1.f/5);
 }
 if(Ideas){
  Label(FString::Printf(TEXT("%d points     /     %s"),Projected,*BenchText::Name(S,I)),726,196,16,Faint);
  Label(BenchGuide::Advice(Idea),726,246,16,Mint);
 }else if(Charm&&I){
  const int Tier=Grade?Grade:Keepsakes::Base(I);
  Label(FString::Printf(TEXT("%s    /    Free slot"),BenchText::Grade(Grade)),726,185,16,Grade?BenchText::Color(Grade):Gold);
  Label(FString::Printf(TEXT("%d hit%s    /    Reload    /    %.1f s"),Keepsakes::Threshold(Candidate.MagazineFor(Gun)),
    Candidate.MagazineFor(Gun)>1?TEXT("s"):TEXT(""),Keepsakes::Span(Tier)),726,212,16,White);
  Label(BenchText::TokenBonus(I,Tier),726,246,16,Mint);
 }else if(Hardware&&!Plans){
  const auto& Part=BenchRules::Guide[S][I-1];
  Label(FString::Printf(TEXT("%s    /    %d pt"),BenchText::Grade(Grade),Part.Cost),726,185,16,Grade?BenchText::Color(Grade):Gold);
  Label(FString::Printf(TEXT("+%d%% %s       -%d%% %s"),BenchRules::GradeBonus(Part,E),BenchText::Axis(Part.Gain),Part.Drawback,BenchText::Axis(Part.Lose)),726,211,15,Faint);
  Label(BenchText::Event(Part.Effect),726,246,16,Mint);
 }else{
  Label(Plans?TEXT("Load this kit into the draft to edit it."):I?TEXT("No points or materials needed."):TEXT("Original equipment. No point cost."),726,196,16,Faint);
  Label(Plans?TEXT("Your highest part tiers apply to every saved design."):Charm?TEXT("Any charm fits for free. Hit targets and reload to activate it."):S==BenchRules::Reticle?TEXT("Works with any sight, including the factory lens."):
   S==BenchRules::Tint?TEXT("The selected reticle uses this highlight color."):TEXT("Add a part to see its effects and tradeoffs."),726,246,16,Mint);
 }
 Box(726,279,484,1,Line);
 Label(TEXT("STAT"),726,291,14,Dull);Label(TEXT("FITTED"),943,291,14,Dull);
 Label(TEXT("PREVIEW"),1051,291,14,Dull);Label(TEXT("DELTA"),1160,291,14,Dull);
 auto Stat=[&](int Row,const TCHAR* Title,float Old,float Future,int Digits,bool Lower=false){
  const float Y=318+26.6f*Row;
  const float Change=FMath::IsNearlyZero(Old)?0:100.f*(Future/Old-1);
  const bool Same=FMath::Abs(Change)<.05f;
  const auto C=Same?Faint:((Change<0)==Lower?Mint:Red);
  auto Print=[Digits](float X){
   if(X>=1000000)return FString::Printf(TEXT("%.1fM"),X/1000000);
   if(X>=10000)return FString::Printf(TEXT("%.1fk"),X/1000);
   return Digits==0?FString::Printf(TEXT("%.0f"),X):Digits==1?FString::Printf(TEXT("%.1f"),X):FString::Printf(TEXT("%.2f"),X);
  };
  Label(Title,726,Y,16,Faint);
  Label(Print(Old),943,Y,16,White);
  Label(Print(Future),1051,Y,16,C);
  Label(Same?TEXT("-"):FString::Printf(TEXT("%+.0f%%"),Change),1160,Y,15,C);
 };
 Stat(0,TEXT("Power / pellet"),P.DamageFor(Gun),Candidate.DamageFor(Gun),1);
 Stat(1,TEXT("Rounds / min"),60/P.IntervalFor(Gun),60/Candidate.IntervalFor(Gun),0);
 Stat(2,TEXT("Magazine"),P.MagazineFor(Gun),Candidate.MagazineFor(Gun),0);
 Stat(3,TEXT("Reload    s"),P.ReloadFor(Gun),Candidate.ReloadFor(Gun),2,true);
 Stat(4,TEXT("Spread    deg"),P.SpreadFor(Gun),Candidate.SpreadFor(Gun),2,true);
 const auto Current=Bank.Stats(Gun),Fit=Candidate.Bench.Stats(Gun);
 Stat(5,TEXT("ADS speed    %"),Current.Aim()*100,Fit.Aim()*100,0);
 Stat(6,TEXT("Kick    %"),Current.Recoil()*100,Fit.Recoil()*100,0,true);
 Stat(7,TEXT("Travel speed    %"),Current.Movement()*100,Fit.Movement()*100,0);
 Stat(8,TEXT("Sustained DPS"),P.DPSFor(Gun),Candidate.DPSFor(Gun),1);
 FString Hint=Notice;
 if(Hint.IsEmpty()&&Ideas)Hint=TEXT("Uses your current parts and points. A loads a draft. X on the Parts screen installs it.");
 if(Hint.IsEmpty()&&!Catalog&&Bank.Tracked>=0){
  const FString Title=BenchText::Name(Bank.TrackedSlot(),Bank.TrackedPart());
  Hint=P.Level<Bank.TrackLevel()?FString::Printf(TEXT("Tracking %s    /    Next tier opens at operator level %d."),*Title,Bank.TrackLevel()):
    FString::Printf(TEXT("Tracking %s    /    Next tier within %d part drops or on a boss win."),*Title,Bank.Goal()-Bank.Tracker);
 }
 if(Hint.IsEmpty()&&Charm)Hint=Bank.Loan?TEXT("All eight charms available. Test trigger hits and a reload on the range."):
   TEXT("Earn a charm with every tenth part or on the first boss win. Craft with springs.");
 if(Hint.IsEmpty()&&!Plans&&I&&Slot==BenchRules::Optic)Hint=FluxGlass::Description(I);
 if(Hint.IsEmpty()&&!Catalog&&!I&&S>=BenchRules::Legacy&&S<BenchRules::Functional)
  Hint=TEXT("Choose a part, then press Start / I to see it on the receiver. You can preview locked parts.");
 if(Hint.IsEmpty()&&!Catalog&&Hardware&&S>=BenchRules::Legacy&&BenchRules::Guide[S][I-1].Effect>=BenchRules::FirstRound)
  Hint=TEXT("Timing bonuses share an 18% damage cap. Duplicate perks count once.");
 if(Hint.IsEmpty())Hint=Plans?TEXT("Three designs per gun. Share your draft or load a code with R3 / R."):
   TEXT("LB / RB   Skip three sockets      +   In draft      A   Add or remove      X   Install");
 if(Projected>Budget&&!Gesture&&!Catalog&&!Pin&&Notice.IsEmpty())Hint=TEXT("Too many points. Remove a part or increase weapon mastery.");
 Label(Hint,48,590,16,Gesture?Gold:White);
 Label(FString::Printf(TEXT("Preview     %d / %d points"),Projected,Budget),1007,590,16,Projected>Budget?Red:Mint);
 if(Gesture){
  Btn(808,633,196,48,TEXT("A / Enter    Confirm"),Gold,true);
  Label(TEXT("B / Esc    Cancel"),1030,649,16,Faint);
  return;
 }
 Btn(48,633,164,48,TEXT("Y / K    Kit Bag"),Faint);
 Btn(220,633,174,48,Plans?TEXT("L3 / P    Parts"):TEXT("L3 / P    Designs"),Faint);
 if(Plans)Btn(402,633,215,48,TEXT("R3 / R   Design code"),Mint);
 if(!Catalog){
  const int Price=Bank.Price(Slot,Item);
  const FString Action=Price?FString::Printf(TEXT("R3 / R   %s   %d"),Grade?TEXT("Upgrade"):TEXT("Craft"),Price):
   Grade==BenchRules::Tiers?FString(TEXT("Max tier")):FString(TEXT("No craft needed"));
  Btn(402,633,215,48,Action,Price?Gold:Dull);
 }
 Btn(625,633,175,48,Ideas?TEXT("View / V   Parts"):TEXT("View / V   Ideas"),Ideas?Mint:Faint,Ideas);
 Btn(808,633,196,48,Catalog?TEXT("A / Enter    Load"):Item==BenchRules::Read(Draft,Slot)&&Item?TEXT("A    Remove"):TEXT("A / Enter    Add"),Mint,true);
 Btn(1012,633,219,48,Ideas?TEXT("X / Del   Clear draft"):Plans?TEXT("X / F    Save draft"):TEXT("X / F    Install"),Ideas?Faint:Dirty||Plans?Gold:Dull,Dirty&&!Ideas);
}
