#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GenericPlatform/InputDeviceRegistry.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"

// Per-process Unreal device IDs only. The real Windows provider is disabled
// and no physical user, input, driver, or player save is touched here.
void FluxRelayTrial(AField& F,float Previous)
{
 const TCHAR* Cmd=FCommandLine::Get();
 auto* PC=Cast<APlayerController>(F.GetController());
 auto* View=F.GetWorld()->GetGameViewport();
 if(!F.Test||!F.TrialMode||!PC||!PC->GetLocalPlayer()||!View||!View->Viewport||
    !FParse::Param(Cmd,TEXT("NoGamepad"))||!FParse::Param(Cmd,TEXT("RenderOffscreen"))||
    !FString(Cmd).Contains(TEXT("-DisablePlugins=XInputDevice"))||F.Clock>9.f){
  UE_LOG(LogTemp,Error,TEXT("FluxRelay FAIL isolated viewport required"));F.TrialFail=true;
  FPlatformMisc::RequestExit(false);return;
 }
 using ELink=EInputDeviceConnectionState;
 using EHold=SignalPad::EHold;
 auto& Map=IPlatformInputDeviceMapper::Get();
 auto& Route=F.PadLink;
 auto& Guard=Route.Protection;
 const float T=F.Clock;
 struct FState
 {
  FInputDeviceId First=INPUTDEVICEID_NONE,Next=INPUTDEVICEID_NONE;
  int32 Tests=0,Ammo=0,Scans=0;
  float Wait=0;
 };
 static FState Test;
 auto At=[&](float Start){return Previous<Start&&T>=Start;};
 auto Check=[&](bool Ok,const TCHAR* Label){
  ++Test.Tests;
  if(Ok){UE_LOG(LogTemp,Display,TEXT("FluxRelay OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("FluxRelay FAIL %s t=%.3f hold=%d route=%d count=%d active=%d ready=%d waiting=%.2f"),
    Label,T,int(Guard.Hold),int(Route.Observed),Route.RoutedPads,Route.ActiveDevice,int(F.Ready),F.Wait);
  }
 };
 auto Connect=[&](FInputDeviceId& Id){
  if(!Id.IsValid())Id=Map.AllocateNewInputDeviceId();
  FInputDeviceDescriptor D;
  D.InputDeviceName=TEXT("XInputInterface");D.HardwareDeviceHandle=Id;
  D.HardwareDeviceIdentifier=TEXT("XInputController");
  FInputDeviceRegistry::RegisterDevice(D);
  const auto User=Map.GetPlatformUserForNewlyConnectedDevice();
  Map.Internal_MapInputDeviceToUser(Id,User,ELink::Connected);
  Check(User==PC->GetLocalPlayer()->GetPlatformUserId()&&GEngine->GetLocalPlayerFromInputDevice(F.GetWorld(),Id)==PC->GetLocalPlayer(),
    TEXT("newly connected slot routes to local player"));
 };
 auto Unplug=[&](FInputDeviceId Id){
  Map.Internal_MapInputDeviceToUser(Id,Map.GetUserForUnpairedInputDevices(),ELink::Disconnected);
 };
 auto Key=[&](FInputDeviceId Id,FKey Code,bool Held){
  View->InputKey(FInputKeyEventArgs(View->Viewport,Id,Code,Held?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom;
 const auto RT=EKeys::Gamepad_RightTrigger;
 auto Pressure=[&](FInputDeviceId Id,bool Pull){
  View->InputAxis(FInputKeyEventArgs(View->Viewport,Id,EKeys::Gamepad_RightTriggerAxis,Pull?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 };
 if(Previous<=0.f){
  Test={};Route.Fixture.Enabled=Route.Fixture.Mapper=true;
  F.Rejoin.BeginLoopback(F);
  Check(F.Rejoin.Attached(),TEXT("production viewport events attached"));
 }
 Route.Fixture.Now=T;
 if(At(.10f))Connect(Test.First);
 if(At(.25f)){
  Check(Route.RoutedPads==1&&Route.Status.Ready(),TEXT("first pad visible in real registry"));
  Key(Test.First,A,true);
 }
 if(At(.36f))Key(Test.First,A,false);
 if(At(.50f)){
  Check(F.Ready&&Guard.OnPad&&Route.ActiveDevice==Test.First.GetId(),TEXT("viewport confirm deploys"));
  Key(Test.First,RT,true);
 }
 if(T>=.50f&&T<.95f)Pressure(Test.First,true);
 if(At(.95f)){
  Check(F.Ammo<F.P->Magazine(),TEXT("viewport axis fires"));
  Test.Ammo=F.Ammo;
  Pressure(Test.First,false);Key(Test.First,RT,false);Unplug(Test.First);
 }
 if(At(1.39f))Check(Guard.Hold==EHold::Lost&&!F.Firing&&!Route.RoutedPads,TEXT("disconnect reaches pause"));
 if(At(1.45f)){
  Connect(Test.Next);
  Check(Test.First!=Test.Next,TEXT("replacement uses a different device id"));
  Key(Test.Next,A,true);Key(Test.Next,RT,true);
 }
 if(T>=1.45f&&T<2.17f)Pressure(Test.Next,true);
 if(At(1.73f)){
  Check(Guard.Hold==EHold::Returned&&!Guard.Armed,TEXT("held confirm ignored on new slot"));
  Key(Test.Next,A,false);
 }
 if(At(1.91f))Key(Test.Next,A,true);
 if(At(2.04f))Key(Test.Next,A,false);
 if(At(2.17f)){
  Check(Guard.Hold==EHold::Live&&F.Ammo==Test.Ammo&&!F.Firing,TEXT("new slot resumes without a stray shot"));
  Pressure(Test.Next,false);Key(Test.Next,RT,false);
 }
 if(At(2.33f))Key(Test.Next,RT,true);
 if(T>=2.33f&&T<2.55f)Pressure(Test.Next,true);
 if(At(2.55f)){
  Check(F.Ammo<Test.Ammo,TEXT("fresh fire on replacement"));
  Pressure(Test.Next,false);Key(Test.Next,RT,false);
 }
 if(At(2.63f))Connect(Test.First);
 if(At(2.92f)){
  Check(Route.RoutedPads==2&&Route.ActiveDevice==Test.Next.GetId(),TEXT("idle secondary does not take over"));
  Test.Scans=Route.Scans;
  Unplug(Test.First);
 }
 if(At(3.31f)){
  Check(Guard.Hold==EHold::Live&&Route.RoutedPads==1&&Route.Scans>Test.Scans+1,TEXT("lost standby slot is retried without interrupting play"));
  Connect(Test.First);
 }
 if(At(3.55f))Unplug(Test.Next);
 if(At(3.80f))Check(Guard.Hold==EHold::Returned&&Guard.Armed&&Route.RoutedPads==1,TEXT("standby cannot hide active pad loss"));
 if(At(3.90f))Key(Test.First,A,true);
 if(At(4.03f))Key(Test.First,A,false);
 if(At(4.20f)){
  Check(Guard.Hold==EHold::Live&&Route.ActiveDevice==Test.First.GetId(),TEXT("standby can deliberately take over"));
  F.Dead=true;F.Wait=.48f;
 }
 if(At(4.27f)){Test.Wait=F.Wait;Unplug(Test.First);}
 if(At(4.86f))Check(Guard.Hold==EHold::Lost&&F.Wait>.25f&&F.Wait>=Test.Wait-.06f,TEXT("disconnect protects automatic restart"));
 if(At(4.94f))Connect(Test.Next);
 if(At(5.18f))Key(Test.Next,A,true);
 if(At(5.33f))Key(Test.Next,A,false);
 if(At(5.98f)){
  Check(Guard.Hold==EHold::Live&&F.Wait<=0&&!F.Dead&&F.Ready,TEXT("restart finishes on confirmed controller"));
  Check(Guard.Losses==3&&Guard.Recoveries==3,TEXT("all three interruptions accounted for"));
  F.ReturnHome();
 }
 if(At(6.14f))Key(Test.Next,EKeys::Gamepad_FaceButton_Right,true);
 if(At(6.25f))Key(Test.Next,EKeys::Gamepad_FaceButton_Right,false);
 if(At(6.38f)){
  Check(F.ConfirmQuit&&!F.Pointer.ExitIntent&&!F.Ready,TEXT("exit confirmation before disconnect"));
  Unplug(Test.Next);
 }
 if(At(6.65f)){Connect(Test.First);Key(Test.First,A,true);}
 if(T>=6.65f&&T<6.88f)Pressure(Test.First,true);
 if(At(6.88f)){
  Check(F.ConfirmQuit&&!F.Pointer.ExitIntent&&!F.Ready&&Route.Reconnect.Right,TEXT("reconnected A cannot confirm exit"));
  Pressure(Test.First,false);Key(Test.First,A,false);
 }
 if(At(7.09f))Key(Test.First,A,true);
 if(At(7.22f))Key(Test.First,A,false);
 if(At(7.34f)){
  Check(F.Pointer.ExitIntent&&F.ConfirmQuit&&!F.Ready,TEXT("fresh button confirms exit after reconnect"));
  F.Rejoin.End();Unplug(Test.First);
  Check(!F.Rejoin.Attached(),TEXT("handlers removed on teardown"));
  UE_LOG(LogTemp,Display,TEXT("FluxRelay complete %s checks=%d slots=2 losses=%d recovered=%d"),
    F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Test.Tests,Guard.Losses,Guard.Recoveries);
  FPlatformMisc::RequestExit(false);
 }
}
#endif
