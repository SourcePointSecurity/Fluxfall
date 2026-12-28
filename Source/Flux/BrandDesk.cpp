#include "BossBrands.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

bool FBossBrands::CanView(const AField& F)
{
 return F.P&&F.Ready&&F.Menu&&!F.Tree&&!F.Practice&&!F.Proof.Active&&!F.Proof.Leaving&&
  !F.Dead&&!F.Clear&&!F.Settings&&F.Wait<=0&&F.ForgeRow>=0&&F.P->Owned.IsValidIndex(F.Cursor);
}

void FBossBrands::Open(AField& F,APlayerController& PC,int32 Id)
{
 if(!CanView(F)||F.P->Owned[F.Cursor]!=Id||!F.P->HuntFitted.IsValidIndex(Id))return;
 Active=true;Viewing=Id;Neutral=Centered=false;
 Selected=Worn(*F.P,Id);
 if(!Selected)Selected=Tier(*F.P,2)&&!Tier(*F.P,1)?2:1;
 Toast.Reset();ToastUntil=0;
 F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);
 FluxSoundAtGain(F.GetWorld(),844,.47f);
}
void FBossBrands::Leave(AField& F,APlayerController& PC)
{
 F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);
 F.Firing=false;F.PadFeel.TriggerHeld=false;
 Active=false;Neutral=Centered=false;Viewing=INDEX_NONE;
 Toast.Reset();ToastUntil=0;
 FluxSoundAtGain(F.GetWorld(),820,.41f);
}
void FBossBrands::Apply(AField& F,int Kind)
{
 if(!CanView(F)||!Active||F.P->Owned[F.Cursor]!=Viewing||!F.P->HuntFitted.IsValidIndex(Viewing))return;
 auto& P=*F.P;
 ToastUntil=F.Clock+2.5f;
 if(P.ReadOnly()||F.Story||F.Showcase){Toast=TEXT("Read only. This equipment cannot be changed.");return;}
 if(Kind&&!Tier(P,Kind)){
  Toast=Kind==1?TEXT("Defeat Furnaceback to unlock Kilnheart."):TEXT("Defeat Rayvolt to unlock Stormwake.");
  FluxSoundAtGain(F.GetWorld(),832,.55f);return;
 }
 if(Worn(P,Viewing)==Kind){
  Toast=Kind?TEXT("Already fitted to this weapon."):TEXT("The socket is already empty.");return;
 }
 P.HuntFitted[Viewing]=uint8(Kind);
 if(Viewing==P.Equipped)Bind(F);
 F.Store();
 Toast=Kind?FString::Printf(TEXT("%s fitted to %s."),Name(Kind),P.Gun(Viewing).Name):TEXT("Removed. The brand stays in your collection.");
 if(F.SaveFail)Toast=TEXT("Changed for this session. Save failed. Check disk space.");
 FluxSoundAtGain(F.GetWorld(),Kind==1?825:Kind==2?847:820,.46f);
}

void FBossBrands::Input(AField& F,APlayerController& PC,bool Accept)
{
 if(!CanView(F)||F.P->Owned[F.Cursor]!=Viewing||!HuntBrand::Valid(Selected)){Leave(F,PC);return;}
 auto Held=[&](FKey Key){return PC.IsInputKeyDown(Key);};
 auto Tap=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
 auto Pad=[&](FKey Key){return !F.Rejoin.BlockPad&&Tap(Key);};
 auto Click=[&](float X,float Y,float W,float H){return F.Pointer.Hit(X,Y,W,H);};
 const float Axis=F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 if(!Neutral){
  Neutral=!Held(EKeys::Gamepad_FaceButton_Bottom)&&!Held(EKeys::SpaceBar)&&!Held(EKeys::Enter)&&
   !Held(EKeys::Gamepad_FaceButton_Right)&&!Held(EKeys::Escape)&&!Held(EKeys::Gamepad_FaceButton_Left)&&
   !Held(EKeys::R)&&!Held(EKeys::P)&&!Held(EKeys::Tab)&&!Held(EKeys::Gamepad_Special_Right)&&!Held(EKeys::LeftMouseButton);
  return;
 }
 if(Pad(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Escape)||Tap(EKeys::P)||Tap(EKeys::Tab)||
    Pad(EKeys::Gamepad_Special_Right)||Tap(EKeys::RightMouseButton)||Click(1008,636,228,55)){
  Leave(F,PC);return;
 }
 if(FMath::Abs(Axis)<.28f)Centered=true;
 const bool Left=Tap(EKeys::Left)||Tap(EKeys::A)||Tap(EKeys::Q)||Pad(EKeys::Gamepad_DPad_Left)||
   Pad(EKeys::Gamepad_LeftShoulder)||(Centered&&Axis<-.65f);
 const bool Right=Tap(EKeys::Right)||Tap(EKeys::D)||Tap(EKeys::E)||Pad(EKeys::Gamepad_DPad_Right)||
   Pad(EKeys::Gamepad_RightShoulder)||(Centered&&Axis>.65f);
 const bool First=Click(44,134,586,425),Second=Click(650,134,586,425);
 if(First||Second||Left!=Right){
  Centered=false;Toast.Reset();
  Selected=First?1:Second?2:3-Selected;
  FluxSoundAtGain(F.GetWorld(),Selected==1?832:842,.56f);
  return;
 }
 const bool Remove=Tap(EKeys::R)||Pad(EKeys::Gamepad_FaceButton_Left)||Click(311,636,215,55);
 const bool Attach=Accept||Click(44,636,254,55);
 if(Remove!=Attach){Apply(F,Attach?Selected:0);Neutral=false;}
}
