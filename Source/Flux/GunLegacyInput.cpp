#include "GunLegacy.h"
#if FLUX_GUN_LEGACY
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

bool FGunLegacy::Input(AField& F,APlayerController& PC,bool Accept)
{
 namespace L=GunLegacy;
 if(!F.P||!F.Ready||!F.Menu||!F.Tree||F.Node<45||F.Node>=60||F.HeroPage||F.Chart||F.Dead||
    F.Clear||F.Proof.Console||F.TalentDesk.Active||F.PetDesk.Active||F.Technique.Board||F.Reel.Active||
    F.P->Equipped<0||F.P->Equipped>=F.P->GunCount()){
  Desk={};Entry={};Reader.Reset();return false;
 }
 const bool Block=F.Rejoin.BlockPad;
 const auto& Mouse=F.Pointer;
 auto Tap=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
 auto Down=[&](FKey Key){return PC.IsInputKeyDown(Key);};
 const bool BackKey=Tap(EKeys::Escape)||Tap(EKeys::Tab)||Tap(EKeys::I);
 const bool BackPad=Tap(EKeys::Gamepad_Special_Right)||Tap(EKeys::Gamepad_FaceButton_Right);
 auto Show=[&](){
  const auto& P=*F.P;
  Desk.Show(P.Equipped,P.LegacyMK(P.Equipped),P.LegacyCode(P.Equipped),P.ReadOnly());
  Reader=F.P.Get();Entry={};Notice.Reset();
 };
 if(!Desk.Open()){
  const int Signal=Entry.Flick(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX),
   PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY),Block||F.PadFeel.BlockLook);
  if(BackKey||BackPad||(!Tap(EKeys::L)&&Signal!=-2&&!L::Badge.Click(Mouse)))return false;
  Show();FluxSound(F.GetWorld(),13);return true;
 }
 if(Reader.Get()!=F.P.Get()||Desk.Id!=F.P->Equipped||F.P->LegacyMK(Desk.Id)!=Desk.MK||
    Desk.Base!=F.P->LegacyCode(Desk.Id)||Desk.Locked!=F.P->ReadOnly()){
  Show();return true;
 }
 const bool PadHeld=Down(EKeys::Gamepad_FaceButton_Bottom)||Down(EKeys::Gamepad_FaceButton_Left)||
  Down(EKeys::Gamepad_FaceButton_Top)||Down(EKeys::Gamepad_FaceButton_Right)||
  Down(EKeys::Gamepad_LeftShoulder)||Down(EKeys::Gamepad_RightShoulder)||
  Down(EKeys::Gamepad_Special_Right)||Down(EKeys::Gamepad_DPad_Left)||Down(EKeys::Gamepad_DPad_Right)||
  Down(EKeys::Gamepad_DPad_Up)||Down(EKeys::Gamepad_DPad_Down);
 if(Block){Desk.ReadyPad=false;Desk.Move={};}
 else if(!PadHeld)Desk.ReadyPad=true;
 const bool Close=BackKey||(Desk.ReadyPad&&BackPad);
 if(!Desk.ReadyPad)Accept=Tap(EKeys::Enter)||Tap(EKeys::SpaceBar);
 if(!Desk.Neutral){
  Desk.Neutral=!(Desk.ReadyPad&&PadHeld)&&!Down(EKeys::Enter)&&!Down(EKeys::SpaceBar)&&
   !Down(EKeys::Escape)&&!Down(EKeys::Tab)&&!Down(EKeys::LeftMouseButton)&&
   !Down(EKeys::R)&&!Down(EKeys::F)&&!Down(EKeys::L);
  if(!BackKey&&!L::Exit.Click(Mouse)&&!L::Keep.Click(Mouse))return true;
 }
 auto Quit=[&](){Desk={};Entry={};Reader.Reset();Notice.Reset();FluxSound(F.GetWorld(),13);};
 if(Desk.Ask){
  if(Close||L::Keep.Click(Mouse)){Desk.Stay();FluxSound(F.GetWorld(),13);return true;}
  if(Accept||L::Lose.Click(Mouse))Quit();
  return true;
 }
 if(Close||L::Exit.Click(Mouse)){
  if(Desk.Leave())Quit();else FluxSound(F.GetWorld(),13);
  return true;
 }
 auto Pad=[&](FKey Key){return Desk.ReadyPad&&Tap(Key);};
 const int Axis=Desk.Move.Flick(F.PadFeel.MoveRaw.X,F.PadFeel.MoveRaw.Y,Block);
 const int X=int(Pad(EKeys::Gamepad_DPad_Right)||Tap(EKeys::Right)||Axis==1)-
  int(Pad(EKeys::Gamepad_DPad_Left)||Tap(EKeys::Left)||Axis==-1);
 const int Y=int(Pad(EKeys::Gamepad_DPad_Down)||Tap(EKeys::Down)||Axis==-2)-
  int(Pad(EKeys::Gamepad_DPad_Up)||Tap(EKeys::Up)||Axis==2);
 const int Turn=int(Pad(EKeys::Gamepad_RightShoulder)||Tap(EKeys::E))-
  int(Pad(EKeys::Gamepad_LeftShoulder)||Tap(EKeys::Q));
 bool Clicked=false;
 for(int I=0;I<L::Paths;++I)if(L::PathCard(I).Click(Mouse)){Desk.Look(0,I);Clicked=true;break;}
 for(int I=0;I<2&&!Clicked;++I)for(int J=0;J<2;++J)
  if(L::ChoiceCard(I,J).Click(Mouse)){Desk.Look(I+1,J);Clicked=true;break;}
 if(Clicked||Turn||X||Y){
  if(!Clicked){
   if(Turn)Desk.Look(0,(Desk.Shown+L::Paths+Turn)%L::Paths);
   else Desk.Step(X,Y);
  }
  Notice.Reset();FluxSound(F.GetWorld(),13);return true;
 }
 if(!Desk.Editable())return true;
 const bool Select=Accept||L::Select.Click(Mouse);
 const bool Original=Tap(EKeys::R)||Pad(EKeys::Gamepad_FaceButton_Left)||L::Blank.Click(Mouse);
 const bool Commit=Tap(EKeys::F)||Pad(EKeys::Gamepad_FaceButton_Top)||L::Apply.Click(Mouse);
 if(int(Select)+int(Original)+int(Commit)!=1)return true;
 bool Success=false;
 if(Commit){
  if(!Desk.Applicable())Notice=TEXT("Choose a different draft first.");
  else if(F.P->SetLegacy(Desk.Id,Desk.Draft)){
   Desk.Base=Desk.Draft;Change(F);F.Store();
   Notice=F.SaveFail?TEXT("Changed for this session. Save failed."):
    F.Practice?TEXT("Applied to the practice kit only."):TEXT("Applied to this weapon.");
   Success=true;
  }else{Show();Notice=TEXT("Weapon changed. Please check your draft.");}
 }else if(Original){
  Success=Desk.Clear();
  Notice=Success?TEXT("Original staged. Apply to remove the tradeoff."):TEXT("Original is already in your draft.");
 }else{
  Success=Desk.Stage();
  Notice=Success?TEXT("Staged. Apply when ready."):Desk.Preview()==Desk.Draft?TEXT("Already in your draft."):
   FString::Printf(TEXT("Requires weapon MK %d."),L::Need(Desk.Preview()));
 }
 if(Success)FluxSound(F.GetWorld(),Commit?17:13);
 else FluxSoundAtGain(F.GetWorld(),958,.14f);
 return true;
}
#endif
