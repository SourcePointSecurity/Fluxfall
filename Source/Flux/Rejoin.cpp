#include "Rejoin.h"
#include "ArsenalDraw.h"
#include "Field.h"
#include "GameFramework/PlayerController.h"
#if FLUX_REJOIN_DESKTOP
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Slate/SceneViewport.h"
#endif

void FFireRejoin::Detach()
{
#if FLUX_REJOIN_DESKTOP
 if(Button.IsValid()){
  if(auto* V=View.Get())V->OnInputKey().Remove(Button);
 }
 if(Device.IsValid())IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(Device);
 if(Activation.IsValid()&&FSlateApplication::IsInitialized())
  FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(Activation);
#endif
 View.Reset();Button.Reset();Device.Reset();Activation.Reset();
 SeenViewportFocus=false;
}

void FFireRejoin::Watch(AField& F,UGameViewportClient* Client)
{
#if FLUX_REJOIN_DESKTOP
 Detach();
 if(!Client||!Listening)return;
 View=Client;
 // Observe only events already routed to this player. Never replace an
 // override handler, synthesize hardware IDs or change platform mappings.
 Button=Client->OnInputKey().AddWeakLambda(&F,[this,&F](const FInputKeyEventArgs& Event){
  const bool Left=Event.Key==EKeys::Gamepad_LeftTrigger;
  const bool TriggerKey=Left||Event.Key==EKeys::Gamepad_RightTrigger;
  if(!Event.Key.IsGamepadKey()||(Event.Event!=IE_Pressed&&
     (!TriggerKey||Event.Event!=IE_Repeat||(Left?LensDevice:Gate.Device)>=0)))return;
  const auto* PC=Cast<APlayerController>(F.GetController());
  if(!PC||!PC->GetLocalPlayer()||!GEngine||!Event.InputDevice.IsValid())return;
  if(GEngine->GetLocalPlayerFromInputDevice(F.GetWorld(),Event.InputDevice)!=PC->GetLocalPlayer())return;
  const auto State=IPlatformInputDeviceMapper::Get().GetInputDeviceConnectionState(Event.InputDevice);
  if(State==EInputDeviceConnectionState::Connected&&Event.Event==IE_Pressed)
   F.PadLink.ActiveDevice=Event.InputDevice.GetId();
  if(!TriggerKey)return;
  if(Left){LensDevice=Event.InputDevice.GetId();return;}
  Gate.Claim(State==EInputDeviceConnectionState::Connected?Event.InputDevice.GetId():-1);
 });
 Device=IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddWeakLambda(&F,
  [this,&F](EInputDeviceConnectionState State,FPlatformUserId,FInputDeviceId Id){
   F.PadLink.Discovery.Changed(State==EInputDeviceConnectionState::Disconnected);
   if(State==EInputDeviceConnectionState::Disconnected){
    if(F.PadLink.ActiveDevice==Id.GetId())F.LineOps.StopFeedback();
    F.PadLink.OnDisconnect(Id.GetId());
   }
   if(State==EInputDeviceConnectionState::Disconnected&&(LensDevice<0||Id.GetId()==LensDevice)){
    LensEdge=true;LensDevice=INDEX_NONE;
   }
   if(State==EInputDeviceConnectionState::Connected||State==EInputDeviceConnectionState::Disconnected)
    Gate.Link(Id.GetId(),State==EInputDeviceConnectionState::Connected);
  });
 if(FSlateApplication::IsInitialized()){
  Activation=FSlateApplication::Get().OnApplicationActivationStateChanged().AddWeakLambda(&F,[this,&F](bool Active){
   F.PadLink.Discovery.Changed(!Active);
   if(!Active){Gate.Blur();F.LineOps.StopFeedback();}
  });
 }
#endif
}

void FFireRejoin::Begin(AField& F)
{
 End();
#if FLUX_REJOIN_DESKTOP
 if(F.Test||F.Automation||GIsAutomationTesting||GIsEditor||IsRunningCommandlet()||FApp::IsUnattended()||
    FParse::Param(FCommandLine::Get(),TEXT("NullRHI"))||
    FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))return;
 auto* World=F.GetWorld();
 if(!World||World->WorldType!=EWorldType::Game||!FSlateApplication::IsInitialized())return;
 Listening=true;
 Watch(F,World->GetGameViewport());
#endif
}

#if !UE_BUILD_SHIPPING
void FFireRejoin::BeginLoopback(AField& F)
{
#if FLUX_REJOIN_DESKTOP
 if(F.Test&&F.TrialMode&&F.PadLink.Fixture.Mapper&&
    FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&FParse::Param(FCommandLine::Get(),TEXT("FluxRelay"))){
  End();Listening=true;Watch(F,F.GetWorld()->GetGameViewport());
 }
#endif
}
#endif

void FFireRejoin::End()
{
 Listening=false;
 Detach();
 Gate={};Trigger=0;Mouse=BlockPad=LensBlocked=LensEdge=false;LensDevice=INDEX_NONE;
#if !UE_BUILD_SHIPPING
 Sim={};
#endif
}

void AField::EndPlay(const EEndPlayReason::Type Reason)
{
 ArsenalDraw::Close(*this);
 Outlands.Reset(*this);
 Lifeline.Reset(*this);
 PetEscort.Reset(*this);
 Redoubt.Clear();
 Motes.Clear();
 Pyro.Reset();
 Mint.Reset();
 Summit.Pair.Close();
 LineOps.StopFeedback();
 Rejoin.End();
 Super::EndPlay(Reason);
}

void FFireRejoin::Read(AField& F,APlayerController& PC)
{
 bool Focus=true,Threshold=false;
#if !UE_BUILD_SHIPPING
 if(F.Test&&F.TrialMode&&Sim.Enabled){
  Trigger=Sim.Pressure;Mouse=Sim.Click;Focus=Sim.Focus;
 }else
#endif
 {
  Trigger=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
  Mouse=!F.Test&&PC.IsInputKeyDown(EKeys::LeftMouseButton);
  BlockPad=false;
  if(!Listening)return;
#if FLUX_REJOIN_DESKTOP
  auto* Client=F.GetWorld()->GetGameViewport();
  if(Client!=View.Get()||(!Client&&Button.IsValid())){
   // Replacing a focused view can flush pressed keys without deactivation.
   if(Button.IsValid())Gate.Blur();
   Watch(F,Client);
  }
  Focus=F.Test||FApp::HasFocus();
  if(!F.Test&&Client&&Client->GetGameViewport()&&FSlateApplication::IsInitialized()){
   const bool Here=Client->GetGameViewport()->HasFocus();
   SeenViewportFocus|=Here;
   if(SeenViewportFocus&&!Here){
    auto& Slate=FSlateApplication::Get();
    // Only restore a lost child focus inside our foreground game window.
    // Never take focus back from a platform dialog, overlay or another app.
    const auto Window=Client->GetWindow();
    if(Focus&&Slate.IsActive()&&Window.IsValid()&&Slate.GetActiveTopLevelWindow()==Window&&F.Ready&&!F.Menu)
     Slate.SetUserFocusToGameViewport(0);
    if(!Client->GetGameViewport()->HasFocus())Focus=false;
   }
  }
  Threshold=PC.IsInputKeyDown(EKeys::Gamepad_RightTrigger);
  // A mapper update can precede its deferred delegate on the game thread.
  // Consult only the already identified source at the release boundary.
  if(Gate.PriorPad&&Trigger<=.15f&&Gate.Device>=0&&!Gate.Offline){
   const auto Id=FInputDeviceId::CreateFromInternalId(Gate.Device);
   if(IPlatformInputDeviceMapper::Get().GetInputDeviceConnectionState(Id)==EInputDeviceConnectionState::Disconnected)
    Gate.Link(Gate.Device,false);
  }
#endif
 }
 Foreground=Focus;
 const auto Decision=Gate.Step(Focus,Trigger>.12f||Threshold,Mouse&&!F.Quick.Blocked(EKeys::LeftMouseButton)&&!F.Proof.MouseLatch);
 const bool Aiming=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.05f||PC.IsInputKeyDown(EKeys::RightMouseButton);
 LensBlocked=LensEdge||Decision.Cancel||!Focus||(LensBlocked&&Aiming);
 if(LensBlocked)F.Magic.PauseGarden();
 LensEdge=false;
 BlockPad=Decision.BlockPad;
 if(BlockPad)Trigger=0;
 if(Decision.BlockMouse)Mouse=false;
 if(!Decision.Cancel)return;
#if !UE_BUILD_SHIPPING
 if(Sim.Enabled)++Sim.Interruptions;
#endif
 CancelActions(F);
}

void FFireRejoin::CancelActions(AField& F)
{
 F.LineOps.StopFeedback();
 F.Arts.Grip.Cancel();
 // Cancel a pending release before any weapon sees the synthetic zero.
 // Cancel retains already launched projectiles. A clean neutral sample
 // re-arms a simultaneous fresh mouse press, including belt and fan actions.
 F.LineOps.Cancel();F.Vector.Cancel();F.Kiln.Cancel();
 F.Glass.Cancel();F.Lode.Cancel();F.Brass.Cancel();F.Aurora.Cancel();
 F.Firing=F.PadFeel.TriggerHeld=false;
 F.Glass.Sample(F,0.f);F.Lode.Sample(F,0.f);F.Brass.Sample(F,0.f);F.Aurora.Sample(F,0.f);
}
