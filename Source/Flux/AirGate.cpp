#include "AirGate.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace AirDoor
{
 void Fence(AField& F,APlayerController& PC)
 {
  F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);
  F.PadFeel.TriggerHeld=F.Firing=false;
  F.Stick=F.Drift=FVector2D::ZeroVector;
  F.GetCharacterMovement()->StopMovementImmediately();
 }
}

bool FAirGate::Enabled(const AField& F)
{
#if !UE_BUILD_SHIPPING
 if(F.Test||F.TrialMode||F.Showcase||F.Automation||GIsAutomationTesting)
  return F.Test&&F.TrialMode&&(FParse::Param(FCommandLine::Get(),TEXT("FluxAirGate"))||FParse::Param(FCommandLine::Get(),TEXT("FluxTraverse")));
#endif
 return !F.Showcase;
}

bool FAirGate::Same(const AField& F)const
{
 return F.P&&Profile.Get()==F.P.Get()&&F.P->CampaignSeed==Seed&&F.P->Wave==Wave;
}

void FAirGate::Start(AField& F,EView Page)
{
 View=Page;Open=true;Opened=F.Clock;Neutral=false;
 if(Page==EView::Brief){
  Profile=F.P.Get();Seed=F.P->CampaignSeed;Wave=F.P->Wave;
  Gift={};
 }
 if(auto* PC=Cast<APlayerController>(F.GetController()))AirDoor::Fence(F,*PC);
 FluxSoundAtGain(F.GetWorld(),Page==EView::Prize?799:796,.61f);
}

void FAirGate::Restored(AField& F,bool Victory,bool Unavailable)
{
 if(Unavailable||!Enabled(F)||!Same(F)||!F.Ready||F.Aviary.Active())return;
 if(Victory&&Gift.Weapon>=0&&F.P->MoonsailWave==Wave)Start(F,EView::Prize);
 else if(!Victory&&F.Aviary.Eligible(F))Start(F,EView::Retry);
}

bool FAirGate::Input(AField& F,APlayerController& PC)
{
 if(!Open){
  // Only at deployment. Remember a skip across deaths and returns on this profile.
  if(F.Age>.05f||F.Wait>0||!F.Ready||!F.P||F.Menu||F.Dead||F.Clear||
     F.Aviary.Active()||Same(F)||!F.Aviary.Eligible(F)||!Enabled(F))return false;
  Start(F,EView::Brief);
  return true;
 }
 if(!Same(F)||!F.Ready||F.Menu||F.Dead||F.Clear||F.Aviary.Active()||
    (View!=EView::Prize&&!F.Aviary.Eligible(F))){Open=false;return true;}
 // On focus return wait for held menu keys, never for the fire trigger.
 if(!F.Rejoin.Foreground){Neutral=false;return true;}
 if(!Neutral){
  Neutral=true;
  for(const auto& Key:{EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Bottom,
   EKeys::Gamepad_FaceButton_Right,EKeys::R,EKeys::Enter,EKeys::SpaceBar,
   EKeys::Escape,EKeys::LeftMouseButton})if(PC.IsInputKeyDown(Key)){Neutral=false;break;}
  return true;
 }
 const auto Tap=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
 const auto Pad=[&](FKey Key){return !F.PadLink.PreviewGuard&&Tap(Key);};
 const bool Proceed=Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)||Tap(EKeys::Escape)||
  Pad(EKeys::Gamepad_FaceButton_Bottom)||Pad(EKeys::Gamepad_FaceButton_Right)||
  F.Pointer.Hit(View==EView::Prize?73:654,598,View==EView::Prize?1134:553,63);
 const bool Fight=View!=EView::Prize&&!Proceed&&(Tap(EKeys::R)||Pad(EKeys::Gamepad_FaceButton_Left)||
  F.Pointer.Hit(73,598,553,63));
 if(!Proceed&&!Fight)return true;
 Open=false;
 AirDoor::Fence(F,PC);
 if(Fight&&F.Aviary.Enter(F))FluxSoundAtGain(F.GetWorld(),798,.58f);
 else FluxSoundAtGain(F.GetWorld(),797,.54f);
 return true;
}
