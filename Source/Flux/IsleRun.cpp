#include "IsleRun.h"
#include "Field.h"
#include "SummitRules.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

namespace BrassIsles
{
 bool FRun::Offer(const AField& F)const
 {
  return F.Trek.Choosing(F)&&!F.Story&&!F.Vigil.Active&&!F.Vigil.SelectedTier()&&
   !F.P->PeakAt&&SummitRules::Junction(*F.P)&&!F.Dungeon.Open&&!F.Summit.Open&&!F.Zenith.Open&&
   !F.Vigil.Open&&!F.Trek.Hunts.Open()&&!F.Trek.Routes.Open&&!F.Trek.Reserve.Open&&
   !F.Redoubt.Board&&!F.Estuary.Board&&!F.Passage.Board&&!F.Opera.Board&&!F.Lantern.Reading;
 }
 void FRun::Bind(AField& F)
 {
  Heart.Unseat();
  *this=FRun{};
  if(!F.Trek.Mode(F)||F.Story||F.Vigil.Active||F.Summit.Active()||F.Dungeon.Active()||
     F.Lantern.Active()||F.Estuary.Active()||F.Opera.Active()||F.Aviary.Active()||F.Passage.Active()||F.Redoubt.Active())return;
  auto& P=*F.P;
  auto& Old=P.Isles;
  if(Old.PaidWave<0||Old.PaidWave>P.Wave)Old.PaidWave=0;
  Old.Captures=FMath::Clamp(Old.Captures,0,Old.PaidWave);
  if(Old.Pin<0||Old.Pin>=P.GunCount())Old.Pin=-1;
  Old.Seen&=4095;Old.Breaks=FMath::Max(0,Old.Breaks);
  Old.Flawless=FMath::Clamp(Old.Flawless,0,Old.Captures);
  if(!GuardianHeart::Allowed(Old.Tokens,Old.Heart))Old.Heart=0;
  Heart.Bind(F);
  if(Ready(P,Old.Track,Old.Target)){
   Track=Old.Track;Target=Old.Target;
   if(!F.Trek.Pending&&Booked(P)){
    Selected=true;Chart=Here(P);
    if(Active())F.BossType=Body[Kind()];
   }
  }
 }

 void FRun::Sign(AField& F,bool Scored)
 {
  if(!F.P||!F.Trek.Mode(F)||Driftbound::Step(F.P->Wave)||!Driftbound::Signed(*F.P))return;
  auto& Save=F.P->Isles;
  Save.Hall=0;
  if(Scored||!Selected||!Ready(*F.P,Track,Target)){Selected=false;return;}
  Save.Hall=Driftbound::Hall(F.P->Wave);
  Save.Track=Track;Save.Target=Target;
 }

 void FRun::Choose(const UFluxSave& P,int Row)
 {
  if(Row<Gun||Row>Book)return;
  PickTrack=Row;
  if(Row==Track&&Ready(P,Row,Target)){PickTarget=Target;return;}
  if(Row==Gun)PickTarget=Arsenal.IsEmpty()?P.Equipped:Arsenal[0];
  if(Row==Coat){
   int Helmet=P.Attire.At(0);
   PickTarget=Helmet<0?0:FluxAttire::Set(Helmet);
  }
  if(Row==Steel)PickTarget=EdgeLaw::Family(P.Edges.Worn());
  if(Row==Book)PickTarget=P.SpellSlot(0);
 }
 void FRun::Step(int By)
 {
  if(!By)return;
  if(PickTrack!=Gun){
   const int Limit=PickTrack==Steel?EdgeLaw::Families:PickTrack==Coat?FluxAttire::Cuts:8;
   PickTarget=(PickTarget+Limit+(By>0?1:-1))%Limit;return;
  }
  if(Arsenal.IsEmpty())return;
  const int At=FMath::Max(0,Arsenal.Find(PickTarget)),N=Arsenal.Num();
  PickTarget=Arsenal[(At+N+By%N)%N];
 }

 bool FRun::Board(AField& F,APlayerController& PC)
 {
  if(!Offer(F)){Centered=false;return false;}
  const float Tilt=FMath::Abs(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY));
  const float Sweep=FMath::Abs(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX));
  const bool Wake=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.4f||PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger);
  const bool Stick=Centered&&Tilt>.78f&&!Wake&&Sweep<.38f&&!F.PadFeel.BlockLook;
  if(Tilt<.28f&&Sweep<.28f&&!Wake)Centered=true;
  else if(Tilt>.56f||Sweep>.56f||Wake)Centered=false;
  if(!Stick&&!PC.WasInputKeyJustPressed(EKeys::I)&&!F.Pointer.Hit(301,8,205,31))return false;
  const auto& P=*F.P;
  // A stable two-pass list favors new guns and still lets a player improve
  // their favorite. Its order never depends on a 64-bit family mask.
  Arsenal.Reset();
  for(int Pass=0;Pass<2;++Pass)for(int Id=0;Id<P.GunCount();++Id)
   if(P.Owned.Contains(Id)==(Pass==1)&&Ready(P,Gun,Id))Arsenal.Add(Id);
  Choose(P,Track);
  Open=true;Neutral=Centered=false;Clock=Repeat=0;Held=0;
  F.Trek.Leave(F,PC);F.Trek.Neutral=false;F.Trek.Repeat=0;
  FluxSoundAtGain(F.GetWorld(),13,.55f);
  return true;
 }
 bool FRun::Input(AField& F,APlayerController& PC,float Dt)
 {
  if(!Open)return false;
  if(!Offer(F)){Open=Reliquary.Open=Finder.Open=false;return true;}
  if(Finder.Open){Finder.Read(F,PC,Dt);return true;}
  if(Reliquary.Open)return Reliquary.Read(F,PC,Dt);
  const auto& P=*F.P;
  Clock+=Dt;
  auto Press=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
  const bool Down=PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom)||PC.IsInputKeyDown(EKeys::Enter)||
    PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Right)||PC.IsInputKeyDown(EKeys::Escape)||
    PC.IsInputKeyDown(EKeys::SpaceBar)||PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Left)||
    PC.IsInputKeyDown(EKeys::LeftMouseButton);
  if(!Neutral){
   Neutral=!Down&&!PC.IsInputKeyDown(EKeys::I)&&!F.Pointer.Pressed&&
    FMath::Abs(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY))<.35f;
   return true;
  }
  auto Hit=[&](float X,float Y,float W,float H){return F.Pointer.Hit(X,Y,W,H);};
  if(PickTrack==Gun&&(Press(EKeys::Gamepad_LeftThumbstick)||Press(EKeys::G)||Hit(989,517,200,38))){
   Finder.Show(P,PickTarget);Held=0;Neutral=false;FluxSound(F.GetWorld(),13);return true;
  }
  if(Press(EKeys::Gamepad_RightThumbstick)||Press(EKeys::R)||Hit(60,553,680,51)){
   Reliquary.Show(P);Held=0;Neutral=false;FluxSound(F.GetWorld(),13);return true;
  }
  const bool Cancel=Press(EKeys::Gamepad_FaceButton_Right)||Press(EKeys::Escape)||Hit(932,624,273,58);
  const bool Off=Press(EKeys::Gamepad_FaceButton_Left)||Press(EKeys::X)||Hit(541,624,371,58);
  const bool Enable=Press(EKeys::Gamepad_FaceButton_Bottom)||Press(EKeys::SpaceBar)||Press(EKeys::Enter)||Hit(60,624,461,58);
  if(Cancel||Off||Enable){
   if(!Cancel&&Off)Selected=false;
   else if(!Cancel&&Ready(P,PickTrack,PickTarget)){
    Track=PickTrack;Target=PickTarget;Selected=true;
   }else if(!Cancel)return true;
   Neutral=Open=Centered=false;F.Trek.Neutral=false;
   F.Trek.Leave(F,PC);F.Trek.Wake.Pointer.Fence();
   FluxSoundAtGain(F.GetWorld(),13,.56f);
   return true;
  }
  const bool Left=Press(EKeys::Gamepad_DPad_Left)||Press(EKeys::Left)||Press(EKeys::A);
  const bool Right=Press(EKeys::Gamepad_DPad_Right)||Press(EKeys::Right)||Press(EKeys::D);
  for(int I=0;I<4;I++)if(Hit(781+I*106,214,100,45)){
   Choose(P,I);FluxSound(F.GetWorld(),13);return true;
  }
  if(Left!=Right){
   Choose(P,(PickTrack+Tracks+(Right?1:-1))%Tracks);Held=0;
   FluxSoundAtGain(F.GetWorld(),13,.44f);return true;
  }
  if(PickTrack==Gun&&Ready(P,Gun,P.Equipped)&&(Press(EKeys::Gamepad_FaceButton_Top)||Press(EKeys::F)||Hit(791,517,190,38))){
   PickTarget=P.Equipped;FluxSoundAtGain(F.GetWorld(),13,.44f);return true;
  }
  const bool Up=Press(EKeys::Gamepad_DPad_Up)||Press(EKeys::Up)||Press(EKeys::W)||Press(EKeys::MouseScrollUp);
  const bool Below=Press(EKeys::Gamepad_DPad_Down)||Press(EKeys::Down)||Press(EKeys::S)||Press(EKeys::MouseScrollDown);
  const bool Prev=Press(EKeys::Gamepad_LeftShoulder)||Press(EKeys::Q)||Hit(778,301,53,64);
  const bool Next=Press(EKeys::Gamepad_RightShoulder)||Press(EKeys::E)||Hit(1152,301,53,64);
  const int HeldStep=int(PC.IsInputKeyDown(EKeys::Gamepad_RightShoulder)||PC.IsInputKeyDown(EKeys::E))-
   int(PC.IsInputKeyDown(EKeys::Gamepad_LeftShoulder)||PC.IsInputKeyDown(EKeys::Q));
  if(Held!=HeldStep)Held=0;
  Repeat-=Dt;
  if(Up!=Below||Prev!=Next||(Held&&Repeat<=0)){
   const int Shift=Up!=Below?(Below?10:-10):Prev!=Next?(Next?1:-1):Held;
   if(Prev!=Next){Held=HeldStep;Repeat=.365f;}else Repeat=.092f;
   Step(Shift);FluxSoundAtGain(F.GetWorld(),13,.34f);
  }
  return true;
 }
 FString FRun::Aim(const AField& F)const
 {
  if(!F.P||!Active())return {};
  if(!Receipt.IsEmpty())return Receipt;
  return FString::Printf(TEXT("%s   /   %s"),*Boss(),*TargetName(*F.P,Track,Target));
 }
}
