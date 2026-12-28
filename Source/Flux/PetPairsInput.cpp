#include "PetDesk.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace PetPairsUI
{
 static void Fence(AField& F,APlayerController& PC){
  F.Quick.Fence(F,PC);
  F.PadFeel.Exit(F,PC);
  F.PadFeel.TriggerHeld=F.Firing=false;
  F.Stick=F.Drift=FVector2D::ZeroVector;
  F.GetCharacterMovement()->StopMovementImmediately();
 }
}

void FPetDesk::PairExit(AField& F,APlayerController& PC)
{
 Pairs=PairReady=Neutral=Centered=false;
 PairOwner.Reset();PairStart={};
 PetPairsUI::Fence(F,PC);
}

void FPetDesk::PairInput(AField& F,APlayerController& PC)
{
 auto& P=*F.P;
 if(Pairs&&(PairOwner.Get()!=&P||!PairStart.Same(P,Pet)||!PetLaurel::Choice(Pair))){
  PairExit(F,PC);Say(F,TEXT("Pet or profile changed. Open Pairs to review."));return;
 }
 const bool Valid=!F.Rejoin.BlockPad;
 auto Held=[&](FKey K){return (!K.IsGamepadKey()||Valid)&&PC.IsInputKeyDown(K);};
 auto Tap=[&](FKey K){return (!K.IsGamepadKey()||Valid)&&PC.WasInputKeyJustPressed(K);};
 auto Any=[&](FKey K){return Tap(K)||Held(K);};
 auto Axis=[&](FKey K){return Valid?PC.GetInputAnalogKeyState(K):0.f;};
 PetPairsUI::FPress Keys;
 Keys.X=Axis(EKeys::Gamepad_LeftX);Keys.Y=Axis(EKeys::Gamepad_LeftY);
 const auto& Pointer=F.Pointer;
 const bool Mouse=Pointer.Pressed;
 const bool Click=PetPairsUI::Apply.Hit(Pointer);
 for(int I=0;I<3;++I)if(PetPairsUI::Card(I).Hit(Pointer))Keys.Pick=I;
 const bool Choose=Tap(EKeys::Gamepad_FaceButton_Bottom)||Tap(EKeys::Enter)||Tap(EKeys::SpaceBar);
 Keys.Confirm=Choose||Click;
 Keys.Back=Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Escape)||Tap(EKeys::P)||
   Tap(EKeys::Tab)||Tap(EKeys::Gamepad_Special_Right)||PetPairsUI::Cancel.Hit(Pointer);
 Keys.Left=Tap(EKeys::Gamepad_DPad_Left)||Tap(EKeys::Left)||Tap(EKeys::A);
 Keys.Right=Tap(EKeys::Gamepad_DPad_Right)||Tap(EKeys::Right)||Tap(EKeys::D);
 const bool NavHeld=Held(EKeys::Gamepad_DPad_Left)||Held(EKeys::Gamepad_DPad_Right)||Held(EKeys::Left)||
   Held(EKeys::Right)||Held(EKeys::A)||Held(EKeys::D);
 const bool ConfirmHeld=Held(EKeys::Gamepad_FaceButton_Bottom)||Held(EKeys::Enter)||Held(EKeys::SpaceBar);
 const bool Toggle=Any(EKeys::Gamepad_LeftThumbstick)||Any(EKeys::T);
 const bool Other=Any(EKeys::Gamepad_DPad_Down)||Any(EKeys::Down)||Any(EKeys::S)||
   Any(EKeys::Gamepad_DPad_Up)||Any(EKeys::Up)||Any(EKeys::W)||
   Any(EKeys::Gamepad_FaceButton_Left)||Any(EKeys::R)||Any(EKeys::Gamepad_FaceButton_Top)||Any(EKeys::C)||
   Any(EKeys::Gamepad_RightShoulder)||Any(EKeys::E)||Any(EKeys::Gamepad_LeftShoulder)||Any(EKeys::Q)||
   Any(EKeys::Gamepad_Special_Left)||Any(EKeys::BackSpace)||Any(EKeys::RightMouseButton)||
   Any(EKeys::Gamepad_RightThumbstick)||Any(EKeys::Gamepad_LeftTrigger)||Any(EKeys::Gamepad_RightTrigger)||
   Axis(EKeys::Gamepad_LeftTriggerAxis)>.2f||Axis(EKeys::Gamepad_RightTriggerAxis)>.2f;
 if(!Pairs){
  // A shortcut never doubles as Learn, Apply or a click on the cards.
  if(Keys.Back||Keys.Confirm||Keys.Left||Keys.Right||NavHeld||ConfirmHeld||Other||
    (Mouse&&Toggle)||!std::isfinite(Keys.X)||!std::isfinite(Keys.Y)||
    FMath::Abs(Keys.X)>=.31f||FMath::Abs(Keys.Y)>=.31f){Neutral=false;return;}
  PairStart=PetPairsUI::FSnapshot::Read(P,Pet);
  PairOwner=&P;Pairs=true;PairReady=Neutral=Centered=false;Until=0;
  Pair=FMath::Max(0,PetLaurel::Route(PairStart.Code));
  PairCode=PetLaurel::Plan(Pet,Pair,PairStart.Bond);
  PetPairsUI::Fence(F,PC);
  FluxSoundAtGain(F.GetWorld(),820,.55f);
  return;
 }
 Keys.Held=ConfirmHeld||NavHeld||Mouse||Held(EKeys::LeftMouseButton);
 Keys.Busy=Toggle||Other||(ConfirmHeld&&!Choose)||(NavHeld&&!Keys.Left&&!Keys.Right)||
   (Held(EKeys::LeftMouseButton)&&!Mouse)||(Mouse&&(Choose||(!Click&&Keys.Pick<0)));
 const auto Action=PetPairsUI::Read(Keys,PairReady,Pair);
 if(Action==PetPairsUI::EAction::Stay)return;
 if(Action==PetPairsUI::EAction::Cancel){
  PairExit(F,PC);FluxSoundAtGain(F.GetWorld(),820,.5f);return;
 }
 if(Action==PetPairsUI::EAction::Select){
  PairCode=PetLaurel::Plan(Pet,Pair,PairStart.Bond);Until=0;
  FluxSoundAtGain(F.GetWorld(),820,.46f);return;
 }
 if(!PairStart.Legal(Pair,PairCode)){
  Say(F,PairStart.Protected?TEXT("Protected profile. Preview only."):
   PairStart.Code==PairCode?TEXT("This plan already matches the learned talents."):
   TEXT("Review the current points."));
  return;
 }
 const auto& Gift=PetLaurel::Gift(Pet,Pair);
 const auto& Card=FieldPet::Card(Pet);
 const int Bond=PairStart.Bond;
 const FString Name=ANSI_TO_TCHAR(Gift.Name);
 const FString Receipt=Bond<FieldPet::MaxBond?Name+TEXT(" plan fitted. Reapply when bond increases."):
  !PairStart.Medals?Name+TEXT(" learned. Earn a medal to activate the perk."):
  P.PetSlot==Pet?Name+TEXT(" active on the next assist."):
  FString::Printf(TEXT("%s learned. Call %s to use it."),*Name,ANSI_TO_TCHAR(Card.Name));
 PairExit(F,PC);
 SetTree(F,PairCode,Bond,*Receipt,821);
}
