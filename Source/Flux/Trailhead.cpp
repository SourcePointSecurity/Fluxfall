#include "Trailhead.h"
#include "Field.h"
#include "Wayfinder.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

bool FTrailhead::Available(const AField& F)
{
 return F.Trek.Choosing(F)&&!F.Story&&!F.P->ReadOnly()&&F.P->CampaignSeed>0&&
  !F.P->PeakAt&&SummitRules::Junction(*F.P)&&!F.Dungeon.Active()&&!F.Summit.Active();
}

bool FTrailhead::Current(const AField& F)const
{
 return F.P&&Owner.Get()==F.P.Get()&&Seed==F.P->CampaignSeed&&Sector==F.P->Wave&&Available(F);
}

void FTrailhead::Close(FWayfinder& Atlas,AField& F,APlayerController& PC)
{
 *this={};
 Atlas.Focus.Neutral=Atlas.Focus.Centered=false;
 Atlas.Hub.Trigger={};Atlas.Fence(F,PC);
 FluxSound(F.GetWorld(),13);
}

bool FTrailhead::Restore(FWayfinder& Atlas,AField& F,APlayerController& PC)
{
 if(!Waiting)return false;
 if(!Current(F)){*this={};return false;}
 // Each desk processes its own Back button, including nested confirmation
 // pages. Only return after the desk has actually closed at this junction.
 if(F.Vigil.Open){
  // Applying a tier intentionally continues to the contract desk. Back or
  // the scoring shortcut returns to the list without setting a tier.
  Return=PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)||PC.WasInputKeyJustPressed(EKeys::Escape)||
    PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick)||PC.WasInputKeyJustPressed(EKeys::C);
  return false;
 }
 if(F.Dungeon.Open||F.Summit.Open||F.Zenith.Open||F.Lantern.Reading||F.Passage.Board||
  F.Redoubt.Board||F.Estuary.Board||F.Opera.Board)return false;
 if(!Return){*this={};return false;}
 const auto Old=Atlas.Focus;
 Atlas.Read(F);Atlas.Focus=Old;Atlas.Open=true;
 // Redoubt and Passages normally reopen Departures when dismissed.
 Atlas.Hub.Nav={};Atlas.Notes.Hide();
 Atlas.Focus.Neutral=Atlas.Focus.Centered=false;
 Atlas.Hub.Trigger={};Atlas.Fence(F,PC);
 const auto Was=List.Row[Cursor.Row];
 Build(Atlas,F);
 const int Again=List.Find(Was);
 Cursor={};Cursor.Row=Again>=0?Again:0;
 Open=true;Waiting=false;Gate={};
 return true;
}

void FTrailhead::Visit(FWayfinder& Atlas,AField& F,APlayerController& PC)
{
 // The list can only inspect. Existing desks provide all the usual neutral
 // fences, confirmations, scoring, storage and travel.
 const auto Chosen=List.Row[Cursor.Row];
 const auto Focus=Atlas.Focus;
 Atlas.Read(F);Atlas.Focus=Focus;
 Build(Atlas,F);
 const int Live=List.Find(Chosen);
 if(Live<0){Cursor={};return;}
 Cursor.Row=Live;Open=false;Waiting=Return=true;
 Atlas.Open=false;Atlas.Focus.Neutral=Atlas.Focus.Centered=false;
 Atlas.Hub.Trigger={};Gate={};
 switch(Chosen.Route){
 case Confluence::Vault:F.Dungeon.Browse(F,PC,Chosen.Site);break;
 case Confluence::Peak:F.Summit.Browse(F,PC,Chosen.Site);break;
 case Confluence::Basin:F.Estuary.Browse(F,PC);break;
 case Confluence::Opera:F.Opera.Browse(F,PC);break;
 case Confluence::Wardrobe:F.Passage.Browse(F,PC);break;
 case Confluence::Beacon:F.Lantern.Browse(F,PC);break;
 case Confluence::Battery:F.Redoubt.Browse(F,PC);break;
 case Trailhead::Parcel:F.Zenith.Browse(F,PC);break;
 case Trailhead::Score:F.Vigil.Browse(F,PC);break;
 default:Atlas.Open=true;Close(Atlas,F,PC);break;
 }
}

bool FTrailhead::Input(FWayfinder& Atlas,AField& F,APlayerController& PC)
{
 if(Open&&!Current(F)){Close(Atlas,F,PC);return true;}
 if(!Open&&(!Atlas.Focus.Neutral||Atlas.Notes.Open()||!Available(F))){Gate={};return false;}
 const bool Valid=!F.Rejoin.BlockPad;
 auto Down=[&](FKey Key){return PC.IsInputKeyDown(Key)||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return (Valid&&Down(Pad))||Down(Key);};
 auto Tap=[&](FKey Pad,FKey Key){
  return (Valid&&PC.WasInputKeyJustPressed(Pad))||PC.WasInputKeyJustPressed(Key);
 };
 const float Left=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
 const float Right=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
 const bool Pull=Valid&&!F.PadFeel.BlockRight;
 // Entering this menu masks RT for combat. Still require its physical release here.
 const bool HeldRT=Valid&&(Down(EKeys::Gamepad_RightTrigger)||Right>=.18f);
 const bool HeldLT=Held(EKeys::Gamepad_LeftTrigger,EKeys::L)||(Valid&&Left>=.18f);
 Trailhead::FKeys K;
 K.X=Valid?PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX):0;
 K.Y=Valid?PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY):0;
 K.Up=Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::W);
 K.Down=Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::S);
 K.Accept=Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter);
 K.Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Tap(EKeys::Gamepad_Special_Right,EKeys::M);
 const bool Confirm=Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||Down(EKeys::Enter);
 const bool Nav=Held(EKeys::Gamepad_DPad_Up,EKeys::Up)||Down(EKeys::W)||
               Held(EKeys::Gamepad_DPad_Down,EKeys::Down)||Down(EKeys::S);
 const bool More=Held(EKeys::Gamepad_DPad_Left,EKeys::Left)||Down(EKeys::A)||
  Held(EKeys::Gamepad_DPad_Right,EKeys::Right)||Down(EKeys::D)||Held(EKeys::Gamepad_LeftShoulder,EKeys::Q)||
  Held(EKeys::Gamepad_RightShoulder,EKeys::E)||Held(EKeys::Gamepad_FaceButton_Left,EKeys::R)||
  Held(EKeys::Gamepad_FaceButton_Top,EKeys::F)||Held(EKeys::Gamepad_LeftThumbstick,EKeys::C)||
  Held(EKeys::Gamepad_RightThumbstick,EKeys::T)||Held(EKeys::Gamepad_Special_Left,EKeys::V)||HeldLT;
 if(!Open){
  const bool Ready=!Confirm&&!K.Back&&!Nav&&!More&&std::abs(K.X)<.34f&&std::abs(K.Y)<.34f;
  const bool Edge=Gate.Rising(Right,Down(EKeys::Gamepad_RightTrigger),false,Ready&&Pull);
  if(!Edge&&!(Ready&&PC.WasInputKeyJustPressed(EKeys::H)))return false;
  Atlas.Hub.Trigger={};Atlas.Focus.Neutral=Atlas.Focus.Centered=false;
  Gate={};Cursor={};Open=true;Owner=F.P.Get();Seed=F.P->CampaignSeed;Sector=F.P->Wave;
  Build(Atlas,F);Atlas.Fence(F,PC);FluxSound(F.GetWorld(),13);return true;
 }
 K.Other=More||HeldRT||Down(EKeys::H)||(Confirm&&!K.Accept)||(K.Accept&&Nav);
 K.Held=Confirm||Nav||Held(EKeys::Gamepad_Special_Right,EKeys::M)||Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 switch(Cursor.Read(K,List.Count)){
 case Trailhead::EMove::Return:Close(Atlas,F,PC);break;
 case Trailhead::EMove::Browse:FluxSound(F.GetWorld(),13);break;
 case Trailhead::EMove::Visit:Visit(Atlas,F,PC);break;
 default:break;
 }
 return true;
}
