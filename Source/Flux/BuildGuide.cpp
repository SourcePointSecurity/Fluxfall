#include "Loadout.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

void FLoadoutMenu::Guide(AField& F)
{
 PairMode=false;PairOwner.Reset();
 Page=0;Confirm=Armed=false;
 Notice.Reset();Problem.Reset();Changes.Reset();
 Proposed=FFluxPreset{};F.LoadoutPreview=nullptr;
 if(!F.Trek.Mode(F)||!F.Menu||!F.HeroPage){Problem=TEXT("Resume an Expedition to suggest a build.");return;}
 Original=FLoadoutRules::Capture(*F.P,0);
 auto* Temp=FLoadoutRules::Preview(*F.P,Original,Problem);
 if(!Temp)return;
 if(!BuildGuide::Allocate(*Temp,BossPlan,Repath)){Problem=TEXT("This weapon or spellbook is unavailable.");return;}
 Proposed=FLoadoutRules::Capture(*Temp,0);
 // Replay the actual exported preset. A suggested allocation has to survive
 // all the same validation as a player-authored slot before it becomes usable.
 Compare(F,Proposed);
}

void FLoadoutMenu::GuideInput(AField& F,APlayerController& PC,bool Accept)
{
 if(PairMode){PairInput(F,PC,Accept);return;}
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 const bool Back=Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||
  Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||Press(EKeys::Gamepad_Special_Right,EKeys::Tab);
 const bool Toggle=Press(EKeys::Gamepad_LeftThumbstick,EKeys::T);
 if(Back||(Binding.Neutral&&Toggle)||!F.Trek.Mode(F)){
  if(Armed&&F.Trek.Mode(F)){Armed=false;Binding.Begin();Notice.Reset();return;}
  Guided=Armed=false;Refresh(F);FluxSound(F.GetWorld(),13);return;
 }
 const bool Ok=Accept||PC.WasInputKeyJustPressed(EKeys::Enter);
 const bool Save=Press(EKeys::Gamepad_FaceButton_Left,EKeys::R);
 const bool Reroute=Press(EKeys::Gamepad_FaceButton_Top,EKeys::C);
 const bool Left=Press(EKeys::Gamepad_DPad_Left,EKeys::Left);
 const bool Right=Press(EKeys::Gamepad_DPad_Right,EKeys::Right);
 const int Prev=int(Press(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 const int Next=int(Press(EKeys::Gamepad_RightShoulder,EKeys::E));
 if(!Binding.Neutral){
  Binding.Neutral=!Ok&&!Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::Enter)&&!PC.IsInputKeyDown(EKeys::SpaceBar)&&
   !Held(EKeys::Gamepad_LeftThumbstick,EKeys::T)&&!Held(EKeys::Gamepad_FaceButton_Top,EKeys::C)&&
   !Held(EKeys::Gamepad_FaceButton_Left,EKeys::R);
  return;
 }
 const int Flick=Binding.Flick(PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX));
 if(Press(EKeys::Gamepad_DPad_Up,EKeys::Up)||Press(EKeys::Gamepad_DPad_Down,EKeys::Down)){
  PairPreview(F);FluxSound(F.GetWorld(),13);return;
 }
 if(Left||Right||Flick||Reroute||Prev||Next||Save){
  Armed=false;Notice.Reset();
  if(Save){Notice=TEXT("Saved slots are protected. Apply, then return to Loadouts to save.");return;}
  if(Left||Right||Flick){
   if(Left&&Right)return;
   const bool ToBoss=Right||(!Left&&Flick>0);
   if(ToBoss!=BossPlan){BossPlan=ToBoss;Guide(F);}
  }else if(Reroute){
   Repath=!Repath;Guide(F);Binding.Begin();
  }else Page=(Page+Pages()+Next-Prev)%Pages();
  FluxSound(F.GetWorld(),13);return;
 }
 if(!Ok||!F.LoadoutPreview||!Problem.IsEmpty())return;
 Binding.Begin();
 if(!FLoadoutRules::Same(Original,FLoadoutRules::Capture(*F.P,0))){
  Guide(F);Notice=TEXT("Your kit changed. Check the new preview before applying.");return;
 }
 if(FLoadoutRules::Same(Original,Proposed)){Notice=TEXT("This setup is already equipped.");return;}
 Notice=FLoadoutRules::Blocked(F);
 if(!Notice.IsEmpty()){Armed=false;return;}
 if(!Armed){Armed=true;Page=0;FluxSound(F.GetWorld(),13);return;}
 Armed=false;
 if(!FLoadoutRules::Apply(F,Proposed,Notice))return;
 Active=Guided=false;F.LoadoutPreview=nullptr;Changes.Reset();
 Receipt=FString(BossPlan?TEXT("Boss build   /   "):TEXT("Pack build   /   "))+F.P->Gun().Name+
  TEXT("    /    Slots unchanged");
 ReceiptUntil=F.Clock+2.4f;F.Message(Receipt,33);
}
