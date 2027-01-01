#include "OperatorWall.h"
#include "Field.h"
#include "AudioFX.h"
#include "AcousticBank.h"
#include "UObject/StrongObjectPtr.h"
#include "Hero.h"
#include "OperatorReels.h"
#include "Type.h"
#include "Engine/Texture2D.h"
#include "Engine/Canvas.h"
#include "ImageUtils.h"
#include "GameFramework/PlayerController.h"

namespace
{
 UTexture2D* RosterPortraits(){
  // One atlas instead of evicting the regular crew panel's four-face cache.
  static TStrongObjectPtr<UTexture2D> Sheet;
  static bool Attempted=false;
  if(!Attempted){
   Attempted=true;
   Sheet.Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Portraits/CrewWall.png")));
   if(Sheet.IsValid()&&(Sheet->GetSizeX()!=1920||Sheet->GetSizeY()!=1320))Sheet.Reset();
  }
  return Sheet.Get();
 }
}
bool FOperatorWall::ArtReady(){return RosterPortraits()!=nullptr;}

bool FOperatorWall::Input(AField& F,APlayerController& PC,bool Accept)
{
 auto Key=[&](FKey K){return PC.WasInputKeyJustPressed(K)&&!F.Quick.Blocked(K);};
 const bool Blocked=F.Rejoin.BlockPad;
 auto Pad=[&](FKey K){return !Blocked&&Key(K);};
 auto Hit=[&](OperatorCards::FZone Z){return F.Pointer.Hit(Z.X,Z.Y,Z.W,Z.H);};
 const bool LB=Pad(EKeys::Gamepad_LeftShoulder),RB=Pad(EKeys::Gamepad_RightShoulder);
 const bool Chord=(LB&&(RB||PC.IsInputKeyDown(EKeys::Gamepad_RightShoulder)))||
  (RB&&PC.IsInputKeyDown(EKeys::Gamepad_LeftShoulder));
 const bool Toggle=Chord||Key(EKeys::V);
 auto& Deck=F.Deck;
 if(!Open){
  // Keep single-shoulder browsing instant. If a chord spans two input
  // samples, restore the original selection, talent and camera first.
  if(!Toggle&&!Hit(Tab)){
   if(LB||RB){
    FirstPress=F.Clock;BeforeStep=Deck.Selected;
    PriorNode=Deck.Study.Node;PriorZoom=Deck.Study.Zoom;
   }
   return false;
  }
  if(!Crew::Valid(Deck.Selected))return false;
  if(Chord&&LB!=RB&&F.Clock-FirstPress<=.24f&&Crew::Valid(BeforeStep)){
   Deck.Selected=BeforeStep;Deck.Study.SetPilot(BeforeStep);
   Deck.Study.Node=PriorNode;Deck.Study.Zoom=PriorZoom;
  }
  FirstPress=-1;BeforeStep=INDEX_NONE;
  Open=true;Focus=Deck.Selected;
  Movie={};Horizontal={};Vertical={};
  Deck.Study.Dragging=false;Deck.Study.Trigger={};Deck.Study.Flick={};
  F.Quick.Fence(F,PC);FluxSound(F.GetWorld(),13);
  return true;
 }
 const bool Leave=Toggle||Pad(EKeys::Gamepad_FaceButton_Right)||Key(EKeys::Escape)||Key(EKeys::RightMouseButton)||Hit(Back);
 if(Leave||Accept||Hit(Apply)){
  if(!Leave&&Crew::Valid(Focus)&&Deck.Selected!=Focus){
   Deck.Selected=Focus;Deck.Study.SetPilot(Focus);
   Deck.Velocity=Deck.Yaw=Deck.Hold=0;
  }
  Deck.BrowseArmed=false;Deck.BrowseDirection=0;Deck.BrowseRepeat=0;
  Deck.Study.Trigger={};Deck.Study.Flick={};
  *this={};
  F.PadFeel.Exit(F,PC);F.Quick.Fence(F,PC);F.BlockTrigger=true;
  FluxSound(F.GetWorld(),Leave?FluxAcoustic::Navigation:13);
  return true;
 }
 const int Before=Focus;
 const float X=float(F.PadFeel.MoveRaw.X),Y=float(F.PadFeel.MoveRaw.Y);
 const bool Hold=Blocked||F.PadFeel.BlockMove;
 const bool Side=FMath::Abs(X)>FMath::Abs(Y);
 const bool Rest=FMath::Max(FMath::Abs(X),FMath::Abs(Y))<.36f;
 const int FlickX=Horizontal.Move(Side?-X:0.f,F.Clock,Hold||(!Rest&&!Horizontal.Armed));
 const int FlickY=Vertical.Move(Side?0.f:Y,F.Clock,Hold||(!Rest&&!Vertical.Armed));
 const int Across=int(Pad(EKeys::Gamepad_DPad_Right)||Key(EKeys::Right)||Key(EKeys::D))-
   int(Pad(EKeys::Gamepad_DPad_Left)||Key(EKeys::Left)||Key(EKeys::A));
 const int Along=int(Pad(EKeys::Gamepad_DPad_Down)||Key(EKeys::Down)||Key(EKeys::S)||Key(EKeys::MouseScrollDown))-
   int(Pad(EKeys::Gamepad_DPad_Up)||Key(EKeys::Up)||Key(EKeys::W)||Key(EKeys::MouseScrollUp));
 const int Jump=int(RB||Key(EKeys::E))-int(LB||Key(EKeys::Q));
 if(Pad(EKeys::Gamepad_FaceButton_Top)||Key(EKeys::Home)||Hit(Reset))Focus=Deck.Selected;
 else if(Jump)Focus=Step(Focus,0,2*Jump);
 else if(Across||Along)Focus=Step(Focus,Across,Along);
 else Focus=Step(Focus,FlickX,FlickY);
 if(F.Pointer.Pressed)for(int I=0;I<Crew::Count;++I)if(Hit(Cell(I))){Focus=I;break;}
 if(Focus!=Before)FluxSound(F.GetWorld(),FluxAcoustic::Navigation);
 const bool Watch=Movie.Fire(PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis),
   PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger)||Pad(EKeys::Gamepad_LeftTrigger),
   Blocked||F.PadFeel.BlockLeft);
 if(Watch||Key(EKeys::J)||Hit(Clip)){
  Movie={};Horizontal={};Vertical={};
  F.Reel.Open(F,FReel::Hero(Focus),FString::Printf(TEXT("%s    /    %s"),Crew::Name(Focus),Crew::Power(Focus)),
   FString(TEXT("D-pad down or Z. "))+OperatorCards::Tip(Focus));
 }
 return true;
}

void FOperatorWall::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Ink(.004f,.010f,.019f),Panel(.010f,.026f,.042f),Grid(.026f,.059f,.087f),
  Soft(.51f,.68f,.80f),White(.96f,.985f,1),Ice(.17f,.94f,.84f),Gold(1,.64f,.18f),Tint=Crew::Color(Focus);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor C){
  HUD.DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);
 };
 auto Text=[&](const FString& Str,float X,float Y,float Size,FLinearColor C,bool Center=false){
  FluxText(&Canvas,Str,X0+X*U,Y0+Y*U,Size*U,C,Center);
 };
 auto Hot=[&](OperatorCards::FZone R){
  return F.Pointer.Cursor&&F.Pointer.Over(R.X,R.Y,R.W,R.H);
 };
 auto Action=[&](OperatorCards::FZone R,const FString& Str,FLinearColor C,FLinearColor Font){
  const bool Hover=Hot(R);
  Box(R.X,R.Y,R.W,R.H,Hover?White:C);
  Text(Str,R.Center(),R.Y+(R.H-21)*.5f,19,Hover?Ink:Font,true);
 };
 HUD.DrawRect(Ink,0,0,Canvas.SizeX,Canvas.SizeY);
 Box(0,0,1280,3,Ice);
 Text(TEXT("OPERATOR ROSTER"),31,20,29,White);
 Text(FString::Printf(TEXT("PREVIEW    /    %02d OF %02d"),Focus+1,Crew::Count),341,26,18,Gold);
 Text(TEXT("D-pad / LS   Move         LB / RB   Skip two rows"),788,26,17,Soft);
 Box(31,60,1215,1,Grid);
 Box(23,76,296,552,Panel);
 Box(23,76,4,82,Tint);
 Text(Crew::Name(Focus),36,84,35,Tint);
 Text(OperatorCards::Role(Focus),36,130,21,White);
 Box(Clip.X-2,Clip.Y-2,Clip.W+4,Clip.H+4,Hot(Clip)?White:Grid);
 if(!F.Reel.Draw(HUD,Canvas,F,FReel::Hero(Focus),X0+Clip.X*U,Y0+Clip.Y*U,Clip.W*U)){
  if(auto* Pic=Crew::Picture(Focus))
   HUD.DrawTexture(Pic,X0+Clip.X*U,Y0+Clip.Y*U,Clip.W*U,153*U,0,.09f,1,.55f);
 }
 Box(Clip.X,Clip.Y+153,Clip.W,37,Hot(Clip)?White:Grid);
 Text(TEXT("LT / J    Watch power"),Clip.Center(),Clip.Y+161,18,Hot(Clip)?Ink:White,true);
 Text(Crew::Power(Focus),35,385,24,Tint);
 const float CD=Crew::Preview(*F.P,Focus).Cooldown;
 Text(FString::Printf(TEXT("Down / Z     %.1fs cooldown"),CD),35,419,17,Soft);
 TArray<FString> Words;
 OperatorCards::Tip(Focus).ParseIntoArrayWS(Words);
 FString Line;
 float Pen=457;
 for(const auto& Word:Words){
  const FString Next=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
  if(!Line.IsEmpty()&&FluxTextWidth(Next,18)>270){
   Text(Line,35,Pen,18,White);Pen+=23;Line=Word;
  }else Line=Next;
 }
 if(!Line.IsEmpty())Text(Line,35,Pen,18,White);
 Action(Reset,FString::Printf(TEXT("Y / HOME    %s"),Crew::Name(F.Deck.Selected)),Grid,Ice);
 auto* Atlas=RosterPortraits();
 for(int I=0;I<Crew::Count;++I){
  const auto R=Cell(I);
  const bool Active=I==Focus,Current=I==F.Deck.Selected,Hover=Hot(R);
  const FLinearColor Edge=Active?Gold:Hover?White:Current?Ice:Grid;
  Box(R.X,R.Y,R.W,R.H,Edge);
  Box(R.X+2,R.Y+2,R.W-4,R.H-4,Panel);
  if(Atlas){
   const float SX=(192.f*(I%Columns)+2)/1920.f,SY=(220.f*(I/Columns)+9)/1320.f;
   HUD.DrawTexture(Atlas,X0+(R.X+3)*U,Y0+(R.Y+3)*U,(R.W-6)*U,60*U,SX,SY,188.f/1920,143.f/1320);
  }
  if(Active||Hover||Current)Box(R.X,R.Y+62,R.W,25,Edge);
  Text(Crew::Name(I),R.Center(),R.Y+65,16,Active||Hover||Current?Ink:White,true);
  if(Current){
   Box(R.X+3,R.Y+3,16,16,Ice);
   HUD.DrawLine(X0+(R.X+6)*U,Y0+(R.Y+10)*U,X0+(R.X+10)*U,Y0+(R.Y+14)*U,Ink,2*U);
   HUD.DrawLine(X0+(R.X+10)*U,Y0+(R.Y+14)*U,X0+(R.X+16)*U,Y0+(R.Y+7)*U,Ink,2*U);
  }
 }
 Box(31,641,1215,1,Grid);
 Text(TEXT("Choose an operator to inspect their gear and skills before deploying."),30,663,18,Soft);
 Action(Back,TEXT("B / ESC    Back"),Grid,White);
 Action(Apply,FString::Printf(TEXT("A / ENTER    Choose %s"),Crew::Name(Focus)),Gold,Ink);
}
