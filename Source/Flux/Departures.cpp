#include "Departures.h"
#include "Wayfinder.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

namespace Departure
{
static FPulse ReadButtons(APlayerController& PC)
{
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 FPulse P;
 P.Up=Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::W);
 P.Down=Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::S);
 P.Left=Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::A);
 P.Right=Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::D);
 P.Prev=Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q);
 P.Next=Tap(EKeys::Gamepad_RightShoulder,EKeys::E);
 P.Confirm=Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter);
 P.Help=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::F);
 P.Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Tap(EKeys::Gamepad_Special_Right,EKeys::M);
 P.Other=Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R)||Tap(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||
         Tap(EKeys::Gamepad_LeftThumbstick,EKeys::T)||Tap(EKeys::Gamepad_RightThumbstick,EKeys::G);
 P.X=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 P.Y=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 for(const auto& K:{EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar,EKeys::Enter,EKeys::Gamepad_FaceButton_Right,
    EKeys::Escape,EKeys::Gamepad_FaceButton_Top,EKeys::F,EKeys::C,EKeys::Gamepad_FaceButton_Left,EKeys::R,
    EKeys::Gamepad_LeftShoulder,EKeys::Q,EKeys::Gamepad_RightShoulder,EKeys::E,EKeys::Gamepad_RightThumbstick,
    EKeys::G,EKeys::Gamepad_LeftThumbstick,EKeys::T,EKeys::Gamepad_Special_Left,EKeys::BackSpace,
    EKeys::Gamepad_Special_Right,EKeys::Tab,EKeys::M,EKeys::L}){
  if(PC.IsInputKeyDown(K)){P.Held=true;break;}
 }
 return P;
}
}

bool FDepartures::Request(const AField& F,APlayerController& PC,bool Allowed)
{
 // L works independently when a pad is resting on a trigger. Neither a
 // held trigger nor a reconnect can open this page without a neutral sample.
 const bool Key=PC.WasInputKeyJustPressed(EKeys::L);
 const bool Valid=Allowed&&!F.PadFeel.BlockLeft&&!F.Rejoin.LensBlocked&&!F.Rejoin.BlockPad;
 const bool Edge=Trigger.Rising(PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis),
   PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger)||PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftTrigger),
   false,Valid);
 return (Key&&Allowed)||Edge;
}

void FDepartures::Open(FWayfinder& Atlas,AField& F,APlayerController& PC)
{
 using namespace Departure;
 const int Page=Atlas.Focus.Row;
 const int At=Page==RouteCompass::Dungeon?Caverns:Page==RouteCompass::Summit?Summits:
  Page==RouteCompass::Scored?Scoring:Page==RouteCompass::Parcels?Rewards:Keeps;
 Nav.Start(At,Page==RouteCompass::Mastery,Atlas.Focus.Site,Atlas.Focus.PeakSite);
 Trigger={};Read(Atlas,F);
 if(Atlas.Focus.At(Atlas.Tip))Nav.Place=Pick;
 Atlas.Fence(F,PC);FluxSound(F.GetWorld(),13);
}

// Loadouts use the normal Crew screen while the junction is unsigned. Keep
// the selected contract, uncommitted reward and Atlas filters intact on exit.
bool FDepartures::Wardrobe(FWayfinder& Atlas,AField& F,APlayerController& PC)
{
 if(!F.Trek.Mode(F)||F.Story||!F.Ready||!F.Trek.Pending||!F.Menu||!F.HeroPage){
  Dressing=Release=false;Nav={};return false;
 }
 const auto P=Departure::ReadButtons(PC);
 if(!Release){
  if(!P.Confirm&&!P.Held&&!P.Back&&!P.Other&&!P.Help)Release=true;
  return true;
 }
 if(P.Confirm&&(P.Other||P.Help||PC.WasInputKeyJustPressed(EKeys::C))&&!P.Back)return true;
 const int Previous=F.P->Equipped;
 const float SwapBefore=F.Swap;
 F.Builds.Input(F,PC,P.Confirm);
 // The unsigned lobby cannot advance weapon animations. Finish only a
 // newly equipped kit's presentation swap, as at the end of Sector().
 if(!F.Builds.Active&&F.P->Equipped!=Previous&&SwapBefore<=0)F.Swap=0;
 if(F.Builds.Active)return true;
 F.Menu=F.HeroPage=false;Dressing=Release=false;
 const auto Was=Atlas.Focus;
 Atlas.Read(F);Atlas.Focus=Was;Atlas.Open=true;
 Read(Atlas,F);Nav.Barrier();Atlas.Fence(F,PC);
 return true;
}

void FDepartures::Input(FWayfinder& Atlas,AField& F,APlayerController& PC)
{
 using namespace Departure;
 const auto Buttons=ReadButtons(PC);
 const bool Shortcut=PC.WasInputKeyJustPressed(EKeys::R)||
   (!F.Rejoin.BlockPad&&PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left));
 const bool AtWatch=PC.WasInputKeyJustPressed(EKeys::T)||
   (!F.Rejoin.BlockPad&&PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick));
 if(Nav.Open&&!Nav.Help&&Nav.Neutral&&AtWatch&&!Shortcut&&!Buttons.Up&&!Buttons.Down&&!Buttons.Left&&!Buttons.Right&&
    !Buttons.Prev&&!Buttons.Next&&!Buttons.Help&&!Buttons.Confirm&&!Buttons.Back&&F.Trek.Choosing(F)&&
    F.P&&!F.Story&&!F.P->ReadOnly()&&!F.P->PeakAt&&SummitRules::Junction(*F.P)){
  Nav={};Trigger={};Atlas.Focus.Neutral=Atlas.Focus.Centered=false;
  F.Redoubt.Browse(F,PC);return;
 }
 if(Nav.Open&&!Nav.Help&&Nav.Neutral&&Shortcut&&!AtWatch&&!Buttons.Up&&!Buttons.Down&&!Buttons.Left&&!Buttons.Right&&
    !Buttons.Prev&&!Buttons.Next&&!Buttons.Help&&!Buttons.Confirm&&!Buttons.Back&&F.Trek.Choosing(F)&&
    F.P&&!F.Story&&!F.P->ReadOnly()&&!F.P->PeakAt&&SummitRules::Junction(*F.P)){
  Nav={};Trigger={};Atlas.Focus.Neutral=Atlas.Focus.Centered=false;
  F.Passage.Browse(F,PC);return;
 }
 const auto Reply=Nav.Input(Buttons);
 if(Reply==EAction::Stay)return;
 if(Reply!=EAction::Go){
  if(Reply==EAction::Return){
   Trigger={};Atlas.Focus.Centered=Atlas.Focus.Neutral=false;Atlas.Fence(F,PC);
  }else if(Reply==EAction::Cycle)Read(Atlas,F);
  FluxSound(F.GetWorld(),13);return;
 }
 if(F.P->ReadOnly()){Nav.Barrier();FluxSound(F.GetWorld(),13);return;}
 if(Nav.Place==Builds){
  Atlas.Fence(F,PC);Nav.Barrier();
  F.HeroPage=F.Menu=true;
  F.Builds.Open(F);
  Dressing=F.Builds.Active;Release=false;
  if(!Dressing)F.HeroPage=F.Menu=false;
  FluxSound(F.GetWorld(),13);return;
 }
 const int At=Nav.Place,Slot=Nav.Slot[At];
 Nav={};Trigger={};Atlas.Focus.Neutral=Atlas.Focus.Centered=false;
 // Never sign, launch or claim in this layer. The owning menu gets a
 // fresh release fence and the next frame, as with its original shortcut.
 switch(At){
 case Lantern:F.Lantern.Browse(F,PC);return;
 case Wetlands:F.Estuary.Browse(F,PC);return;
 case Theatre:F.Opera.Browse(F,PC);return;
 default:break;
 }
 Atlas.Open=false;
 switch(At){
 case Keeps:
  F.Trek.Lane=Slot?Driftbound::Temper:Driftbound::Collection;
  Atlas.Fence(F,PC);FluxSound(F.GetWorld(),13);break;
 case Caverns:F.Dungeon.Browse(F,PC,Slot);break;
 case Summits:F.Summit.Browse(F,PC,Slot);break;
 case Scoring:F.Vigil.Browse(F,PC);break;
 case Rewards:F.Zenith.Browse(F,PC);break;
 default:Atlas.Open=true;Atlas.Fence(F,PC);break;
 }
}
