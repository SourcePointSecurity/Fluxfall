#include "OperatorReels.h"
#include "Field.h"
#include "Hero.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

namespace OperatorCards
{
 FString Role(int Hero){return ANSI_TO_TCHAR(Note(Hero).Role);}
 FString Tip(int Hero){return ANSI_TO_TCHAR(Note(Hero).Tip);}
 bool Watch(AField& F,APlayerController& PC,FSentinel& Trigger,int Hero,
            bool AtTitle,int Focus,bool Style)
 {
  const FZone Z=AtTitle?DeckClip:CrewClip;
  // Crew reserves both triggers for combat. Disarm until LT itself
  // returns to neutral, even if the player releases RT first.
  const bool RightDown=!AtTitle&&(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.45f||
   PC.IsInputKeyDown(EKeys::Gamepad_RightTrigger)||PC.WasInputKeyJustPressed(EKeys::Gamepad_RightTrigger));
  const bool Pad=Trigger.Fire(PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis),
   PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger)||PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftTrigger),
   F.Rejoin.BlockPad||F.PadFeel.BlockLeft||RightDown);
  if(!Crew::Valid(Hero)||(!Pad&&!PC.WasInputKeyJustPressed(EKeys::J)&&!F.Pointer.Hit(Z.X,Z.Y,Z.W,Z.H)))return false;
  Trigger.Armed=false;
  const FString Title=FString::Printf(TEXT("%s    /    %s"),Crew::Name(Hero),Crew::Power(Hero));
  FString Hint=FString(TEXT("D-pad down or Z. "))+Tip(Hero);
  if(F.P&&Crew::NodeValid(Focus)){
   const FString Talent=Crew::Training(Crew::Preview(*F.P,Hero),Focus,Style);
   if(!Talent.IsEmpty())Hint+=FString(TEXT("   "))+Talent;
  }
  F.Reel.Open(F,FReel::Hero(Hero),Title,Hint);
  return true;
 }

 void Preview(AFluxHUD& HUD,UCanvas& Canvas,AField& F,int Hero,bool AtTitle)
 {
  if(!Crew::Valid(Hero))return;
  const FZone Z=AtTitle?DeckClip:CrewClip;
  const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
  const float Left=(Canvas.SizeX-1280*U)*.5f+Z.X*U,Top=(Canvas.SizeY-720*U)*.5f+Z.Y*U;
  const float W=Z.W*U,Picture=W*9.f/16.f,H=Z.H*U;
  const auto Tint=Crew::Color(Hero);
  const FLinearColor Ink(.004f,.012f,.021f),White(.95f,.98f,1.f),Panel(.023f,.052f,.079f);
  const bool Hot=F.Pointer.Over(Z.X,Z.Y,Z.W,Z.H);
  HUD.DrawRect(Hot?Tint:Panel,Left-U,Top-U,W+2*U,H+2*U);
  if(!F.Reel.Draw(HUD,Canvas,F,FReel::Hero(Hero),Left,Top,W)){
   // A missing optional clip still leaves a legible, correctly matched card.
   HUD.DrawRect(Ink,Left,Top,W,Picture);
   if(auto* Pic=Crew::Picture(Hero)){
    const float Crop=.55f;
    HUD.DrawTexture(Pic,Left,Top,W,Picture,0,.09f,1,Crop);
    HUD.DrawRect(FLinearColor(.003f,.009f,.018f,.5f),Left,Top,W,Picture);
   }
   FluxText(&Canvas,Crew::Power(Hero),Left+W*.5f,Top+Picture*.5f-11*U,22*U,White,true);
  }
  HUD.DrawRect(Hot?Tint:Ink,Left,Top+Picture,W,H-Picture);
  HUD.DrawRect(Tint,Left,Top+Picture,3*U,H-Picture);
  const float X=Left+20*U,Y=Top+(Picture+H)*.5f;
  const auto TextColor=Hot?Ink:Tint;
  HUD.DrawLine(X-3*U,Y-5*U,X+4*U,Y,TextColor,2*U);
  HUD.DrawLine(X+4*U,Y,X-3*U,Y+5*U,TextColor,2*U);
  HUD.DrawLine(X-3*U,Y+5*U,X-3*U,Y-5*U,TextColor,2*U);
  FluxText(&Canvas,AtTitle?TEXT("LT / J   Watch power"):TEXT("LT / J    Watch power"),Left+W*.5f+9*U,Y-9*U,17*U,Hot?Ink:White,true);
 }
}
