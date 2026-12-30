#include "Fieldcraft.h"
#include "Field.h"
#include "Type.h"
#include "AudioFX.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

namespace FluxFieldcraft
{
 namespace DeskMap
 {
  using Cell=GunLegacy::FBox2;
  static constexpr Cell Accept{46,624,354,52},Off{412,624,224,52},Slow{648,624,325,52},Exit{985,624,249,52};
  static constexpr Cell Tab(int Id){return {46+400.f*Id,115,388,64};}
  static constexpr Cell Choice(int Id){return {182+254.f*(Id&1),221+76.f*(Id/2),240,60};}
  static int WordFor(const AField& F){return F.P->FieldStudy.Word(F.P->Bench.Loan);}
 }
 void FDesktop::Select(const AField& F,int Id)
 {
  const auto& P=*F.P;
  Page=School(Id)?Id:0;
  Owner=F.P.Get();
  Original=DeskMap::WordFor(F);
  Bits=P.FieldStudy.Bits(Page,P.Bench.Loan);
  Steady=P.FieldStudy.Steady;
  Node=Pick(Bits,0);
  Feedback=0;Message.Reset();
  Age=F.Clock;
 }
 bool FDesktop::Read(AField& F,APlayerController& PC)
 {
  if(!F.P||!F.Ready||!F.Menu||!F.Tree||F.Node<0||F.Node>=45||F.HeroPage||F.Chart||F.Dead||
    F.Clear||F.Proof.Console||F.TalentDesk.Active||F.PetDesk.Active||F.Technique.Board||F.Reel.Active){
   *this=FDesktop{};return false;
  }
  auto Tap=[&](FKey K){return PC.WasInputKeyJustPressed(K);};
  auto Held=[&](FKey K){return PC.IsInputKeyDown(K);};
  auto& P=*F.P;
  auto& S=P.FieldStudy;
  const auto& M=F.Pointer;
  const bool Mask=F.Rejoin.BlockPad;
  const bool Back=Tap(EKeys::Escape)||Tap(EKeys::Tab)||Tap(EKeys::I);
  const bool Cancel=Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Gamepad_Special_Right);
  if(!Open){
   const int Flick=Entry.Flick(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX),PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY),Mask||F.PadFeel.BlockLook);
   if(Back||Cancel||(!Tap(EKeys::L)&&Flick!=-2&&!GunLegacy::Badge.Click(M)))return false;
   Open=true;Center=false;Ready=false;NeutralPad=false;Entry={};Move={};
   Select(F,PageOf(DeskMap::WordFor(F)));
   FluxSound(F.GetWorld(),13);return true;
  }
  if(Owner.Get()!=&P||Original!=DeskMap::WordFor(F)||Steady!=S.Steady||S.Bits(Page,P.Bench.Loan)!=Bits){
   Select(F,PageOf(DeskMap::WordFor(F)));return true;
  }
  if(Mask)NeutralPad=false;
  else if(!NeutralPad&&!Held(EKeys::Gamepad_FaceButton_Bottom)&&!Held(EKeys::Gamepad_FaceButton_Left)&&
       !Held(EKeys::Gamepad_FaceButton_Top)&&!Held(EKeys::Gamepad_FaceButton_Right)&&
       !Held(EKeys::Gamepad_LeftShoulder)&&!Held(EKeys::Gamepad_RightShoulder)&&!Held(EKeys::Gamepad_Special_Right)&&
       !Held(EKeys::Gamepad_DPad_Left)&&!Held(EKeys::Gamepad_DPad_Right)&&!Held(EKeys::Gamepad_DPad_Up)&&!Held(EKeys::Gamepad_DPad_Down))NeutralPad=true;
  if(Back||(Cancel&&NeutralPad)||DeskMap::Exit.Click(M)){
   *this=FDesktop{};FluxSound(F.GetWorld(),13);return true;
  }
  if(!Ready){
   Ready=!Held(EKeys::Enter)&&!Held(EKeys::SpaceBar)&&!Held(EKeys::R)&&!Held(EKeys::T);
   return true;
  }
  auto Pad=[&](FKey K){return NeutralPad&&Tap(K);};
  const int Step=Move.Flick(F.PadFeel.MoveRaw.X,F.PadFeel.MoveRaw.Y,!NeutralPad);
  const int DX=int(Pad(EKeys::Gamepad_DPad_Right)||Tap(EKeys::Right)||Step==1)-int(Pad(EKeys::Gamepad_DPad_Left)||Tap(EKeys::Left)||Step==-1);
  const int DY=int(Pad(EKeys::Gamepad_DPad_Down)||Tap(EKeys::Down)||Step==-2)-int(Pad(EKeys::Gamepad_DPad_Up)||Tap(EKeys::Up)||Step==2);
  const int Turn=int(Pad(EKeys::Gamepad_RightShoulder)||Tap(EKeys::E))-int(Pad(EKeys::Gamepad_LeftShoulder)||Tap(EKeys::Q));
  int NextPage=(Page+Turn+Schools)%Schools;
  int To=2*((Node/2+DY+Depth)%Depth)+(DX?1-(Node&1):Node&1);
  for(int I=0;I<Schools;++I)if(DeskMap::Tab(I).Click(M))NextPage=I;
  for(int I=0;I<Nodes;++I)if(DeskMap::Choice(I).Click(M))To=I;
  if(Page!=NextPage||To!=Node){
   if(Page!=NextPage)Select(F,NextPage);
   else {Node=To;Age=F.Clock;Feedback=0;Message.Reset();}
   FluxSound(F.GetWorld(),13);return true;
  }
  const bool Apply=Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)||Pad(EKeys::Gamepad_FaceButton_Bottom)||DeskMap::Accept.Click(M);
  const bool Disable=Tap(EKeys::R)||Pad(EKeys::Gamepad_FaceButton_Left)||DeskMap::Off.Click(M);
  const bool Assist=Tap(EKeys::T)||Pad(EKeys::Gamepad_FaceButton_Top)||DeskMap::Slow.Click(M);
  if(int(Apply)+int(Disable)+int(Assist)!=1)return true;
  const int Earned=S.Marks(Page,P.Bench.Loan);
  const int Offer=Code(Page,Change(Bits,Node,Earned));
  Feedback=F.Clock+2.6f;
  if(P.ReadOnly())Message=TEXT("This profile is read only.");
  else if(Apply&&Tier(Earned)<=Node/2)Message=FString::Printf(TEXT("Earn %d more marks here."),Required[Node/2]-Earned);
  else if(Apply&&Offer==Original)Message=TEXT("Already equipped.");
  else if(Disable&&!Original)Message=TEXT("Already off.");
  else {
   if(Assist)S.Steady=!S.Steady;
   else if(!S.Choose(Disable?0:Offer,P.Bench.Loan))return true;
   Original=DeskMap::WordFor(F);
   Steady=S.Steady;Bits=S.Bits(Page,P.Bench.Loan);
   F.Store();
   Message=F.SaveFail?TEXT("Save failed. Session only."):F.Practice?TEXT("Practice kit changed."):
    Assist?(Steady?TEXT("Wide timing on."):TEXT("Standard timing on.")):
    Disable?TEXT("Original reload restored."):TEXT("Fieldcraft equipped.");
   FluxSound(F.GetWorld(),6);return true;
  }
  FluxSound(F.GetWorld(),13);return true;
 }
 namespace Paper
 {
  static const FLinearColor Ink(.004f,.009f,.018f),Backdrop(.008f,.019f,.036f),Panel(.016f,.041f,.066f),
   Fog(.46f,.65f,.75f),White(.91f,.96f,1),Line(.045f,.116f,.16f),Gold(1,.661f,.216f),
   Muted(.14f,.28f,.33f),Dark(.012f,.028f,.051f);
  static FLinearColor Hue(int I){
   return I==Gunnery?FLinearColor(.13f,.91f,.84f):I==Bladework?FLinearColor(1,.50f,.23f):FLinearColor(.68f,.51f,1);
  }
  struct FSheet
  {
   AFluxHUD& HUD;
   UCanvas& C;
   float S,X,Y;
   FSheet(AFluxHUD& H,UCanvas& Canvas):HUD(H),C(Canvas){
    S=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);X=(C.SizeX-1280*S)*.5f;Y=(C.SizeY-720*S)*.5f;
   }
   void Fill(float A,float B,float W,float H,FLinearColor Color)const{
    if(W>0&&H>0)HUD.DrawRect(Color,X+S*A,Y+S*B,S*W,S*H);
   }
   void Text(const FString& Body,float A,float B,float W,float Size,FLinearColor Color,bool Center=false)const{
    if(!Body.Len())return;
    const float Font=FMath::Min(Size,W/FMath::Max(1.f,.60f*Body.Len()));
    FluxText(&C,Body,X+(A+(Center?.5f*W:0.f))*S,Y+S*(B+.5f*(Size-Font)),Font*S,Color,Center);
   }
   void Pin(float A,float B,float R,FLinearColor Color)const{
    for(int I=-3;I<=3;++I){const float J=R*(4-FMath::Abs(I))*.25f;Fill(A-J,B+I*.25f*R,2*J,.25f*R+.3f,Color);}
   }
   void Action(const AField& F,GunLegacy::FBox2 Box,const FString& Caption,FLinearColor FG,FLinearColor BG)const{
    const bool Hot=Box.Hot(F.Pointer);
    Fill(Box.X,Box.Y,Box.W,Box.H,Hot?White:BG);
    Text(Caption,Box.X+9,Box.Y+(Box.H-24)*.5f,Box.W-18,19,Hot?Ink:FG,true);
   }
   void Pattern(const FPattern& Route,int Sector,float Clock,bool Still)const{
    // One dot equals a target. A lit dot sits inside the exact gameplay
    // footprint. The cast origin changes between the player and the hit.
    const int Wave=FMath::Min(Route.Count()-1,Sector);
    const float Time=Still?.95f:FMath::Clamp(Clock,0.f,1.f);
    const float Range=Route.Page==Bladework?180.f:668.f;
    const FLinearColor Bright=Hue(Route.Page),Low=FMath::Lerp(Panel,Bright,.17f);
    const float CM=Wave==2&&Route.Page==Gunnery&&Route.Alt(4)?.081f:Route.Page==Spellwork||Wave==2?.088f:.105f;
    const float CenterY=373,HitX=951,EyeX=HitX-Range*CM;
    const float Start=Route.OnUser(Wave)?EyeX:HitX;
    auto Active=[&](float A,float B){return Route.Hits(Wave,(A-Start)/CM,(B-CenterY)/CM,Range);};
    Fill(739,294,476,161,Ink);
    for(int I=0;I<25;++I)Fill(743+I*19,296,1,157,Dark);
    for(int I=0;I<9;++I)Fill(740,297+19*I,474,1,Dark);
    for(int I=0;I<39;++I){
     const float B=297+4*I;
     int From=0;
     for(int J=0;J<118;++J){
      const float A=743+4*J;
      const bool Hit=J<117&&Active(A,B);
      if(Hit&&!From)From=J+1;
      if(!Hit&&From){
       const float Left=743+4*(From-1);
       Fill(Left,B,A-Left,3.3f,Low);
       Fill(Left,B,2,4,Bright);Fill(A-2,B,2,4,Bright);
       From=0;
      }
     }
    }
    for(int I=0;I<10;++I){
     const float T=float(I)*.1f;
     Fill(FMath::Lerp(EyeX,HitX,T),CenterY-1,2,2,Fog);
    }
    constexpr int Handles[][2]={{-102,23},{-48,45},{-63,-54},{46,-30},{76,46},{35,2},{-2,-50},{102,8},{87,-55},{-7,43},{-44,-4}};
    for(auto& Spot:Handles){
     const float A=HitX+Spot[0],B=CenterY+Spot[1];
     const bool ActiveDot=Active(A,B)&&FMath::Abs(A-Start)<.5f+156*Time;
     Fill(A-4,B-4,8,8,ActiveDot?Gold:Muted);
     if(!ActiveDot)Fill(A-2,B-2,4,4,Ink);
     else if(!Still&&Time<.87f)Fill(A-4,B-9,8,1.6f,White);
    }
    Fill(EyeX-4,CenterY-4,8,8,Bright);Fill(EyeX+4,CenterY-1.5f,4,3,Bright);
    Pin(HitX,CenterY,7,Gold);Pin(HitX,CenterY,3,Ink);
    Text(TEXT("YOU"),746,306,76,15,Bright);
    Text(TEXT("HIT"),747,420,56,15,Gold);
    Text(FString::Printf(TEXT("%02d / %02d"),Wave+1,Route.Count()),1130,305,75,16,Fog,true);
    Text(FString::Printf(TEXT("%d MAX"),Route.Slots(Wave)),1118,421,85,14,White,true);
   }
  };
 }
 void FDesktop::Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const
 {
  if(!Open||!F.P||!School(Page)||!Valid(Node))return;
  using namespace Paper;
  const FSheet W(HUD,C);
  const auto& P=*F.P;
  const auto& S=P.FieldStudy;
  const bool Loan=P.Bench.Loan;
  const int Mark=S.Marks(Page,Loan),Level=Tier(Mark),Equipped=PageOf(Original),Spot=Node/2;
  const bool Locked=Spot>=Level,Used=Equipped==Page,Current=Used&&!Locked&&(Node&1)==Pick(Bits,Spot);
  const auto Main=Hue(Page);
  auto Title=[&](int I){return FString(ANSI_TO_TCHAR(Names[I]));};
  HUD.DrawRect(Ink,0,0,C.SizeX,C.SizeY);
  W.Fill(0,0,1280,720,Backdrop);
  W.Fill(46,38,5,56,Main);
  W.Text(TEXT("FIELDCRAFT"),65,34,377,43,White);
  W.Text(TEXT("A second reload tap prepares a follow-up."),67,81,480,17,Fog);
  W.Text(TEXT("LB  /  RB      Q  /  E       SWITCH TREE"),560,48,381,17,Fog);
  W.Text(Equipped<0?FString(TEXT("OFF   /   Regular reload")):FString(TEXT("ON   /   "))+Title(Equipped),951,44,278,23,Equipped<0?Fog:Hue(Equipped),true);
  W.Text(P.ReadOnly()?TEXT("Read only"):Loan?TEXT("All paths loaned"):F.Practice?TEXT("Practice only"):TEXT("Saved with this character"),951,75,278,15,Fog,true);
  for(int I=0;I<Schools;++I){
   auto D=DeskMap::Tab(I);
   const auto A=Hue(I);
   const bool Hot=D.Hot(F.Pointer);
   W.Fill(D.X,D.Y,D.W,D.H,I==Page?Panel:Dark);
   W.Fill(D.X,D.Y+D.H-3,D.W,3,Hot?White:I==Page?A:Line);
   W.Text(Title(I),D.X+17,D.Y+12,193,26,I==Page||Hot?White:Fog);
   const int XP=S.Marks(I,Loan);
   W.Text(XP==Cap?FString(TEXT("MASTERED")):FString::Printf(TEXT("%02d / %02d"),XP,Next(XP)),D.X+243,D.Y+19,129,18,I==Page?A:Fog,true);
   if(Equipped==I)W.Pin(D.X+223,D.Y+29,5,A);
  }
  W.Text(TEXT("MARKS"),48,193,101,15,Fog);
  W.Text(TEXT("ONE CHOICE PER ROW     /     D-PAD  OR  ARROWS"),182,192,475,16,Fog);
  for(int R=0;R<Depth;++R){
   const float Top=221+76.f*R;
   const bool Known=R<Level;
   if(R<Depth-1)W.Fill(57,Top+32,2,76,R+1<Level?Main:Line);
   W.Pin(58,Top+31,7,Known?Main:Line);
   if(!Known)W.Pin(58,Top+31,4,Ink);
   W.Text(FString::Printf(TEXT("%02d"),Required[R]),76,Top+5,72,17,Known?Main:Fog);
   W.Text(ANSI_TO_TCHAR(Row[R]),76,Top+30,102,18,Known?White:Fog);
   for(int Side=0;Side<2;++Side){
    const int Index=R*2+Side;
    const auto B=DeskMap::Choice(Index);
    const bool Fitted=Known&&Side==Pick(Bits,R),See=Node==Index,Hot=B.Hot(F.Pointer);
    W.Fill(B.X,B.Y,B.W,B.H,See?Main:Hot?White:Fitted?Panel:Dark);
    if(!See&&!Hot)W.Fill(B.X,B.Y,3,B.H,Fitted?Main:Line);
    W.Text(ANSI_TO_TCHAR(Choices[Page][Index].Title),B.X+13,B.Y+16,B.W-47,21,See||Hot?Ink:Known?White:Fog);
    if(Fitted)W.Pin(B.X+B.W-20,B.Y+28,6,Hot||See?Ink:Main);
    if(!Known)W.Text(TEXT("+"),B.X+B.W-30,B.Y+18,21,17,Hot||See?Ink:Fog,true);
   }
  }
  const int ShowRank=FMath::Max(Spot+1,Level);
  const FPattern Route{Page,Change(Bits,Node,Required[ShowRank-1]),ShowRank};
  const bool Still=F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25;
  const float Now=FMath::Max(0.f,float(F.Clock-Age));
  const int Wave=Spot==4?2:Spot==2?1:0;
  W.Fill(718,202,516,399,Panel);
  W.Text(ANSI_TO_TCHAR(Choices[Page][Node].Title),739,215,310,27,White);
  W.Text(Locked?FString::Printf(TEXT("AT %d MARKS"),Required[Spot]):Current?FString(TEXT("EQUIPPED")):FString(TEXT("PREVIEW")),1049,222,165,17,Locked?Gold:Main,true);
  W.Text(ANSI_TO_TCHAR(Choices[Page][Node].Rule),739,256,471,18,Fog);
  W.Pattern(Route,Wave,FMath::Fmod(Now,1.7f),Still);
  W.Text(FString::Printf(TEXT("%s in 6s"),ANSI_TO_TCHAR(Payoff[Page])),739,466,478,21,White);
  W.Text(TEXT("Tap X / R again in the band during reload."),739,501,478,17,Fog);
  W.Text(TEXT("Hit for 1 mark, 2 at center. Recover in 9s."),739,529,478,17,Fog);
  W.Text(F.Clock<Feedback?Message:Locked?FString::Printf(TEXT("%d marks left in %s"),Required[Spot]-Mark,*Title(Page)):
    Loan?FString(TEXT("Range loan. No marks earned.")):FString(TEXT("Miss the band? Reload normally.")),739,564,478,18,Gold);
  W.Action(F,DeskMap::Accept,Locked?FString(TEXT("Locked   /   Preview only")):Current?FString(TEXT("Currently equipped")):FString(TEXT("A  /  ENTER     Equip")),Ink,Locked?Fog:Main);
  W.Action(F,DeskMap::Off,TEXT("X  /  R     Off"),White,Panel);
  W.Action(F,DeskMap::Slow,Steady?TEXT("Y  /  T     Wide timing"):TEXT("Y  /  T     Standard timing"),Gold,Panel);
  W.Action(F,DeskMap::Exit,TEXT("B  /  TAB     Back"),White,Panel);
 }
 void FTraining::Hud(AFluxHUD& HUD,const AField& F,UCanvas& C)const
 {
  if(!Bound(F)||!Allowed(F)||F.Proof.Console)return;
  using namespace Paper;
  if(Timer.Stage==Rest&&Flash<=0&&!(Timer.RestLeft>0&&F.Reload>0))return;
  const FSheet W(HUD,C);
  const int Page=PageOf(Word);
  if(!School(Page))return;
  const auto A=Hue(Page);
  constexpr float X=506,Y=437,Width=268;
  const bool Progress=Timer.Stage==Loading||Timer.Stage==Tuned;
  FLinearColor Card=Ink;Card.A=.86f;
  W.Fill(X-4,Y,Width+8,Progress?44:29,Card);
  if(Progress){
   const auto Band=Timer.Band;
   W.Fill(X,Y+28,Width,10,Line);
   W.Fill(X+Width*Band.Lo,Y+28,Width*(Band.Hi-Band.Lo),10,A);
   W.Fill(X+Width*.48f,Y+28,Width*.12f,10,Gold);
   const float Step=FMath::Clamp(1.f-F.Reload/FMath::Max(.001f,F.P->ReloadTime()),0.f,1.f);
   W.Fill(X+Step*Width-2,Y+25,4,16,White);
  }
  FString Hint=Timer.Stage==Loading?FString(TEXT("X  /  R    Tap again in color")):Timer.Stage==Tuned?
    FString(Timer.Score==2?TEXT("Center   /   2 marks ready"):TEXT("Follow-up ready")):Timer.Stage==Primed?
    FString::Printf(TEXT("%s   %.1f"),ANSI_TO_TCHAR(Payoff[Page]),Timer.Life):
    Flash>0?Notice:FString::Printf(TEXT("Fieldcraft   %.1fs"),Timer.RestLeft);
  W.Text(Hint,X,Y+4,Width,16,Timer.Score==2?Gold:Timer.Stage==Primed?A:White,true);
 }
}
