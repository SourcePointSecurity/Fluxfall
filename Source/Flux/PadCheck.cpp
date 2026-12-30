#include "PadCheck.h"
#include "Field.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#if FLUX_REJOIN_DESKTOP
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericApplication.h"
#include "GenericPlatform/IInputInterface.h"
#endif
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GenericPlatform/InputDeviceRegistry.h"

namespace FluxRoute
{
 static EState Query(APlayerController& PC,int32* Count=nullptr)
 {
  if(Count)*Count=0;
  const auto* Local=PC.GetLocalPlayer();
  if(!GEngine||!Local||!PC.GetWorld()||!Local->GetPlatformUserId().IsValid())return EState::Waiting;
  auto& Mapper=IPlatformInputDeviceMapper::Get();
  TArray<FInputDeviceId> Devices;
  Mapper.GetAllConnectedInputDevices(Devices);
  static const FName Source(TEXT("XInputInterface")),Kind(TEXT("XInputController"));
  FScan Result;
  for(const FInputDeviceId Id:Devices){
   const auto Info=FInputDeviceRegistry::FindDescriptor(Id);
   if(!Info.IsSet()||Info->InputDeviceName!=Source||Info->HardwareDeviceIdentifier!=Kind)continue;
   const auto User=Mapper.GetUserForInputDevice(Id);
   const bool Assigned=User.IsValid()&&User!=Mapper.GetUserForUnpairedInputDevices();
   const bool Routed=Assigned&&User==Local->GetPlatformUserId()&&GEngine->GetLocalPlayerFromInputDevice(PC.GetWorld(),Id)==Local;
   const bool Linked=Mapper.GetInputDeviceConnectionState(Id)==EInputDeviceConnectionState::Connected;
   if(Count&&Linked&&Routed)++*Count;
   Result.Consider(Linked,true,Assigned,Routed);
  }
  return Result.Value;
 }
}

namespace FluxRoute
{
 static bool RequestRefresh()
 {
#if FLUX_REJOIN_DESKTOP
  if(!FSlateApplication::IsInitialized())return false;
  const auto Platform=FSlateApplication::Get().GetPlatformApplication();
  if(auto* Input=Platform.IsValid()?Platform->GetInputInterface():nullptr){
   // Same request as WM_DEVICECHANGE in UE 5.9. The XInput backend performs
   // discovery on its next pass. Do not dispatch a second stream of events.
   static const FInputDeviceProperty Request(TEXT("Request_Device_Update"));
   Input->SetDeviceProperty(-1,&Request);
   return true;
  }
#endif
  return false;
 }
}

bool FPadCheck::Poll(AField& Field,APlayerController& PC)
{
 bool Synthetic=false,ReadMapper=true,Focused=Field.Rejoin.Foreground;
 double Now=FPlatformTime::Seconds();
#if !UE_BUILD_SHIPPING
 if(Field.Test&&Field.TrialMode&&Fixture.Enabled){
  Synthetic=true;Simulated=true;Focused=Fixture.Focused;Now=Fixture.Now;
  ReadMapper=Fixture.Mapper;
  if(!ReadMapper){
   Observed=Fixture.Ready?FluxRoute::EState::Ready:FluxRoute::EState::Missing;
   Discovery.Dirty=true;
  }
 }
#endif
 if(!Synthetic&&(Field.Test||Field.Automation||GIsAutomationTesting||IsRunningCommandlet())){
  Hidden=!Simulated;PreviewGuard=false;return false;
 }
 // Include automatic retry/advance countdowns. They can enter a live
 // encounter without a button press once the timer reaches zero.
 const bool Playing=Field.Ready&&!Field.Menu&&((!Field.Dead&&!Field.Clear)||Field.Wait>0)&&
  !Field.Proof.Console&&!Field.Quick.Active&&!Field.Trek.Choosing(Field);
 const bool Button=PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)||PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)||
  PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left)||PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top)||
  PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder)||PC.WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder)||
  PC.WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)||PC.WasInputKeyJustPressed(EKeys::Gamepad_Special_Left)||
  PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick)||PC.WasInputKeyJustPressed(EKeys::Gamepad_RightThumbstick)||
  PC.WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up)||PC.WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down)||
  PC.WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left)||PC.WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right);
 const bool Pad=Button||Field.PadFeel.MoveRaw.Radius()>.26||Field.PadFeel.LookRaw.Radius()>.26||
  PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.20f||PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.20f;
 const bool Enter=PC.WasInputKeyJustPressed(EKeys::Enter);
 const bool Keys=Enter||PC.WasInputKeyJustPressed(EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::LeftMouseButton)||
  PC.WasInputKeyJustPressed(EKeys::RightMouseButton)||PC.IsInputKeyDown(EKeys::W)||PC.IsInputKeyDown(EKeys::A)||
  PC.IsInputKeyDown(EKeys::S)||PC.IsInputKeyDown(EKeys::D)||
  (!Pad&&(FMath::Abs(PC.GetInputAnalogKeyState(EKeys::MouseX))>1.f||FMath::Abs(PC.GetInputAnalogKeyState(EKeys::MouseY))>1.f));
 const int32 BeforePads=RoutedPads;
 if(Discovery.Due(Now)||(Button&&Observed!=FluxRoute::EState::Ready)){
  if(ReadMapper){
   Observed=FluxRoute::Query(PC,&RoutedPads);
   PeakPads=FMath::Max(PeakPads,RoutedPads);
  }
  const bool Rescan=Discovery.Sample(Now,Observed==FluxRoute::EState::Ready,RoutedPads<PeakPads);
  if(Rescan&&(Synthetic||FluxRoute::RequestRefresh()))++Scans;
  const auto Before=Status.State;
  Status.Observe(Observed,Field.Clock,Pad,Keys,Playing);
  if(Before!=Status.State)UE_LOG(LogTemp,Display,TEXT("Flux input route: %s"),Name());
 }
 const bool Ready=Observed==FluxRoute::EState::Ready;
 // Device changes may arrive together. A single pad reconnecting between
 // ticks needs the trigger fence, but no explicit takeover by a spare.
 const bool Switched=Ready&&LostDevice!=INDEX_NONE&&
  IPlatformInputDeviceMapper::Get().GetInputDeviceConnectionState(FInputDeviceId::CreateFromInternalId(LostDevice))!=EInputDeviceConnectionState::Connected;
 const bool NewDevice=!Protection.WasReady||LostDevice!=INDEX_NONE||(!Playing&&RoutedPads>BeforePads);
 LostDevice=INDEX_NONE;
 const bool LT=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.10f||PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger);
 const bool RT=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.10f||PC.IsInputKeyDown(EKeys::Gamepad_RightTrigger);
 const bool GuardPacket=Ready&&Reconnect.Receive(Now,NewDevice,LT,RT);
 // A shoulder or X release may be generated by detaching the device.
 // Discard the pending gesture before dispatch, even when a button packet
 // will consume the whole tick. A mapper's initial zero is not a center.
 PreviewGuard=GuardPacket||(!Ready&&(Protection.WasReady||PreviewGuard));
 if(PreviewGuard||!Focused){
  Field.Reel.SeekReady=false;
  Field.Classes.ClearWatch();
  Field.Lighthouse.Inspector.ClearWatch();
 }
 Field.PadFeel.BlockLeft|=Reconnect.Left;
 Field.PadFeel.BlockRight|=Reconnect.Right;
 const auto Decision=Protection.Step(Now,{Ready,Playing,Pad,Keys,
  PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom),PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom),Enter,Focused,Switched});
 // A new device's first packet may report every held button as a press.
 // Consume that edge before a confirmation dialog or title can act on it.
 if(!Decision.Suspend)return !Playing&&Button&&GuardPacket;
 auto* Motion=Field.GetCharacterMovement();
 if(Decision.Cut){
  Field.Rejoin.CancelActions(Field);
  Field.PadFeel.Sprinting=false;Field.PadFeel.Track.Reset();
  Field.Stick=FVector2D::ZeroVector;
  Field.Magic.PauseGarden();
  FrozenMovement=Motion&&Motion->IsComponentTickEnabled();
  if(FrozenMovement)Motion->SetComponentTickEnabled(false);
 }
 Field.ConsumeMovementInputVector();
 if(Decision.Resumed){
  if(FrozenMovement&&Motion)Motion->SetComponentTickEnabled(true);
  FrozenMovement=false;
  Field.PadFeel.BlockLeft=LT||Reconnect.Left;
  Field.PadFeel.BlockRight=RT||Reconnect.Right;
  Field.BlockTrigger=Field.PadFeel.BlockRight;
  Field.Quick.Fence(Field,PC);
  Status.NoticeUntil=-1.f;
 }
 return true;
}

const TCHAR* FPadCheck::Name()const
{
 using namespace FluxRoute;
 if(Status.Suspect)return TEXT("CHECKING PAD");
 switch(Status.State){
  case EState::Ready:return Simulated?TEXT("SIM   /   PAD READY"):TEXT("PAD READY");
  case EState::Missing:return Simulated?TEXT("SIM   /   NO PAD"):TEXT("NO XINPUT PAD");
  case EState::Other:return Simulated?TEXT("SIM   /   OTHER USER"):TEXT("PAD ON OTHER USER");
  case EState::Unassigned:return Simulated?TEXT("SIM   /   UNPAIRED"):TEXT("PAD UNASSIGNED");
  default:return TEXT("CHECKING PAD");
 }
}

const TCHAR* FPadCheck::Hint()const
{
 using namespace FluxRoute;
 if(Status.Suspect||Status.State==EState::Waiting)return TEXT("Checking controller assignment");
 switch(Status.State){
  case EState::Ready:return TEXT("E   /   Test sticks and triggers");
  case EState::Other:return TEXT("Reconnect as the first player");
  case EState::Unassigned:return TEXT("Reconnect for this player");
  default:return TEXT("Reconnect by USB or pair again");
 }
}

FString FPadCheck::Lab(const AField& Field)const
{
 const auto* PC=Cast<APlayerController>(Field.GetController());
 const FString Prefix=FString(Name())+TEXT("     /     ");
 if(!PC||!Status.Ready()||Status.Suspect)return Prefix+Hint()+TEXT(". Keyboard controls stay available.");
 auto Pct=[&](FKey K){return FMath::RoundToInt(100.f*FMath::Clamp(PC->GetInputAnalogKeyState(K),0.f,1.f));};
 return Prefix+FString::Printf(TEXT("LT   %d%%       RT   %d%%       /       Signal losses   %d       /       Pad resumes   %d"),
   Pct(EKeys::Gamepad_LeftTriggerAxis),Pct(EKeys::Gamepad_RightTriggerAxis),Protection.Losses,Protection.Recoveries);
}

#if !UE_BUILD_SHIPPING
#include "PadHardware.inl"
#endif
