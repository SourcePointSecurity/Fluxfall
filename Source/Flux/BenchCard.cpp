#include "BenchCard.h"
#include "BenchDesk.h"
#include "Field.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformApplicationMisc.h"

namespace FluxFitting
{
 // FF1 keeps its original grouping and check seed. New cards always show
 // all eighteen digit positions in the same order as the visible list.
 static FString Format(int64 Code,bool Classic)
 {
  if(!BenchRules::Shape(Code))return {};
  static_assert(BenchRules::Sockets==18&&BenchRules::Items==8);
  FString Text=Classic?TEXT("FF1"):TEXT("FF2");
  int Check=Classic?1:2;
  const int Count=Classic?BenchRules::OldSlots:int(BenchRules::Sockets);
  for(int S=0;S<Count;++S){
   if(S%5==0)Text.AppendChar('-');
   const int Digit=BenchRules::Read(Code,Classic?BenchRules::OldSocket(S):S);
   Text.AppendChar(TCHAR('0'+Digit));Check=(10*Check+Digit)%97;
  }
  return Text+FString::Printf(TEXT("-%02d"),Check);
 }
 FString Write(int64 Code){return Format(Code,false);}
 bool ReadCard(const FString& Line,int64& Out)
 {
  if(Line.Len()>64)return false;
  const FString Text=Line.TrimStartAndEnd();
  const bool Classic=Text.Len()==22;
  if(!Classic&&Text.Len()!=28)return false;
  const int Count=Classic?BenchRules::OldSlots:int(BenchRules::Sockets);
  int64 Code=0;
  for(int S=0;S<Count;++S){
   const int I=Text[4+S+S/5]-'0';
   if(I<0||I>BenchRules::Items)return false;
   Code=BenchRules::Set(Code,Classic?BenchRules::OldSocket(S):S,I);
  }
  if(!Format(Code,Classic).Equals(Text,ESearchCase::IgnoreCase))return false;
  Out=Code;return true;
 }
 // Find the largest subset of owned parts that fits. On ties, prefer a
 // larger point spend, then earlier slots. Cosmetic items stay on the card.
 FMatch Match(const UFluxSave& P,int Gun,int64 Request)
 {
  using namespace BenchRules;
  FMatch Result;
  const auto& B=P.Bench;
  if(!Shape(Request)||!B.CanFit(P,Gun,0))return Result;
  const int Budget=B.Capacity(P,Gun);
  struct FOption{int64 Code=0;int Count=-1;};
  FOption Picks[Cap+1];Picks[0].Count=0;
  for(int S=0;S<Sockets;++S){
   const int I=Read(Request,S);if(!I)continue;
   if(!B.Tier(S,I)){
    ++Result.Missing;if(Result.First==INDEX_NONE)Result.First=S;
    continue;
   }
   const int Cost=Price(S,I);
   if(Cost==0){Result.Code=Set(Result.Code,S,I);continue;}
   for(int N=Budget;N>=Cost;--N){
    const auto& Prev=Picks[N-Cost];
    if(Prev.Count>=0&&Prev.Count+1>Picks[N].Count){
     Picks[N].Count=Prev.Count+1;Picks[N].Code=Set(Prev.Code,S,I);
    }
   }
  }
  int Best=0;
  for(int N=1;N<=Budget;++N)if(Picks[N].Count>=Picks[Best].Count)Best=N;
  // A radix-nine build and a classic free socket cannot be joined by OR.
  for(int S=0;S<Functional;++S){
   const auto Part=Read(Picks[Best].Code,S);
   if(Part)Result.Code=Set(Result.Code,S,Part);
  }
  for(int S=0;S<Functional;++S){
   const int I=Read(Request,S);
   if(I&&B.Tier(S,I)&&!Read(Result.Code,S))++Result.Omitted;
  }
  return Result;
 }
}

void FBenchCard::Open(int64 Draft)
{
 Active=true;Cursor=0;Code=Draft;Confirm=false;Notice.Reset();
}
void FBenchCard::Input(FBenchDesk& Desk,AField& F,APlayerController& PC,bool Accept,bool TrackButton)
{
 using namespace BenchRules;
 using namespace FluxFitting;
 auto& Bank=F.P->Bench;
 const auto MatchNow=Match(*F.P,Desk.Gun,Code);
 const auto Key=[&](FKey K){return PC.WasInputKeyJustPressed(K);};
 const auto Hit=[&](int X,int W){return F.Pointer.Hit(X,631,W,48);};
 const auto Nav=[&](){Confirm=false;Notice.Reset();FluxSoundAtGain(F.GetWorld(),959,.3f);};
 if(Key(EKeys::Escape)||Key(EKeys::Tab)||Key(EKeys::Gamepad_FaceButton_Right)||F.Pointer.Hit(1097,30,134,40)){
  if(Confirm){Nav();return;}
  Active=false;Desk.Notice.Reset();return;
 }
 if(Accept||Hit(1000,231)){
  if(!Bank.CanFit(*F.P,Desk.Gun,MatchNow.Code)){Notice=TEXT("This gun is unavailable.");Confirm=false;return;}
  if(MatchNow.Code==Desk.Draft){Notice=TEXT("This selection already matches your draft.");return;}
  if(!Confirm&&(Desk.Draft!=Bank.Get(Desk.Gun)||MatchNow.Code!=Code)){
   Confirm=true;
   Notice=MatchNow.Code!=Code?TEXT("Replace draft with the fitting parts shown in green? Missing and over-budget parts stay off."):
     TEXT("Replace your current draft? The installed gun will stay unchanged.");
   return;
  }
  Desk.Draft=MatchNow.Code;Desk.Item=Read(Desk.Draft,Desk.Slot);
  Active=false;Desk.Plans=Desk.Ideas=false;Desk.Refresh(F);
  Desk.Notice=TEXT("Design in draft. X / F installs the parts. L3 / P opens Designs.");
  FluxSoundAtGain(F.GetWorld(),1138,.46f);return;
 }
 if(Confirm)return;
 // Clipboard data never enters the profile and only an explicit paste can
 // request a read. Invalid text never enters an onscreen message or a log.
 if(Key(EKeys::Gamepad_FaceButton_Top)||Key(EKeys::C)||Hit(48,166)){
  if(!F.Test)FPlatformApplicationMisc::ClipboardCopy(*Write(Code));
  Notice=TEXT("Design copied. The code carries part choices only.");return;
 }
 if(Key(EKeys::Gamepad_FaceButton_Left)||Key(EKeys::V)||Hit(222,166)){
  FString Line;
  if(!F.Test)FPlatformApplicationMisc::ClipboardPaste(Line);
  if(!ReadCard(Line,Code))Notice=TEXT("Enter a complete FF2 or FF1 code and both check digits. Your selection is unchanged.");
  else {Cursor=0;Notice=TEXT("Code read. Review the parts, then load the draft.");}
  return;
 }
 if(Key(EKeys::Gamepad_LeftThumbstick)||Key(EKeys::P)||Hit(396,180)){Open(Desk.Draft);Notice=TEXT("Reset to your draft.");return;}
 if(Key(EKeys::Gamepad_Special_Left)||Key(EKeys::Delete)||Hit(584,174)){Open(0);Notice=TEXT("Editor cleared. Installed parts and drafts are unchanged.");return;}
 if(TrackButton||Key(EKeys::T)||Hit(766,226)){
  int Target=Cursor;
  if(!Read(Code,Target)||Bank.Tier(Target,Read(Code,Target)))Target=MatchNow.First;
  if(Target==INDEX_NONE){Notice=TEXT("All chosen parts are available.");return;}
  const int I=Read(Code,Target);
  Cursor=Target;
  if(Bank.Tracked==BenchRules::Key(Target,I)){Notice=TEXT("Already tracking this part.");return;}
  if(Bank.Track(Target,I)){
   F.Store();
   Notice=F.SaveFail?TEXT("Save failed. Check your slot."):FString::Printf(TEXT("Tracking %s. Eligible at operator level %d."),*BenchText::Name(Target,I),Bank.TrackLevel());
  }
  return;
 }
 static const FKey Row[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
 static const FKey Pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight};
 const auto Put=[&](int I){Code=Set(Code,Cursor,I);Cursor=(Cursor+1)%Sockets;Nav();};
 for(int I=0;I<=Items;++I)if(Key(Row[I])||Key(Pad[I])||F.Pointer.Hit(680,222+37*I,550,34)){Put(I);return;}
 for(int S=0;S<Sockets;++S)if(F.Pointer.Hit(48,137+CardPitch*S,611,CardHeight)){Cursor=S;Nav();return;}
 const int DY=int(Key(EKeys::Gamepad_DPad_Down)||Key(EKeys::Down)||Key(EKeys::MouseScrollDown))-int(Key(EKeys::Gamepad_DPad_Up)||Key(EKeys::Up)||Key(EKeys::MouseScrollUp));
 const int DX=int(Key(EKeys::Gamepad_DPad_Right)||Key(EKeys::Right))-int(Key(EKeys::Gamepad_DPad_Left)||Key(EKeys::Left));
 if(DY){Cursor=(Cursor+Sockets+DY)%Sockets;Nav();}
 else if(DX){Code=Set(Code,Cursor,(Read(Code,Cursor)+DX+9)%9);Nav();}
}

void FBenchCard::Draw(const FBenchDesk& Desk,AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
 using namespace BenchRules;
 const auto& P=*F.P;
 const auto& B=P.Bench;
 const auto Match=FluxFitting::Match(P,Desk.Gun,Code);
 const int Budget=B.Capacity(P,Desk.Gun);
 const int N=Spend(Code);
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Ink(.003f,.008f,.016f),Deep(.007f,.018f,.032f),Sheet(.015f,.037f,.062f),
  Line(.042f,.088f,.13f),White(.93f,.97f,1),Faint(.51f,.68f,.77f),Dull(.29f,.42f,.5f),
  Gold(1,.67f,.22f),Mint(.2f,.98f,.8f),Pick(.022f,.134f,.156f),Red(1,.32f,.23f);
 const auto& Ptr=F.Pointer;
 auto Box=[&](float X,float Y,float W,float H,FLinearColor C){HUD.DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Label=[&](const FString& S,float X,float Y,float Size,FLinearColor C,bool Center=false){
  FluxText(&Canvas,S,X0+X*U,Y0+Y*U,Size*U,C,Center);
 };
 auto Btn=[&](float X,float Y,float W,float H,const FString& S,FLinearColor C,bool Sel=false){
  const bool Hot=Ptr.Over(X,Y,W,H);
  Box(X,Y,W,H,Sel||Hot?Pick:Sheet);
  if(Sel||Hot)Box(X,Y+H-3,W,3,C);
  Label(S,X+W*.5f,Y+(H-16)*.45f,16,C,true);
 };
 HUD.DrawRect(Ink,0,0,Canvas.SizeX,Canvas.SizeY);
 Box(48,29,5,45,Gold);
 Label(TEXT("DESIGN CODE"),67,18,29,White);
 Label(FString::Printf(TEXT("%s    /    MK %d"),P.Gun(Desk.Gun).Name,P.GunLevel(Desk.Gun)),67,57,17,P.LootColor(Desk.Gun));
 Label(FluxFitting::Write(Code),441,25,23,Mint);
 Label(TEXT("18 sockets    /    2 check digits    /    Accepts FF1"),442,61,15,Faint);
 Label(FString::Printf(TEXT("%d / %d   POINTS"),N,Budget),854,28,16,N>Budget?Red:Mint);
 Label(N>Budget?FString::Printf(TEXT("%d points will fit"),Spend(Match.Code)):B.Loan?FString(TEXT("Practice loan")):FString(TEXT("Your collection")),854,55,15,Faint);
 Btn(1097,30,134,40,Confirm?TEXT("B   Cancel"):TEXT("B / Esc   Back"),Faint);
 Box(48,91,1183,1,Line);
 Label(TEXT("SOCKET    /    UP + DOWN"),48,105,15,Faint);
 Label(TEXT("PART    /    LEFT + RIGHT"),280,105,15,Faint);
 Label(TEXT("FIT"),500,105,15,Faint);
 for(int S=0;S<Sockets;++S){
  const int Y=137+CardPitch*S,I=Read(Code,S);
  const bool Here=S==Cursor,Live=I&&I==Read(Match.Code,S);
  const auto Status=!I?Dull:Live?Mint:B.Tier(S,I)?Gold:Red;
  Box(48,Y,611,CardHeight,Here?Pick:!Confirm&&Ptr.Over(48,Y,611,CardHeight)?Line:S%2?Sheet:Deep);
  if(Here)Box(48,Y,4,CardHeight,Mint);
  Label(BenchText::Slot(S),62,Y+3,15,Here?White:Faint);
  Box(217,Y+1,30,CardHeight-2,Here?Mint:Line);
  Label(FString::FromInt(I),232,Y+2,16,Here?Deep:White,true);
  Label(BenchText::Name(S,I),280,Y+3,15,I?White:Dull);
  Label(!I?TEXT("-"):Live?TEXT("Ready"):B.Tier(S,I)?TEXT("Over budget"):
    BenchRules::Key(S,I)==B.Tracked?TEXT("Tracking"):TEXT("Missing"),500,Y+3,15,Status);
  if(I&&Price(S,I))Label(FString::Printf(TEXT("%d pt"),Price(S,I)),614,Y+4,14,Faint);
 }
 Label(TEXT("CHOOSE A PART    /    TYPE 0 TO 8 OR CLICK"),680,105,15,Gold);
 Box(680,137,550,74,Deep);
 Label(BenchText::Slot(Cursor),695,146,19,White);
 Label(FString::Printf(TEXT("%d missing     /     %d over budget     /     %d points ready"),Match.Missing,Match.Omitted,Spend(Match.Code)),695,178,16,Faint);
 for(int I=0;I<=Items;++I){
  const float Y=222+37*I;
  const bool Here=Read(Code,Cursor)==I;
  const int Grade=B.Tier(Cursor,I),Cost=Price(Cursor,I);
  const bool HasTier=Collectible(Cursor,I);
  Box(680,Y,550,34,Here?Pick:!Confirm&&Ptr.Over(680,Y,550,34)?Line:Sheet);
  Box(680,Y,Here?5:2,34,Here?Mint:HasTier?BenchText::Color(Grade):Dull);
  Label(FString::FromInt(I),696,Y+7,16,Here?Mint:Faint);
  Label(BenchText::Name(Cursor,I),739,Y+7,16,Here?Mint:White);
  Label(HasTier?Grade?BenchText::Grade(Grade):TEXT("Missing"):TEXT("Free"),985,Y+8,15,HasTier?Grade?BenchText::Color(Grade):Red:Faint);
  Label(Cost?FString::Printf(TEXT("%d pt"),Cost):TEXT("-"),1162,Y+7,16,Faint);
 }
 Label(Notice.IsEmpty()?TEXT("Enter the 18 middle digits. Loading a draft never spends springs or installs parts."):Notice,48,584,16,Confirm?Gold:White);
 if(!Confirm){
  Btn(48,631,166,48,TEXT("Y / C   Copy"),Faint);
  Btn(222,631,166,48,TEXT("X / V   Paste"),Faint);
  Btn(396,631,180,48,TEXT("L3 / P   My draft"),Faint);
  Btn(584,631,174,48,TEXT("View / Del   Clear"),Faint);
  Btn(766,631,226,48,TEXT("RT / T   Track missing"),Match.Missing?Gold:Dull);
 }else Label(TEXT("B / Esc     Cancel and continue editing"),48,646,16,Faint);
 Btn(1000,631,231,48,Confirm?TEXT("A / Enter   Confirm"):Code==Match.Code?TEXT("A / Enter   Load draft"):TEXT("A / Enter   Load what fits"),Confirm?Gold:Mint,true);
}
