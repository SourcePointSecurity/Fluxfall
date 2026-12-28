#include "Zenith.h"
#include "Field.h"
#include "SummitRules.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

FString FZenith::Hint(const UFluxSave& P)
{
 if(P.JourneyId!=1)return {};
 const auto R=Rankbook::History(P);
 if(R.Rank>R.Paid)return FString::Printf(TEXT("R3 / T   Rank %d   +%d ready"),R.Rank,R.Rank-R.Paid);
 return FString::Printf(TEXT("R3 / T   Journey rank %d"),R.Rank);
}

bool FZenith::Junction(const AField& F)
{
 return F.Trek.Choosing(F)&&!F.Story&&!F.Dungeon.Open&&!F.Dungeon.Active()&&!F.Summit.Open&&
        !F.Summit.Active()&&!F.P->PeakAt&&SummitRules::Junction(*F.P);
}

void FZenith::Inspect(const UFluxSave& P,int Number)
{
 Row=Number;
 Preview=Number==Rankbook::History(P).First()?Rankbook::Offer(P,Number):Rankbook::FParcel{};
 Changed=Received=false;
}

void FZenith::Fence(AField& F,APlayerController& PC)
{
 F.Trek.Leave(F,PC);
 F.Trek.Repeat=0;F.Trek.RepeatTime=0;
 F.Trek.StickReady=F.Trek.Neutral=false;
 Neutral=Stick.Centered=false;
}

void FZenith::Browse(AField& F,APlayerController& PC)
{
 const auto& P=*F.P;
 Open=true;Inspect(P,Rankbook::History(P).First());Fence(F,PC);
 FluxSound(F.GetWorld(),490);
}

bool FZenith::Input(AField& F,APlayerController& PC)
{
 if(!Junction(F)){if(Open)Reset();return false;}
 auto& P=*F.P;
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 const bool Toggle=Tap(EKeys::Gamepad_RightThumbstick,EKeys::T);
 if(!Open){
  if(!Toggle||Back||!F.Trek.Neutral)return false;
  Browse(F,PC);return true;
 }
 // Back beats every other command. Do not require a centred stick to leave.
 if(Back||(Neutral&&Toggle)){
  Reset();Fence(F,PC);FluxSound(F.GetWorld(),13);return true;
 }
 const bool Other=Held(EKeys::Gamepad_Special_Left,EKeys::V)||Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||
  PC.IsInputKeyDown(EKeys::Enter)||Held(EKeys::Gamepad_FaceButton_Top,EKeys::R);
 if(!Neutral){
  Neutral=!Other&&!Held(EKeys::Gamepad_FaceButton_Left,EKeys::F)&&!Held(EKeys::Gamepad_RightThumbstick,EKeys::T)&&
          !Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
  return true;
 }
 const int Skip=int(Tap(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 const bool Up=Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::W);
 const bool Down=Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::S);
 const int Flick=Stick.Step(PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY));
 if(Skip||Up||Down||Flick){
  const int Step=Skip?3*Skip:Up||Down?int(Down)-int(Up):Flick;
  if(Step){
   const int Next=FMath::Clamp(Row+Step,1,Rankbook::Last);
   if(Next!=Row){Inspect(P,Next);FluxSound(F.GetWorld(),13);}
  }
  return true;
 }
 if(!Other&&Tap(EKeys::Gamepad_FaceButton_Left,EKeys::F)&&P.ZenithPaid==Row-1&&Row<=Rankbook::History(P).Rank){
  Neutral=false;
  if(Rankbook::Redeem(P,Preview)){
   Received=true;Changed=false;
   F.Trek.Find=Driftbound::Scout(P);
   F.Store();FluxSound(F.GetWorld(),Row%3==0?492:491);
  }else{
   Inspect(P,Row);Changed=true;
  }
 }
 return true;
}
