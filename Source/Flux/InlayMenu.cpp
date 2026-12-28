#include "Inlay.h"
#include "Field.h"
#include "CrewRules.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

bool FInlay::Input(AField& F,APlayerController& PC,bool Accept,float Dt)
{
 using namespace Filigree;
 if(!F.Trek.Mode(F)||!F.Menu||!F.Ward.Active||!F.HeroPage){
  const bool WasOpen=Active;
  if(WasOpen)Close(F);
  return WasOpen;
 }
 auto Tap=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
 auto Down=[&](FKey Key){return PC.IsInputKeyDown(Key);};
 auto Axis=[&](FKey Key){return PC.GetInputAnalogKeyState(Key);};
 const bool Pad=!F.Rejoin.BlockPad;
 const bool Back=(Pad&&(Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Gamepad_Special_Right)||
     Tap(EKeys::Gamepad_Special_Left)||Tap(EKeys::Gamepad_LeftThumbstick)))||
     Tap(EKeys::Escape)||Tap(EKeys::RightMouseButton)||Tap(EKeys::Tab)||Tap(EKeys::BackSpace)||Tap(EKeys::O);
 const bool Inspect=(Pad&&Tap(EKeys::Gamepad_RightThumbstick))||Tap(EKeys::I)||Tap(EKeys::MiddleMouseButton);
 const bool Fit=(Pad&&Accept)||Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)||Tap(EKeys::LeftMouseButton);
 const bool Focus=(Pad&&Tap(EKeys::Gamepad_FaceButton_Left))||Tap(EKeys::R);
 const bool Undo=(Pad&&Tap(EKeys::Gamepad_FaceButton_Top))||Tap(EKeys::C);
 const int Actions=int(Fit)+int(Focus)+int(Undo)+int(Inspect);
 const float Trigger=Axis(EKeys::Gamepad_LeftTriggerAxis);
 const bool Digital=Down(EKeys::Gamepad_LeftTrigger)||Tap(EKeys::Gamepad_LeftTrigger);
 const bool Enter=Entry.Rising(Trigger,Digital,!F.Ward.Offer.Open()&&!F.Deck.Fitting&&Pad&&
                   !F.PadFeel.BlockLeft&&!F.Rejoin.LensBlocked&&!Active);
 auto& P=*F.P;
 if(!Active){
  const bool Point=F.Pointer.Hit(291,97,225,37);
  if(F.Ward.Offer.Open()||F.Deck.Fitting||Back||(!Tap(EKeys::L)&&!Enter&&!Point))return false;
  if(Actions&&!Point)return true; // No simultaneous fit, craft, order or inspect.
  Repair(P,Crew::Count);
  const int NextId=Next(P.InlayBag,P.InlayPin,P.CampaignSeed);
  int Start=Valid(P.InlayRecent)?P.InlayRecent:NextId;
  for(int Slot=0;Slot<Slots;Slot++)if(Valid(At(Kit(P),Slot))){Start=At(Kit(P),Slot);break;}
  Cursor.Start(Start);Entry={};Notice.Reset();NoticeTime=0;Active=true;
  F.BlockTrigger=true;F.PadFeel.Sprinting=false;FluxSound(F.GetWorld(),13);
  return true;
 }
 if(Back||(Viewer.Viewing&&Inspect)){
  if(Viewer.Viewing){Viewer.Stop(F);Cursor.Fence();}
  else Close(F);
  F.BlockTrigger=true;F.PadFeel.Exit(F,PC);F.Quick.Fence(F,PC);
  return true;
 }
 if(Viewer.Viewing){
  Viewer.Step(F,PC,Dt);
  return true;
 }
 if(NoticeTime>0)NoticeTime=Left(NoticeTime,Dt);
 if(!Cursor.Neutral){
  const bool AnyPad=Pad&&(Digital||Trigger>.23f||Down(EKeys::Gamepad_FaceButton_Bottom)||
      Down(EKeys::Gamepad_FaceButton_Left)||Down(EKeys::Gamepad_FaceButton_Top)||Down(EKeys::Gamepad_RightThumbstick));
  Cursor.Neutral=!AnyPad&&!Actions&&!Down(EKeys::LeftMouseButton)&&!Down(EKeys::MiddleMouseButton)&&
     !Down(EKeys::L)&&!Down(EKeys::I)&&!Down(EKeys::Enter)&&!Down(EKeys::SpaceBar)&&!Down(EKeys::C)&&!Down(EKeys::R);
  return true;
 }
 auto Pair=[&](FKey Button,FKey Key){return int((Pad&&Tap(Button))||Tap(Key));};
 const int X=Pair(EKeys::Gamepad_DPad_Right,EKeys::Right)-Pair(EKeys::Gamepad_DPad_Left,EKeys::Left);
 const int Y=Pair(EKeys::Gamepad_DPad_Down,EKeys::Down)-Pair(EKeys::Gamepad_DPad_Up,EKeys::Up);
 const int Cycle=Pair(EKeys::Gamepad_RightShoulder,EKeys::E)-Pair(EKeys::Gamepad_LeftShoulder,EKeys::Q);
 const int Wheel=int(Tap(EKeys::MouseScrollDown))-int(Tap(EKeys::MouseScrollUp));
 if(Cursor.Move(X,Y,Pad?Axis(EKeys::Gamepad_LeftX):0,Pad?Axis(EKeys::Gamepad_LeftY):0)){
  NoticeTime=0;
  return true;
 }
 if(Cycle||Wheel){
  int NextId=Cursor.AtId;
  for(int I=0;I<Pieces;++I){
   NextId=(NextId+(Wheel?Wheel:Cycle)+Pieces)%Pieces;
   if(Wheel||Has(P.InlayBag,NextId)){Cursor.AtId=NextId;break;}
  }
  NoticeTime=0;Cursor.Centered=false;
  if(!Wheel&&!Size(P.InlayBag)){Notice=TEXT("Clear district 1 for your first piece.");NoticeTime=2;}
  return true;
 }
 if(Actions!=1)return true;
 const int Id=Cursor.AtId;
 auto Say=[&](const FString& S){Notice=S;NoticeId=Id;NoticeTime=2.4f;};
 if(Inspect){
  if(Viewer.Start(F,Id)){Cursor.Fence();Viewer.Step(F,PC,Dt);FluxSound(F.GetWorld(),13);}
  else Say(TEXT("3D unavailable. The portrait still works."));
  return true;
 }
 if(Focus){
  const int Goal=Pin(P.InlayBag,Id);
  if(Goal<0){Say(TEXT("Set complete. Pick a different set."));return true;}
  P.InlayPin=Goal==P.InlayPin?-1:Goal;
  Say(P.InlayPin<0?FString(TEXT("Focus cleared.")):TEXT("Target first    /    ")+Item(P.InlayPin));
 }else if(Undo){
  if(!Change.Undo(P)){Say(TEXT("No change to undo for this operator."));return true;}
  Say(Redo?TEXT("Fit reapplied."):TEXT("Previous fit restored."));Redo=!Redo;
 }else{
  const bool Remove=At(Kit(P),Socket(Id))==Id;
  if(!Change.Set(P,Id)){Say(TEXT("Still locked. Press X / R to target it."));return true;}
  Redo=false;Say((Remove?TEXT("Removed    /    "):TEXT("Fitted    /    "))+Item(Id));
 }
 Bind(F);F.BlockTrigger=true;F.Store();
 if(F.SaveFail)Say(TEXT("Save failed. Retry before leaving."));
 FluxSound(F.GetWorld(),Focus?13:639);
 return true;
}
