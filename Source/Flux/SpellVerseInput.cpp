#include "SpellVerse.h"
#if FLUX_SPELL_VERSES
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

bool FSpellVerse::Input(AField& F,APlayerController& PC,bool Accept,bool Back)
{
 namespace V=FluxVerses;
 auto& Draft=F.Magic.Evolution.Desk;
 // Own inputs only inside a live Evolution page. The same J key opens
 // an original gameplay film one level above in the main Spellbook.
 if(!F.P||!F.Ready||!F.Menu||!F.Tree||F.Node<60||!Draft.Open()||Draft.Confirm()||
    F.School!=Draft.Id||F.Rituals.Review.Active()||F.Rituals.Open||F.Bonds.Open||
    F.Reel.Active||F.Proof.Console||F.Dead||F.Clear){
  Desk={};Reader.Reset();Notice.Reset();return false;
 }
 auto Tap=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Key){return PC.IsInputKeyDown(Key);};
 const auto& Mouse=F.Pointer;
 const bool Contact=V::Entry.Hit(Mouse);
 const bool PadBlocked=F.Rejoin.BlockPad;
 const bool KeyboardBack=Tap(EKeys::Escape)||Tap(EKeys::Tab)||Tap(EKeys::G)||Tap(EKeys::I);
 auto Show=[&](){
  const auto& P=*F.P;
  Desk.Show(Draft.Id,P.VerseMK(Draft.Id),P.VerseChoice(Draft.Id),P.ReadOnly());
  Reader=F.P.Get();Notice.Reset();
 };
 if(!Desk.Open()){
  if(!Draft.Neutral||Back||KeyboardBack||F.Magic.Evolution.Reader.Get()!=F.P.Get())return false;
  if(!Contact&&!Tap(EKeys::J)&&(PadBlocked||!Draft.PadReady||!Tap(EKeys::Gamepad_Special_Left)))return false;
  Show();
  if(Desk.Open())FluxSound(F.GetWorld(),13);
  return true;
 }
 auto Close=[&](){
  Desk={};Notice.Reset();Reader.Reset();
  // Restore the exact underlying selection and unsaved rank draft.
  Draft.PadReady=false;Draft.Neutral=false;Draft.Move={};
  FluxSound(F.GetWorld(),13);
 };
 if(Reader.Get()!=F.P.Get()||Desk.Id!=Draft.Id||F.Magic.Evolution.Reader.Get()!=F.P.Get()){
  Close();return true;
 }
 if(F.P->VerseMK(Desk.Id)!=Desk.MK||Desk.Base!=F.P->VerseChoice(Desk.Id)||
    Desk.Locked!=F.P->ReadOnly()){
  Show();Notice=TEXT("School changed. Select again.");return true;
 }
 const bool Buttons=Held(EKeys::Gamepad_FaceButton_Bottom)||Held(EKeys::Gamepad_FaceButton_Left)||
  Held(EKeys::Gamepad_FaceButton_Right)||Held(EKeys::Gamepad_Special_Left)||Held(EKeys::Gamepad_Special_Right)||
  Held(EKeys::Gamepad_DPad_Up)||Held(EKeys::Gamepad_DPad_Down)||Held(EKeys::Gamepad_DPad_Left)||
  Held(EKeys::Gamepad_DPad_Right)||Held(EKeys::Gamepad_LeftShoulder)||Held(EKeys::Gamepad_RightShoulder);
 if(PadBlocked){Desk.PadReady=false;Desk.Stick={};}
 else if(!Buttons)Desk.PadReady=true;
 if(KeyboardBack||(Desk.PadReady&&Back)||V::Close.Hit(Mouse)){Close();return true;}
 if(!Desk.Neutral){
  Desk.Neutral=!(Desk.PadReady&&Buttons)&&!Held(EKeys::LeftMouseButton)&&!Held(EKeys::Enter)&&
    !Held(EKeys::SpaceBar)&&!Held(EKeys::R)&&!Held(EKeys::J);
  return true;
 }
 auto Pad=[&](FKey Key){return Desk.PadReady&&Tap(Key);};
 if(!Desk.PadReady)Accept=Tap(EKeys::Enter)||Tap(EKeys::SpaceBar);
 const int Axis=Desk.Stick.Read(F.PadFeel.MoveRaw.X,F.PadFeel.MoveRaw.Y,PadBlocked);
 const bool Next=Axis==-2||Axis==1||Tap(EKeys::Down)||Tap(EKeys::Right)||Pad(EKeys::Gamepad_DPad_Down)||
  Pad(EKeys::Gamepad_DPad_Right);
 const bool Previous=Axis==2||Axis==-1||Tap(EKeys::Up)||Tap(EKeys::Left)||Pad(EKeys::Gamepad_DPad_Up)||
  Pad(EKeys::Gamepad_DPad_Left);
 int Clicked=INDEX_NONE;
 for(int I=0;I<V::Kinds;++I)if(V::Row(I).Hit(Mouse)){Clicked=I;break;}
 if(Clicked>=0||Next||Previous){
  const bool Changed=Clicked>=0?Desk.Select(Clicked):Desk.Move(int(Next)-int(Previous));
  if(Changed){Notice.Reset();FluxSound(F.GetWorld(),13);}
  return true;
 }
 if(Pad(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::R)||V::Compare.Hit(Mouse)){
  if(Desk.CompareRanks()){Notice.Reset();FluxSound(F.GetWorld(),13);}
  return true;
 }
 if(!Accept&&!V::Apply.Hit(Mouse))return true;
 if(!Desk.CanApply()){
  Notice=Desk.Locked?FString(TEXT("Protected profile.")):Desk.Projected()?FString(TEXT("X / R returns to your rank.")):
   Desk.Future()?FString::Printf(TEXT("Requires school MK %d."),V::Need(Desk.Look)):FString(TEXT("Already equipped."));
  FluxSoundAtGain(F.GetWorld(),958,.14f);return true;
 }
 if(!F.P->SetVerse(Desk.Id,Desk.Look)){Show();return true;}
 Desk.Commit();
 // A previous version may still have been in flight when the player
 // paused. Swapping does not refresh mana, recovery or recast charges.
 Cancel(F,Desk.Id);
 F.Store();
 const bool Bound=F.P->SpellSlot(0)==Desk.Id||F.P->SpellSlot(1)==Desk.Id;
 Notice=F.SaveFail?TEXT("Applied. Save failed."):!Bound?TEXT("Bind the school in Spellbook."):
    F.Practice||F.Proof.Active?TEXT("Applied to practice only."):TEXT("Applied to this school.");
 FluxSound(F.GetWorld(),17);return true;
}
#endif
