#include "CaravanGuide.h"
#include "Field.h"
#include "CaravanRules.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

int32 FCaravanGuide::Present(const AField& F)
{
 for(const FHostile& B:F.Bots)
  if(Caravan::Valid(B.Caravan.Kind)&&B.HP>0)return B.Caravan.Kind;
 return 0;
}

bool FCaravanGuide::District(const AField& F)
{
 return F.Trek.Mode(F)&&F.P->Wave>=5&&F.Trek.Room==F.P->Wave&&Driftbound::Step(F.P->Wave)!=3&&
  !F.Vigil.Active&&!F.Summit.Active()&&!F.Dungeon.Active()&&!F.Lantern.Active()&&!F.Estuary.Active()&&
  !F.Opera.Active()&&!F.Passage.Active()&&!F.Redoubt.Active();
}

void FCaravanGuide::Show(AField& F,APlayerController& PC,EPage From)
{
 Page=From;
 const int32 Appeared=Present(F);
 const int Slot=From==EPage::Field&&(F.Convoy.Offered&1)?1:0;
 Pick=Appeared?Appeared:District(F)?Caravan::KindFor(uint32(F.P->CampaignSeed),F.P->Wave,Slot):Caravan::Tollhorn;
 Neutral=Stick=false;
 Pull={};
 F.Quick.Fence(F,PC);
 F.PadFeel.Exit(F,PC);
 F.Trek.Repeat=0;F.Trek.RepeatTime=0;
 FluxSound(F.GetWorld(),13);
}

bool FCaravanGuide::FromBoard(AField& F,APlayerController& PC)
{
 // Called from the foreground contract sheet only. A carried trigger
 // cannot open this page when returning from a different menu.
 const bool Rest=F.Trek.Neutral&&!F.Rejoin.BlockPad&&!F.PadFeel.BlockRight;
 const bool Requested=Pull.Rising(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis),
  PC.IsInputKeyDown(EKeys::Gamepad_RightTrigger),false,Rest);
 if(!F.Trek.Neutral||(!Requested&&!PC.WasInputKeyJustPressed(EKeys::H)))return false;
 // H or RT with a simultaneous confirm must never pay or sign anything.
 Show(F,PC,EPage::Contract);
 return true;
}

bool FCaravanGuide::FromField(AField& F,APlayerController& PC)
{
 if(!F.Trek.Mode(F)||!F.Dossier.Active||!F.Dossier.Available(F))return false;
 if(!PC.WasInputKeyJustPressed(EKeys::H)&&(F.Rejoin.BlockPad||
    !PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top)))return false;
 Show(F,PC,EPage::Field);
 return true;
}

bool FCaravanGuide::Input(AField& F,APlayerController& PC)
{
 if(!Open())return false;
 const bool AtMap=Page==EPage::Field;
 if(!F.Trek.Mode(F)||(AtMap?(!F.Dossier.Active||!F.Dossier.Available(F)):!F.Trek.Choosing(F))){
  *this={};return true;
 }
 auto Tap=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
 auto Pad=[&](FKey Key){return !F.Rejoin.BlockPad&&Tap(Key);};
 auto Held=[&](FKey Key){return PC.IsInputKeyDown(Key);};
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_FaceButton_Right)&&!Held(EKeys::Escape)&&!Held(EKeys::Gamepad_FaceButton_Bottom)&&
   !Held(EKeys::Enter)&&!Held(EKeys::SpaceBar)&&!Held(EKeys::Gamepad_Special_Right)&&!Held(EKeys::H)&&
   !Held(EKeys::Gamepad_FaceButton_Top)&&!Held(EKeys::Gamepad_DPad_Left)&&!Held(EKeys::Gamepad_DPad_Right)&&
   !Held(EKeys::Gamepad_RightShoulder)&&!Held(EKeys::Gamepad_LeftShoulder);
  return true;
 }
 const bool End=Pad(EKeys::Gamepad_Special_Right)||Tap(EKeys::Tab)||Tap(EKeys::M);
 if(End||Pad(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Escape)||Tap(EKeys::H)||
    (AtMap&&Pad(EKeys::Gamepad_FaceButton_Top))){
  if(!AtMap){
   F.Trek.Neutral=F.Trek.StickReady=false;
   F.Trek.Wake.Pointer.Fence();
  }else if(End){
   F.Dossier.Active=false;
   F.Chart=F.Menu=false;
  }
  F.Quick.Fence(F,PC);
  F.PadFeel.Exit(F,PC);
  FluxSound(F.GetWorld(),13);
  *this={};return true;
 }
 const float X=F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 if(FMath::Abs(X)<.34f)Stick=true;
 const bool Left=Tap(EKeys::Left)||Tap(EKeys::A)||Pad(EKeys::Gamepad_DPad_Left)||Pad(EKeys::Gamepad_LeftShoulder)||(Stick&&X<-.65f);
 const bool Right=Tap(EKeys::Right)||Tap(EKeys::D)||Pad(EKeys::Gamepad_DPad_Right)||Pad(EKeys::Gamepad_RightShoulder)||(Stick&&X>.65f);
 if(Left||Right)Stick=false;
 if(Left!=Right){
  Pick=1+(Pick+2+(Right?1:-1))%3;
  FluxSound(F.GetWorld(),13);
 }
 return true;
}
