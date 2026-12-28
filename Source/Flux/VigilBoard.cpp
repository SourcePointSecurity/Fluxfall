#include "Vigil.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

void FVigil::Fence(AField& F,APlayerController& PC)
{
 F.Trek.Leave(F,PC);
 F.Trek.Repeat=0;F.Trek.RepeatTime=0;
 F.Trek.StickReady=F.Trek.Neutral=false;
 Neutral=Center=false;
}

void FVigil::Browse(AField& F,APlayerController& PC)
{
 Open=true;Threat=Tier;Aid=Booster;Warning=false;
 Fence(F,PC);FluxSound(F.GetWorld(),493);
}

bool FVigil::Input(AField& F,APlayerController& PC)
{
 if(!F.Trek.Mode(F)||F.Summit.Open||F.Dungeon.Open||F.Zenith.Open)return false;
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 const bool Toggle=Tap(EKeys::Gamepad_LeftThumbstick,EKeys::C);
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 if(Active&&F.Ready&&F.Dead&&F.Wait>0&&!F.Menu&&Toggle){
  // Lose only the optional score. The committed route and reward stay signed.
  ZenithRun::Off(F.P->VigilRecord);
  F.Store();F.Sector();Fence(F,PC);
  F.Message(TEXT("Standard route   /   Same checkpoint and prize"),494);return true;
 }
 if(!F.Trek.Choosing(F)||!SummitRules::Junction(*F.P))return false;
 if(!Open){
  if(!Toggle||!F.Trek.Neutral||Back)return false;
  Browse(F,PC);
  return true;
 }
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_LeftThumbstick,EKeys::C)&&!Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)&&
   !Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.IsInputKeyDown(EKeys::Enter);
  return true;
 }
 if(Back||Toggle){
  Open=false;Fence(F,PC);FluxSound(F.GetWorld(),13);return true;
 }
 const float X=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 const float Y=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 const float Span=FMath::Max(FMath::Abs(X),FMath::Abs(Y));
 if(Span<.35f)Center=true;
 const bool Horizontal=FMath::Abs(X)>=FMath::Abs(Y);
 const int DX=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::D))-
              int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::A));
 const int DY=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::S))-
              int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::W));
 if(DX||DY||(Center&&Span>.72f)){
  Center=Warning=false;
  if(DX||(!DY&&Horizontal))Threat=(Threat+3+(DX?DX:X<0?-1:1))%3;
  else if(Threat)Aid=(Aid+3+(DY?DY:Y<0?1:-1))%3;
  FluxSound(F.GetWorld(),13);return true;
 }
 if(Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter)){
  if(!ZenithRun::Unlocked(F.P->VigilRecord.Wins,Driftbound::Hall(F.P->Wave),Threat)){
   Warning=true;FluxSound(F.GetWorld(),487);return true;
  }
  Tier=Threat;Booster=Aid;
  Open=false;Fence(F,PC);FluxSound(F.GetWorld(),494);
 }
 return true;
}
