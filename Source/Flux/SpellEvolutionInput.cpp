#include "SpellEvolution.h"
#if FLUX_SPELL_EVOLUTIONS
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

bool FSpellEvolution::Input(AField& F,APlayerController& PC,bool Accept,bool Back)
{
 namespace E=SpellEvo;
 if(!F.P||!F.Menu||!F.Tree||F.Node<60||F.Rituals.Review.Active()||F.Rituals.Open||
    F.Bonds.Open||F.Reel.Active||F.Proof.Console||F.Dead||F.Clear||!F.Ready){
  Desk={};OpenStick={};Reader.Reset();return false;
 }
 const bool Block=F.PadFeel.BlockLook||F.Rejoin.BlockPad;
 const bool PadHeld=PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom)||PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Left)||
  PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Top)||PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Right)||
  PC.IsInputKeyDown(EKeys::Gamepad_LeftThumbstick)||PC.IsInputKeyDown(EKeys::Gamepad_LeftShoulder)||
  PC.IsInputKeyDown(EKeys::Gamepad_RightShoulder)||PC.IsInputKeyDown(EKeys::Gamepad_Special_Right);
 if(F.Rejoin.BlockPad){Desk.Move={};Desk.PadReady=false;}
 else if(!PadHeld)Desk.PadReady=true;
 const bool KeyboardBack=PC.WasInputKeyJustPressed(EKeys::Escape)||PC.WasInputKeyJustPressed(EKeys::Tab)||
  PC.WasInputKeyJustPressed(EKeys::I)||PC.WasInputKeyJustPressed(EKeys::G);
 const bool Close=KeyboardBack||(Desk.PadReady&&Back);
 if(!Desk.PadReady)Accept=PC.WasInputKeyJustPressed(EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter);
 auto Press=[&](FKey Pad,FKey Key){
  return (Desk.PadReady&&PC.WasInputKeyJustPressed(Pad))||PC.WasInputKeyJustPressed(Key);
 };
 const auto& Cursor=F.Pointer;
 auto ChangeSchool=[&](int Id){
  Notice.Reset();OpenStick={};F.Rituals.Flick={};F.Rituals.Lesson={};
  if(!E::Valid(Id)){Desk={};Reader.Reset();return;}
  const auto& Operator=*F.P;
  if(F.School!=Id){F.School=Id;F.Node=60;}
  Desk.Show(Id,Operator.EvolutionMK(Id),Operator.EvolutionCode(Id),Operator.ReadOnly());
  Reader=F.P.Get();
 };
 if(!Desk.Open()){
  const int Flick=OpenStick.Read(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX),
                                 PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY),Block);
  if(Close||Back||!E::Valid(F.School))return false;
  if(Flick!=-2&&!PC.WasInputKeyJustPressed(EKeys::L)&&!E::Entry.Hit(Cursor))return false;
  ChangeSchool(F.School);FluxSound(F.GetWorld(),13);return true;
 }
 // A paused comparison cannot overwrite a later profile, a changed build
 // or a newly protected slot. Re-read it and require fresh input.
 if(Reader.Get()!=F.P.Get()||F.School!=Desk.Id||Desk.Base!=F.P->EvolutionCode(Desk.Id)||
    Desk.MK!=F.P->EvolutionMK(Desk.Id)||Desk.Locked!=F.P->ReadOnly()){
  ChangeSchool(F.School);return true;
 }
 const bool Held=(Desk.PadReady&&PadHeld)||PC.IsInputKeyDown(EKeys::Enter)||
  PC.IsInputKeyDown(EKeys::SpaceBar)||PC.IsInputKeyDown(EKeys::LeftMouseButton)||
  PC.IsInputKeyDown(EKeys::Escape)||PC.IsInputKeyDown(EKeys::Tab)||PC.IsInputKeyDown(EKeys::F)||
  PC.IsInputKeyDown(EKeys::R)||PC.IsInputKeyDown(EKeys::Z)||PC.IsInputKeyDown(EKeys::L);
 if(!Desk.Neutral){
  Desk.Neutral=!Held;
  // A released or reconnected gamepad cannot commit a draft. A deliberate
  // keyboard back action still works if a device remains disconnected.
  if(!PC.WasInputKeyJustPressed(EKeys::Escape)&&!PC.WasInputKeyJustPressed(EKeys::Tab)&&
     !E::Exit.Hit(Cursor)&&!E::Stay.Hit(Cursor))return true;
 }
 if(Desk.Confirm()){
  if(Close||E::Stay.Hit(Cursor)){Desk.Cancel();FluxSound(F.GetWorld(),13);return true;}
  if(Accept||E::Lose.Hit(Cursor)){ChangeSchool(Desk.Leaving);FluxSound(F.GetWorld(),13);}
  return true;
 }
 if(Close||E::Exit.Hit(Cursor)){
  if(Desk.Request(E::Back))ChangeSchool(E::Back);
  FluxSound(F.GetWorld(),13);return true;
 }
 const bool Prev=Press(EKeys::Gamepad_LeftShoulder,EKeys::Q);
 const bool Next=Press(EKeys::Gamepad_RightShoulder,EKeys::E);
 if(Prev&&Next)return true;
 int New=E::Wrap(Desk.Id,int(Next)-int(Prev));
 for(int I=0;I<E::Schools;++I)if(E::Tab(I).Hit(Cursor)){New=I;break;}
 if(New!=Desk.Id){
  if(Desk.Request(New))ChangeSchool(New);
  FluxSound(F.GetWorld(),13);return true;
 }
 const int Axis=Desk.Move.Read(F.PadFeel.MoveRaw.X,F.PadFeel.MoveRaw.Y,F.Rejoin.BlockPad);
 const int X=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right)||Axis==1)-
             int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left)||Axis==-1);
 const int Y=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down)||Axis==-2)-
             int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up)||Axis==2);
 int Selection=E::Neighbor(Desk.Focus,X,Y);
 bool Clicked=false;
 for(int I=0;I<E::Nodes;++I)if(E::Tile(I).Hit(Cursor)){Selection=I;Clicked=true;break;}
 if(Clicked||X||Y){
  if(Selection!=Desk.Focus){Desk.Focus=Selection;Notice.Reset();FluxSound(F.GetWorld(),13);}
  return true;
 }
 if(!Desk.CanEdit())return true;
 const bool Learn=Accept||E::Learn.Hit(Cursor);
 const bool Undo=Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||E::Undo.Hit(Cursor);
 const bool Apply=Press(EKeys::Gamepad_FaceButton_Top,EKeys::F)||E::Apply.Hit(Cursor);
 const bool Reset=Press(EKeys::Gamepad_LeftThumbstick,EKeys::Z)||E::Reset.Hit(Cursor);
 if(int(Learn)+int(Undo)+int(Apply)+int(Reset)!=1)return true;
 const int Current=Desk.Code,N=Desk.Focus;
 if(Apply){
  if(!Desk.Dirty()){Notice=TEXT("Already applied");return true;}
  if(!F.P->SetEvolution(Desk.Id,Current)){ChangeSchool(Desk.Id);return true;}
  Desk.Base=Current;
  Cancel();F.Store();
  Notice=F.SaveFail?TEXT("Active now. Save failed."):F.Practice?TEXT("Applied to this practice kit only"):TEXT("Applied to this school");
  FluxSound(F.GetWorld(),17);return true;
 }
 const int Proposal=Reset?0:Undo?E::Refund(Current,N):E::Train(Current,Desk.MK,N);
 if(!Desk.Change(Proposal)){
  Notice=Reset?TEXT("No evolution points to return"):Undo?TEXT("Choose a trained skill to refund"):TEXT("");
  FluxSoundAtGain(F.GetWorld(),958,.15f);return true;
 }
 const int Difference=E::Spent(Current)-E::Spent(Proposal);
 if(Difference>0)Notice=FString::Printf(TEXT("%d point%s returned to this draft"),Difference,Difference==1?TEXT(""):TEXT("s"));
 else if(!Difference)Notice=TEXT("Switched sides at the same rank");
 else Notice=TEXT("Draft updated. Apply when ready.");
 FluxSound(F.GetWorld(),13);
 return true;
}
#endif
