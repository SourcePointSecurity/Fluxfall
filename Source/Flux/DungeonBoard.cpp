#include "DungeonTrail.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

void FDungeonTrail::Fence(AField& F,APlayerController& PC)
{
 F.Trek.Leave(F,PC);
 F.Trek.Repeat=0;F.Trek.RepeatTime=0;
 F.Trek.StickReady=F.Trek.Neutral=false;
 Neutral=Centered=false;Sight=false;
}

void FDungeonTrail::Tell(const FString& Line)
{
 Notice=Line;Warning=3.5f;
}

void FDungeonTrail::Browse(AField& F,APlayerController& PC,int Site)
{
 const auto& P=*F.P;
 Open=true;Honours=false;
 Row=Site;
 if(!AuroraRoute::Valid(Site)){
  Row=0;
  for(int Z=0;Z<3;++Z){
   if(Checkpoint(P,Z)){Row=Z;break;}
   if(Wins(P,Row)>0&&Available(P,Z)&&Wins(P,Z)==0)Row=Z;
  }
 }
 const auto* At=Checkpoint(P,Row);
 Risk=At?At->Grade:0;
 Confirm=-1;Warning=0;
 Fence(F,PC);
 FluxSound(F.GetWorld(),484);
}

bool FDungeonTrail::Input(AField& F,APlayerController& PC,float Dt)
{
 if(!F.Trek.Mode(F)||F.Summit.Open||F.Summit.Active())return false;
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 if(Active()){
  if(F.Menu){Sight=false;Hold.Cancel();Exit.Time=0;return false;}
  if(F.Ready&&F.Dead&&F.Wait>0&&Back){
   Pause(F);F.Sector();Fence(F,PC);
   return true;
  }
  return false;
 }
 if(!F.Trek.Choosing(F)||!SummitRules::Junction(*F.P))return false;
 auto& P=*F.P;
 const bool MenuKey=Tap(EKeys::Gamepad_Special_Left,EKeys::V);
 if(!Open){
  if(!F.Trek.Neutral||!MenuKey||Back)return false;
  Browse(F,PC,INDEX_NONE);return true;
 }
 Warning-=Dt;
 if(Warning<=0)Confirm=-1;
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.IsInputKeyDown(EKeys::Enter)&&
    !Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)&&!Held(EKeys::Gamepad_Special_Left,EKeys::V)&&
    !Held(EKeys::Gamepad_FaceButton_Left,EKeys::R);
  return true;
 }
 if(Back||MenuKey){
  if(Confirm>=0){Confirm=-1;Warning=0;return true;}
  if(Honours){Honours=false;return true;}
  Open=false;Fence(F,PC);
  FluxSound(F.GetWorld(),13);return true;
 }
 const float X=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 const float Y=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 const float Extent=FMath::Max(FMath::Abs(X),FMath::Abs(Y));
 if(Extent<.35f)Centered=true;
 const bool Tilt=Centered&&Extent>.72f;
 const bool Side=FMath::Abs(X)>=FMath::Abs(Y);
 const int DX=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::D))-
              int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::A));
 const int DY=int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::W))-
              int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::S));
 const auto* At=Checkpoint(P,Row);
 if(DX||DY||Tilt){
  Centered=false;Warning=0;Confirm=-1;
  if(DX||(!DY&&Side)){
   Row=(Row+3+(DX?DX:X<0?-1:1))%3;
   At=Checkpoint(P,Row);
   Risk=At?At->Grade:0;
  }else if(Honours){
   return true;
  }else if(At){
   Tell(At->Grade?TEXT("Veteran checkpoint. Press X / R twice to step down here."):
    TEXT("Finish this run before changing difficulty."));
  }else if(!Wins(P,Row)){
   Tell(TEXT("Clear this dungeon once to unlock Veteran."));
  }else Risk=1-Risk;
  FluxSound(F.GetWorld(),13);return true;
 }
 if(Tap(EKeys::Gamepad_FaceButton_Top,EKeys::F)){
  Honours=!Honours;Warning=0;Confirm=-1;
  FluxSound(F.GetWorld(),13);return true;
 }
 if(Honours)return true;
 if(Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R)&&At&&At->Grade){
  if(Confirm!=Row){
   Confirm=Row;
   Tell(TEXT("Press X / R again to switch to Standard. Keep this room and your caches."));
   return true;
  }
  if(Reroute(P,Row)){
   Risk=0;Confirm=-1;F.Store();FluxSound(F.GetWorld(),485);
   Tell(TEXT("Switched to Standard. You can still earn the second trait with all three caches."));
  }
  return true;
 }
 if(Confirm>=0)return true;
 if(!Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.WasInputKeyJustPressed(EKeys::Enter))return true;
 FVisit Request;
 if(!Book(P,Row,Risk,Request)){
  if(!Available(P,Row))Tell(FString::Printf(TEXT("Finish the previous dungeon or reach sector %d in Expedition."),1+Row*4));
  else Tell(TEXT("Unable to book this route. Return to the junction."));
  FluxSound(F.GetWorld(),487);
  return true;
 }
 NextZone=Request.Zone;
 F.Store();F.Sector();Fence(F,PC);
 if(Active())F.Message(Aim(F),484+Visit.Zone);
 return true;
}
