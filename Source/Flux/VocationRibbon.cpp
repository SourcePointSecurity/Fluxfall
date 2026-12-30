#include "VocationCast.h"
#include "VocationEchoes.h"
#include "ControlHints.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

void FPathCombat::Draw(AFluxHUD& H,const AField& F,UCanvas& Canvas)const
{
 if(!F.Calling.Valid(F)||!FluxClasses::Valid(Id)||F.P->Calling()!=Id)return;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float Middle=Canvas.SizeX/(2.f*U),Floor=Canvas.SizeY/U;
 const bool Help=Grip.Open();
 const bool Echo=EchoTime>0&&EchoSlot>=0&&EchoSlot<3&&Slots[EchoSlot].Plan.FocusN>=0;
 const bool Feedback=(Notice>0&&Recent>=0)||Echo;
 const bool Compact=F.OutputCab.Applied.Compact!=0;
 const FLinearColor Base(.003f,.01f,.022f,.94f),Line(.07f,.113f,.166f),Soft(.58f,.73f,.82f),
  White(.94f,.99f,1),Gold(1,.67f,.26f),Mint(.12f,.95f,.8f);
 auto Box=[&](float X,float Y,float W,float Height,FLinearColor C){H.DrawRect(C,X*U,Y*U,W*U,Height*U);};
 auto Text=[&](FString S,float X,float Y,float Size,FLinearColor C,bool Center=false){
  FluxText(&Canvas,S,X*U,Y*U,Size*U,C,Center);
 };
 auto Icon=[&](int N,float X,float Y,float Size){
  auto* Sheet=F.Classes.Glyphs.Get();
  if(Sheet)H.DrawTexture(Sheet,X*U,Y*U,Size*U,Size*U,(N%18)/18.f,(N/18)/16.f,1/18.f,1/16.f);
 };
 auto Name=[](const char* S){return FString(ANSI_TO_TCHAR(S));};
 // A spell combo and a recent unlock can occupy both rows at once. Keep
 // the branch clocks on screen even during the most crowded combination.
 const auto& Song=F.Magic.Canticle;
 const auto& Clock=Song.Clock;
 const bool Canticle=F.Bind<=0&&F.Turbo<=0&&
  ((Clock.Open()&&(Clock.Ready||F.HeroCD<Clock.Left))||Song.Banner>0);
 const bool SpellNote=F.SpellNoteTime>0||F.Insignia.Flash>0||F.Insignia.Prime.Live(F.Age);
 const bool Receipt=!Compact&&!F.Proof.Active&&F.Aim<=.55f&&
  (F.BenchFX.Visible>0||F.Blades.DropTime>0);
 const bool CenterBusy=F.Magic.SunSeconds()>0||F.Blades.ActionTime>0;
 const auto Area=ControlHints::Place(Floor,Canticle,SpellNote,Receipt,CenterBusy);
 const float Y=Area.Base;
 if(Help&&Area.Inline){
  // The player is holding the path bank. Keep each input, ability, focus,
  // cooldown and return action together in its original left-to-right order.
  Box(Middle-292,Y-34,584,34,Base);
  for(int I=0;I<3;++I){
   const auto& S=Slots[I];if(!S.Plan.Valid())continue;
   const float X=Middle-286+I*192;
   const bool Open=S.Plan.CanCast(Loan);
   const auto Accent=Open?S.Alert>0?Gold:S.Color:Soft;
   const auto Key=I==0?TEXT("LB / 4"):I==1?TEXT("X / 5"):TEXT("RB / 6");
   const FString Status=!Open?FString(TEXT("Lock")):S.CanReturn()?FString(TEXT("Recall")):
    S.Armed()?FString(TEXT("Cast x2")):S.Up?FString(TEXT("Live")):S.CD>0?FString::Printf(TEXT("%.1fs"),S.CD):FString(TEXT("Ready"));
   const FString Focus=S.Armed()?Name(FluxEncore::Skill(Id,I,S.Extra).Name):S.Plan.FocusN>=0?Name(FluxArts::FocusName(Id,S.Plan.FocusN)):
    !Open?Name(FluxTalents::Node(Id,I).Name):FString(TEXT("Range loan"));
   if(I)Box(X-5,Y-32,1,28,Line);
   Text(Key,X,Y-34,15,White);
   Text(Name(S.Art().Label),X+49,Y-34,15,Open?White:Soft);
   Text(Status,X,Y-19,14,Accent);
   Text(Focus,X+49,Y-19,14,Accent);
   Box(X,Y-3,181,2,Line);
   if(Open)Box(X,Y-3,181*(S.Up?1-S.Progress():1-S.CD/S.Period),2,Accent);
  }
  return;
 }
 if(Help){
  Box(Middle-292,Y-126,584,126,Base);
  Text(TEXT("HOLD Y     /     CAST A PATH"),Middle,Y-120,16,Mint,true);
  for(int I=0;I<3;++I){
   const auto& S=Slots[I];if(!S.Plan.Valid())continue;
   const float X=Middle-285+I*192;
   const bool Open=S.Plan.CanCast(Loan);
   const FLinearColor Accent=Open?S.Alert>0?Gold:S.Color:Soft;
   const bool Return=S.CanReturn();
   if(I)Box(X-5,Y-99,1,88,Line);
   Icon(S.Plan.Icon,X+14,Y-99,42);
   Text(FString::Printf(TEXT("%s   /   %d"),I==0?TEXT("LB"):I==1?TEXT("X"):TEXT("RB"),4+I),X+65,Y-100,19,White);
   auto Status=!Open?FString(TEXT("Learn root")):Return?FString(TEXT("Recall")):S.Armed()?FString(TEXT("Cast again")):S.CD>0?
    FString::Printf(TEXT("%.1fs"),S.CD):FString(TEXT("Ready"));
   Text(Status,X+65,Y-77,15,Accent);
   Text(Name(S.Art().Label),X+91,Y-57,17,Open?White:Soft,true);
   Text(S.Armed()?Name(FluxEncore::Skill(Id,I,S.Extra).Name):S.Plan.FocusN>=0?Name(FluxArts::FocusName(Id,S.Plan.FocusN)):
    !Open?Name(FluxTalents::Node(Id,I).Name):FString(TEXT("Range loan")),X+91,Y-35,15,Accent,true);
   Box(X+12,Y-12,159,3,Line);Box(X+12,Y-12,159*(1-S.CD/S.Period),3,Accent);
  }
  return;
 }
 const bool Any=Active()||Slots[0].CD>0||Slots[1].CD>0||Slots[2].CD>0;
 if(!Feedback&&!Any&&Compact)return;
 // The idle reminder yields to early melee coaching and live lessons.
 // An open bank, running power or cooldown always keeps its own readout.
 if(!Any&&!Feedback){
  if(!Area.Inline&&!F.SpellAim&&!F.Firing&&F.Aim<.2f&&F.Evade<=0&&F.PowerTime<=0&&
    ControlHints::For(F,F.Lighthouse.Book.Showing!=BeaconGuide::Tip::None).Paths){
   Box(Middle-119,Y-24,238,22,Base);
   Text(TEXT("Hold Y     Path powers     4  5  6"),Middle,Y-22,14,Soft,true);
  }
  return;
 }
 if(Feedback){
  const bool Follow=Echo&&(Notice<=0||Tip.IsEmpty());
  const auto& S=Slots[Follow?EchoSlot:Recent];
  const float Width=Area.Inline?226:338;
  const float Left=Middle-(Area.Inline?292.f:Width*.5f);
  const float Top=Y-(Area.Inline?31.f:65.f);
  const float Size=Area.Inline?24:30;
  Box(Left,Top,Width,Area.Inline?30:34,Base);
  if(Follow&&F.Classes.Actions.IsValid()){
   const int N=int(S.Plan.Focus.Action);
   H.DrawTexture(F.Classes.Actions.Get(),(Left+5)*U,(Top+2)*U,Size*U,Size*U,(N%6)/6.f,(N/6)/5.f,1/6.f,.2f);
  }else Icon(S.Plan.Icon,Left+5,Top+2,Size);
  const FString Caption=S.Armed()&&Tip.IsEmpty()?
   FString::Printf(TEXT("%s  /  %s"),S.CanReturn()?TEXT("Recall"):TEXT("Again"),ANSI_TO_TCHAR(FluxEncore::Skill(Id,S.Plan.Col,S.Extra).Name)):Follow?Name(FluxArts::FocusName(Id,S.Plan.FocusN)):!Tip.IsEmpty()?Tip:Name(S.Art().Name);
  Text(Caption,Left+Width*.5f+12,Top+(Area.Inline?5:7),Area.Inline&&Caption.Len()>22?14:16,
   Follow?Mint:Tip.IsEmpty()?White:Gold,true);
 }
 for(int I=0;I<3;++I){
  const auto& S=Slots[I];if(!S.Plan.Valid())continue;
  const float X=Middle-(Area.Inline&&Feedback?60:176)+119*I;
  const bool Open=S.Plan.CanCast(Loan);
  const auto A=S.Alert>0?Gold:S.Up?S.Color:S.CD>0||!Open?Soft:Mint;
  Box(X,Y-31,114,30,Base);
  Icon(S.Plan.Icon,X+2,Y-30,26);
  Text(I==0?TEXT("LB"):I==1?TEXT("X"):TEXT("RB"),X+31,Y-26,15,White);
  const bool Return=S.CanReturn();
  const FString Value=!Open?FString(TEXT("Lock")):Return?FString(TEXT("Back")):S.Armed()?FString(TEXT("Again")):S.Up?FString(TEXT("Live")):
    S.CD>0?FString::Printf(TEXT("%.1fs"),S.CD):FString(TEXT("Ready"));
  Text(Value,X+81,Y-26,14,A,true);
  Box(X,Y-4,114,3,Line);
  if(Open)Box(X,Y-4,114*(S.Up?1-S.Progress():1-S.CD/S.Period),3,A);
 }
}
