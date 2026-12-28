#include "Redoubt.h"
#include "Misc/CommandLine.h"
#include "Field.h"
#include "WatchPlan.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"

bool FRedoubt::Valid(const AField& F)const
{
 return F.P&&F.Trek.Mode(F)&&!F.Story&&!F.Proof.Leaving&&!F.Proof.Exercise.Isolated(F)&&
    RedoubtBank::AtDesk(*F.P)&&!F.Passage.Active()&&!F.Summit.Active()&&!F.Dungeon.Active()&&
    !F.Lantern.Active()&&!F.Estuary.Active()&&!F.Opera.Active()&&Ticket.Matches(*F.P);
}

void FRedoubt::Fence(AField& F,APlayerController& PC)
{
 F.Trek.Leave(F,PC);
 F.Trek.Neutral=F.Trek.StickReady=Neutral=Centered=false;
 Repeat=0;RepeatAt=0;
}

void FRedoubt::Browse(AField& F,APlayerController& PC)
{
 if(!F.Trek.Choosing(F)||!F.P||F.Story||!SummitRules::Junction(*F.P)||F.P->PeakAt||F.P->ReadOnly())return;
 Clear();*this=FRedoubt{};
 RedoubtBank::Repair(*F.P);
 Ticket=RedoubtBank::Read(*F.P);
 if(Ticket.Wave>0){Focus=Ticket.Focus;Area=Ticket.Site;Length=Ticket.Length;}
 else Focus=RedoubtBank::Choices(*F.P,Area).Id[0];
 Board=true;F.Trek.Routes.Open=false;
 FluxSoundAtGain(F.GetWorld(),706,.7f);Fence(F,PC);
}

void FRedoubt::Resume(AField& F,APlayerController& PC)
{
 Ticket=RedoubtBank::Read(*F.P);
 if(!Valid(F)){Say(TEXT("This defense is unavailable. Check your Expedition."));return;}
 F.Store();
 if(F.SaveFail){Say(TEXT("Save failed. Retry before going to the site."));return;}
 Travel=Briefing=true;Board=false;F.Sector();Fence(F,PC);
}

void FRedoubt::Leave(AField& F,APlayerController& PC)
{
 Travel=Briefing=Shop=F.Chart=F.Menu=false;
 F.Store();F.Sector();Fence(F,PC);
 FluxSound(F.GetWorld(),13);
}

void FRedoubt::Bind(AField& F)
{
 const bool Requested=Travel&&!Closing;
 const bool Prepare=Briefing;
 const auto Last=Cashed?Receipt:RedoubtBank::FPrize{};
 Clear();*this=FRedoubt{};
 if(!Requested||!F.Ready||!F.P||!F.Trek.Pending)return;
 Ticket=RedoubtBank::Read(*F.P);
 if(!Valid(F)){Ticket={};return;}
 Receipt=Last;
 Area=Ticket.Site;Length=Ticket.Length;Focus=Ticket.Focus;Core=Ticket.Core;
 Plan.Plan(Ticket.Seed,Ticket.Serial,Area,Ticket.Wave);
 F.Trek.Pending=false;F.Trek.Room=0;
 F.HasBoss=Plan.Warden();F.BossType=F.HasBoss?Plan.Pick(Plan.Guard).Actor:0;
 F.BossPending=false;F.NextBoss=F.P->Wave;
 Travel=true;Shop=Prepare;
 PaceLevel=F.P->Level;
#if !UE_BUILD_SHIPPING
 // A/B runs replay the prior campaign-only scaling against the same ticket.
 if(F.Test&&F.TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("StandBaseline")))PaceLevel=0;
#endif
 F.Dice.Initialize(int32(Plan.Key&0x7fffffffu));
}

void FRedoubt::Launch(AField& F,APlayerController& PC)
{
 if(!Valid(F)){Say(TEXT("Defense checkpoint changed. Return to the Atlas."));return;}
 if(F.SaveFail){
  F.Store();
  if(F.SaveFail){Say(TEXT("Save failed. Retry before starting the wave."));return;}
 }
 Shop=F.Menu=F.Chart=Discard=false;
 Receipt={};Hint=0;Since=0;Delay=Plan.Delay(-1);
 Fence(F,PC);
 WatchPlan::Set(F.GetWorld(),Plan.Lanes,Ticket.Wave,true,false);
 FluxSoundAtGain(F.GetWorld(),708,.6f);
}

bool FRedoubt::Input(AField& F,APlayerController& PC,float Dt)
{
 if(!Board&&!Active())return false;
 auto Tap=[&](FKey Pad,FKey Key){return (!F.Rejoin.BlockPad&&PC.WasInputKeyJustPressed(Pad))||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return (!F.Rejoin.BlockPad&&PC.IsInputKeyDown(Pad))||PC.IsInputKeyDown(Key);};
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 const bool Aside=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::F);
 const bool Start=Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R);
 const bool Confirm=Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter);
 if(Active()&&!Shop){
  if(F.Dead&&F.Wait<2.2f&&Back){Leave(F,PC);return true;}
  if(F.Menu&&F.Chart&&!F.Dead&&!F.Clear){
   if(Back||Tap(EKeys::Gamepad_DPad_Right,EKeys::M)){F.Menu=F.Chart=false;Fence(F,PC);}
   else if(Aside&&!Start&&!Confirm)Leave(F,PC);
   return true;
  }
  return false;
 }
 if(Board&&(!F.Trek.Choosing(F)||F.Story||!F.P||F.P->PeakAt||!SummitRules::Junction(*F.P))){
  Board=false;return false;
 }
 auto& P=*F.P;
 Hint=FMath::Max(0.f,Hint-Dt);
 if(Shop)Pose(F,Dt);
 const float AX=F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 const float AY=F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 const float X=FMath::Abs(AX),Y=FMath::Abs(AY);
 if(X<.31f&&Y<.31f)Centered=true;
 const bool Prev=Held(EKeys::Gamepad_LeftShoulder,EKeys::Q);
 const bool Next=Held(EKeys::Gamepad_RightShoulder,EKeys::E);
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.IsInputKeyDown(EKeys::Enter)&&
   !Held(EKeys::Gamepad_FaceButton_Left,EKeys::R)&&!Held(EKeys::Gamepad_FaceButton_Top,EKeys::F)&&
   !Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)&&!Held(EKeys::Gamepad_LeftThumbstick,EKeys::T)&&
   !Prev&&!Next&&!PC.IsInputKeyDown(EKeys::LeftMouseButton)&&!PC.IsInputKeyDown(EKeys::RightMouseButton)&&
   PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)<.25f&&
   PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)<.25f;
  if(!Back)return true;
 }
 if(Back){
  if(Discard){Discard=Neutral=false;Hint=0;return true;}
  if(Shop){Leave(F,PC);return true;}
  Board=false;F.Trek.Routes.Open=true;F.Trek.Routes.Hub.Open(F.Trek.Routes,F,PC);
  Fence(F,PC);return true;
 }
 int DX=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::D))-
   int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::A));
 int DY=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::S))-
   int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::W));
 if(!DX&&!DY&&Centered&&FMath::Max(X,Y)>.64f){
  if(X>=Y)DX=AX>0?1:-1;else DY=AY>0?-1:1;
 }
 if(DX||DY)Centered=false;
 int Side=int(Tap(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 if(Prev==Next){Repeat=0;RepeatAt=0;}
 else if(Side){Repeat=Side;RepeatAt=.44f;}
 else if(Repeat&&((Next&&Repeat>0)||(Prev&&Repeat<0))){
  RepeatAt-=Dt;if(RepeatAt<=0){Side=Repeat;RepeatAt=.085f;}
 }
 if(Discard){
  if(Confirm&&!Start&&!Aside&&!Prev&&!Next&&!DX&&!DY){
   Discard=Neutral=false;
   if(Shop){
    if(!RedoubtBank::End(P,Ticket)){Say(TEXT("Return after a boss to finish early."));return true;}
    Leave(F,PC);
   }else{
    if(!RedoubtBank::Sign(P,Area,Length,Focus,Ticket)){Say(TEXT("Check your focus and Expedition progress."));return true;}
    Resume(F,PC);
   }
  }
  return true;
 }
 if(Shop){
  if(DX||DY){
   Pick=(Pick+4+(DY?DY:DX))%4;Hint=0;FluxSoundAtGain(F.GetWorld(),706,.45f);
  }else if(!Prev&&!Next&&int(Aside)+int(Start)+int(Confirm)==1){
   if(Aside&&RedoubtBank::CanEnd(Ticket)){Discard=true;Neutral=false;}
   if(Start)Launch(F,PC);
   if(Confirm){
    Neutral=false;
    const int Price=RedoubtBank::Cost(Ticket,Pick);
    if(Price<0){Say(Pick==3?TEXT("Generator already full"):TEXT("Maximum defense rank"));return true;}
    if(!RedoubtBank::Buy(P,Ticket,Pick)){Say(TEXT("Earn more scrap in the next wave."));return true;}
    Core=Ticket.Core;F.Store();Pose(F,0);
    Say(F.SaveFail?TEXT("Save failed. Retry before launch."):Pick==3?TEXT("Generator repaired"):TEXT("Defense armed"),1.6f);
    FluxSoundAtGain(F.GetWorld(),Pick==3?707:708,.74f);
   }
  }
  return true;
 }
 if(Ticket.Wave>0){
  if(Confirm&&!Aside&&!Start&&!Prev&&!Next&&!DX&&!DY)Resume(F,PC);
  return true;
 }
 if(DX||DY||Side||Aside||Start){
  Hint=0;
  if(DX){Area=(Area+3+DX)%3;Quick=0;Focus=RedoubtBank::Choices(P,Area).Id[0];}
  else if(DY||Aside)Length=Length==6?18:6;
  else if(Side)Focus=RedoubtBank::Next(P,Focus,Side);
  else {
   const auto List=RedoubtBank::Choices(P,Area);
   for(int K=0;K<4;++K){Quick=(Quick+1)%4;if(List.Id[Quick]>=0&&List.Id[Quick]!=Focus){Focus=List.Id[Quick];break;}}
  }
  FluxSoundAtGain(F.GetWorld(),706,.44f);return true;
 }
 if(Confirm&&!Prev&&!Next){
  if(!RedoubtBank::AtDesk(P)){Say(TEXT("Reach Expedition sector 5 and visit an unsigned keep."));return true;}
  if(!RedoubtBank::Eligible(P,Focus)){Say(TEXT("Select an eligible gun first."));return true;}
  Discard=true;Neutral=false;Hint=0;
 }
 return true;
}
