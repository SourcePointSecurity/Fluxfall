#include "Summit.h"
#include "Field.h"
#include "Highcourt.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

void FSummit::List(const UFluxSave& P)
{
 Offers.Reset();Index=0;Pick=INDEX_NONE;
 bool Found[Arsenal::ModelCount]{};
 for(int Id:P.Owned)if(Id>=0&&Id<P.GunCount()){
  const int Family=P.Gun(Id).Model;
  if(Family>=0&&Family<Arsenal::ModelCount)Found[Family]=true;
 }
 const unsigned Seed=Driftbound::Mix(unsigned(P.CampaignSeed)^unsigned(SummitRules::Wins(P,Row))*0x25c4b763u);
 int Rank=-1;unsigned Tie=0;
 // Keep a stable catalogue order for paging. Suggest a missing model first,
 // then a missing gun. The player can always override the suggestion.
 for(int Id=0;Id<P.GunCount();++Id){
  if(!SummitRules::Available(P,Row,Id))continue;
  const int Pos=Offers.Add(Id);
  const int Model=P.Gun(Id).Model;
  const int Value=P.Owned.Contains(Id)?int(P.Roll(Id).Favorite):Model>=0&&Model<Arsenal::ModelCount&&Found[Model]?2:3;
  const unsigned Key=Driftbound::Mix(Seed^unsigned(Id));
  if(Value>Rank||(Value==Rank&&Key>Tie)){
   Rank=Value;Tie=Key;Pick=Id;Index=Pos;
  }
 }
}

void FSummit::Fence(AField& F,APlayerController& PC)
{
 F.Trek.Leave(F,PC);
 F.Trek.Repeat=0;F.Trek.RepeatTime=0;F.Trek.StickReady=F.Trek.Neutral=false;
 Repeat=0;Delay=0;Centered=Neutral=false;
}

void FSummit::Tell(const FString& S)
{
 Warn=2.6f;Help=S;
}

void FSummit::Browse(AField& F,APlayerController& PC,int Site)
{
 const auto& P=*F.P;
 Open=true;Warn=0;Pair.Review=false;
 Row=SummitRules::Valid(Site)?Site:FMath::Clamp(SummitRules::Chapters(P.Wave)-1,0,2);Risk=0;Rival=false;
 List(P);Fence(F,PC);
 FluxSound(F.GetWorld(),448);
}

int FSummit::Suggest(const UFluxSave& P,int Site)
{
 if(!SummitRules::Valid(Site))return INDEX_NONE;
 FSummit Temp;Temp.Row=Site;Temp.List(P);return Temp.Pick;
}

bool FSummit::Input(AField& F,APlayerController& PC,float Dt)
{
 if(!F.Trek.Mode(F))return false;
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 if(Active()&&F.Ready&&F.Dead&&!F.Menu&&F.Wait>0&&Back){
  Abandon(F);F.Sector();Fence(F,PC);return true;
 }
 if(!F.Trek.Choosing(F)||!SummitRules::Junction(*F.P))return false;
 const bool Switch=Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R);
 auto& P=*F.P;
 if(!Open){
  if(!Switch||Back||!F.Trek.Neutral)return false;
  Browse(F,PC,INDEX_NONE);
  return true;
 }
 Warn-=Dt;
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.IsInputKeyDown(EKeys::Enter)&&
   !Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)&&!Held(EKeys::Gamepad_FaceButton_Left,EKeys::R)&&
   !Held(EKeys::Gamepad_LeftThumbstick,EKeys::T);
  return true;
 }
 const bool TeamCard=Tap(EKeys::Gamepad_LeftThumbstick,EKeys::T);
 if(Back&&Pair.Review){
  Pair.Review=false;Warn=0;Fence(F,PC);FluxSound(F.GetWorld(),13);return true;
 }
 if(Back){
  Open=false;Fence(F,PC);
  FluxSound(F.GetWorld(),13);return true;
 }
 if(TeamCard){
  Pair.Review=!Pair.Review;Warn=0;Fence(F,PC);
  FluxSound(F.GetWorld(),Pair.Review?519:13);return true;
 }
 if(Pair.Review){
  if(Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter)){
   if(TandemRun::Book(P,Row,Risk,Pick,true)){
    P.HighcourtTicket=Highcourt::Summit(Row,Face())+1;
    F.Store();F.Sector();Fence(F,PC);FluxSound(F.GetWorld(),521);
   }else FluxSound(F.GetWorld(),13);
  }
  return true;
 }
 const float X=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 const float Y=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))<.35f)Centered=true;
 const int DX=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::D))-
              int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::A));
 const int DY=int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::W))-
              int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::S));
 const bool Horizontal=FMath::Abs(X)>=FMath::Abs(Y);
 const bool Tilt=Centered&&FMath::Max(FMath::Abs(X),FMath::Abs(Y))>.72f;
 if(DX||DY||Tilt){
  Centered=false;Repeat=0;Warn=0;
  if(DX||(!DY&&Horizontal)){
   Row=(Row+(DX?DX:X<0?-1:1)+3)%3;
   Risk=0;Rival=false;List(P);
  }else CycleFace(DY?DY:Y<0?-1:1);
  FluxSound(F.GetWorld(),13);return true;
 }
 const int HeldStep=int(Held(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Held(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 const bool Prev=Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q);
 const bool NextGun=Tap(EKeys::Gamepad_RightShoulder,EKeys::E);
 const bool Pin=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::F);
 if(Repeat!=HeldStep)Repeat=0;
 Delay-=Dt;
 if(Prev||NextGun||Pin||(Repeat&&Delay<=0)){
  Warn=0;
  const int N=Offers.Num(),Step=Pin?1:Prev?-1:NextGun?1:Repeat;
  bool Moved=false;
  for(int I=1;I<=N;++I){
   const int Pos=(Index+N+Step*I)%N;
   if(Pin&&(!P.Owned.Contains(Offers[Pos])||!P.Roll(Offers[Pos]).Favorite))continue;
   Pick=Offers[Pos];Index=Pos;Moved=true;break;
  }
  if(Pin&&!Moved)Tell(TEXT("No pinned weapons in this pool. Pin one in the armory."));
  if(Prev||NextGun||Pin){Repeat=Pin?0:HeldStep;Delay=.36f;FluxSound(F.GetWorld(),13);}
  else Delay=.075f;
  return true;
 }
 if(HeldStep)return true;
 if(Switch){
  if(SummitRules::Wear(P,Row)){
   F.Store();Warn=0;FluxSound(F.GetWorld(),449);
  }else Tell(TEXT("Win this district once to wear its crest."));
  return true;
 }
 if(Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter)){
  if(!TandemRun::Book(P,Row,Risk,Pick,false)){
   if(!SummitRules::Unlocked(P.Wave,Row))Tell(FString::Printf(TEXT("Finish chapter %d to enter. B / Esc returns to the route."),Row+1));
   else if(Risk>SummitRules::Rank(SummitRules::Wins(P,Row)))Tell(TEXT("Win here at a lower threat first. Down lowers threat."));
   else Tell(TEXT("No eligible target. Return and continue the route."));
   return true;
  }
  P.HighcourtTicket=Highcourt::Summit(Row,Face())+1;
  F.Store();F.Sector();Fence(F,PC);
  F.Message(TEXT("Optional seals   /   Stand in each for 0.8s"),450);
 }
 return true;
}
