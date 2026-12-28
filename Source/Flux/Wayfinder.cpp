#include "Wayfinder.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

RouteCompass::FSurvey FWayfinder::Profile(const UFluxSave& P,int Find)
{
 RouteCompass::FSurvey State;
 State.Sector=P.Wave;
 State.Journey=Rankbook::History(P);
 State.HaveFind=Find>=0&&Find<P.GunCount()&&!P.Owned.Contains(Find);
 for(int Z=0;Z<3;++Z){
  State.Accessible[Z]=FDungeonTrail::Available(P,Z);
  const int Wins=FDungeonTrail::Wins(P,Z);
  State.Stage[Z]=Wins>=2&&P.DungeonStage(Z)==2?2:Wins>0?1:0;
  if(const auto* At=FDungeonTrail::Checkpoint(P,Z))State.Room[Z]=At->Chamber+1;
  State.Wins[Z]=SummitRules::Wins(P,Z);
  State.Stars[Z]=SummitRules::Stars(P,Z);
 }
 return State;
}

void FWayfinder::Read(const AField& F)
{
 const auto& P=*F.P;
 Survey=Profile(P,F.Trek.Find);
 Hub.Gear=CompassDesk::Read(P);
 Focus={};Parcel={};
 if(Survey.Journey.Paid<Rankbook::Last)
  Parcel=Rankbook::Offer(P,Survey.Journey.First());
 int LastOpen=0;
 for(int Z=0;Z<3;++Z){
  Offers[Z]=FSummit::Suggest(P,Z);
  if(SummitRules::Unlocked(P.Wave,Z))LastOpen=Z;
 }
 const int FreshSite=RouteCompass::Vault(Survey,false);
 const int FirstPeak=RouteCompass::Peak(Survey,true);
 Focus.Site=FreshSite>=0?FreshSite:0;
 Focus.PeakSite=FirstPeak>=0?FirstPeak:LastOpen;
 for(int Z=0;Z<3;++Z)if(Survey.Room[Z]&&Survey.Accessible[Z]){Focus.Site=Z;break;}
 Tip=RouteCompass::Suggest(Survey);
 Focus.Go(Tip);
}

void FWayfinder::Fence(AField& F,APlayerController& PC)
{
 F.Trek.Leave(F,PC);
 F.Trek.Repeat=0;F.Trek.RepeatTime=0;
 F.Trek.Neutral=F.Trek.StickReady=false;
}

bool FWayfinder::Input(AField& F,APlayerController& PC)
{
 if(Finder.Waiting&&Finder.Restore(*this,F,PC))return true;
 if(Hub.Dressing&&Hub.Wardrobe(*this,F,PC))return true;
 if(!F.Trek.Choosing(F)||F.Story||F.Dungeon.Active()||F.Summit.Active()||F.Zenith.Open||
    F.Dungeon.Open||F.Summit.Open||F.Vigil.Open||F.P->PeakAt||!SummitRules::Junction(*F.P)){
  Crests={};
  if(!Finder.Waiting)Finder={};
  Hub.Trigger={};Hub.Nav={};Notes.Hide();Open=false;return false;
 }
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 const bool Toggle=Tap(EKeys::Gamepad_Special_Right,EKeys::M);
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 if(!Open){
  Crests={};Finder.Gate={};Hub.Trigger={};Hub.Nav={};Notes.Hide();
  if(!Toggle||Back||!F.Trek.Neutral)return false;
  Read(F);Open=true;
  Fence(F,PC);
  if(F.P->ConfluenceDial){
   F.P->ConfluenceDial=false;
   FluxSoundAtGain(F.GetWorld(),728,.25f);
  }else FluxSound(F.GetWorld(),13);
  return true;
 }
 if(Crests.Open){
  if(Crests.Input(F,PC)){
   Crests={};Focus.Neutral=Focus.Centered=false;
   Finder.Gate={};Hub.Trigger={};Fence(F,PC);
  }
  return true;
 }
 if(Hub.Nav.Open){Finder.Gate={};Hub.Input(*this,F,PC);return true;}
 if(Finder.Input(*this,F,PC))return true;
 if(Notes.Open()&&Back){
  Notes.Hide();Focus.Neutral=Focus.Centered=false;FluxSound(F.GetWorld(),13);return true;
 }
 if(Back||(Toggle&&Focus.Neutral)){
  Notes.Hide();
  Open=false;Fence(F,PC);FluxSound(F.GetWorld(),13);
  return true;
 }
 const bool Accept=Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter);
 const bool Other=Held(EKeys::Gamepad_Special_Left,EKeys::V)||Held(EKeys::Gamepad_LeftThumbstick,EKeys::C)||
  Held(EKeys::Gamepad_RightThumbstick,EKeys::T)||Held(EKeys::Gamepad_FaceButton_Left,EKeys::R);
 const bool Spare=!Other&&!Back&&!Toggle&&!Accept&&!Held(EKeys::Gamepad_LeftShoulder,EKeys::Q)&&
  !Held(EKeys::Gamepad_RightShoulder,EKeys::E)&&!Held(EKeys::Gamepad_FaceButton_Top,EKeys::F);
 const bool Depart=Hub.Request(F,PC,Spare&&Focus.Neutral&&!Notes.Open());
 if(!Focus.Neutral){
  Focus.Neutral=!Other&&!Held(EKeys::Gamepad_LeftShoulder,EKeys::Q)&&!Held(EKeys::Gamepad_RightShoulder,EKeys::E)&&!Accept&&!Held(EKeys::Gamepad_Special_Right,EKeys::M)&&
   !Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.IsInputKeyDown(EKeys::Enter)&&
   !Held(EKeys::Gamepad_FaceButton_Top,EKeys::F);
  return true;
 }
 if(!Notes.Open()&&!Accept&&Tap(EKeys::Gamepad_RightThumbstick,EKeys::T)){
  Crests.Begin(F,Focus.Row==RouteCompass::Mastery?Driftbound::Temper:
      Focus.Row==RouteCompass::Discovery?Driftbound::Collection:F.Trek.Lane);
  Focus.Neutral=Focus.Centered=false;Finder.Gate={};Hub.Trigger={};
  Fence(F,PC);FluxSound(F.GetWorld(),13);return true;
 }
 if(!Notes.Open()&&Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R)){
  F.Estuary.Browse(F,PC);return true;
 }
 if(Other)return true;
 if(!Notes.Open()&&Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q)){
  F.Lantern.Browse(F,PC);return true;
 }
 if(Tap(EKeys::Gamepad_RightShoulder,EKeys::E)){
  if(Notes.Open())Notes.Hide();else Notes.Read();
  Focus.Neutral=Focus.Centered=false;FluxSound(F.GetWorld(),13);return true;
 }
 if(!Notes.Open()&&Tap(EKeys::Gamepad_FaceButton_Top,EKeys::F)){
  Focus.Go(Tip);Focus.Centered=false;FluxSound(F.GetWorld(),13);return true;
 }
 if(Depart){Hub.Open(*this,F,PC);return true;}
 const bool Up=Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::W);
 const bool Down=Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::S);
 const bool Left=Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::A);
 const bool Right=Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::D);
 if((Left&&Right)||(Up&&Down))return true;
 if(Notes.Open()){
  if(Notes.Turn(int(Right)-int(Left),int(Down)-int(Up),PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX),
    PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY)))FluxSound(F.GetWorld(),13);
  return true;
 }
 if(Focus.Move(int(Right)-int(Left),int(Down)-int(Up),PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX),
   PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY))){
  FluxSound(F.GetWorld(),13);return true;
 }
 if(!Accept)return true;
 // Only open the destination. Its next frame must see a released accept
 // before processing a contract, a difficulty change or a claim.
 Open=false;
 switch(Focus.Row){
  case RouteCompass::Discovery:case RouteCompass::Mastery:
   F.Trek.Lane=Focus.Row==RouteCompass::Discovery?Driftbound::Collection:Driftbound::Temper;
   Fence(F,PC);FluxSound(F.GetWorld(),13);break;
  case RouteCompass::Dungeon:F.Dungeon.Browse(F,PC,Focus.Site);break;
  case RouteCompass::Summit:F.Summit.Browse(F,PC,Focus.PeakSite);break;
  case RouteCompass::Scored:F.Vigil.Browse(F,PC);break;
  case RouteCompass::Parcels:F.Zenith.Browse(F,PC);break;
  default:Fence(F,PC);break;
 }
 return true;
}
