#include "Field.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPadRouteTest,"Flux.Production.PadRoute",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPadRouteTest::RunTest(const FString&)
{
 using namespace FluxRoute;
 FScan Routes;
 Routes.Consider(true,false,true,true);Routes.Consider(false,true,true,true);
 TestTrue(TEXT("keyboard and stale descriptor ignored"),Routes.Value==EState::Missing);
 Routes.Consider(true,true,false,false);
 TestTrue(TEXT("unpaired"),Routes.Value==EState::Unassigned);
 Routes.Consider(true,true,true,false);
 TestTrue(TEXT("not this player"),Routes.Value==EState::Other);
 Routes.Consider(true,true,true,true);Routes.Consider(true,true,true,false);
 TestTrue(TEXT("any routed pad suffices"),Routes.Value==EState::Ready);
 FStatus S;
 S.Observe(EState::Missing,0,true,false,true);
 TestTrue(TEXT("injected activity alone cannot connect"),!S.Ready()&&!S.Warn(0));
 S.Observe(Routes.Value,1,true,false,true);
 S.Observe(EState::Missing,1.25f,false,false,true);
 TestTrue(TEXT("suppress single remap"),!S.Warn(1.25f));
 S.Observe(EState::Other,1.5f,false,false,true);
 TestTrue(TEXT("warn once"),S.Warn(1.5f)&&!S.Warn(5.f));
 S.Observe(Routes.Value,2,true,false,true);
 TestTrue(TEXT("clear on reconnect"),!S.Warn(2.f));
 S.Observe(EState::Missing,2.25f,false,true,true);
 S.Observe(EState::Missing,2.50f,false,true,true);
 TestTrue(TEXT("mouse-only session remains quiet"),!S.Warn(2.5f));
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void FluxPadCheckTrial(AField& F,float Previous)
{
 using namespace FluxRoute;
 auto* PC=Cast<APlayerController>(F.GetController());
 const float T=F.Clock;
 if(!F.Test||!F.TrialMode||!PC||T>7||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
  UE_LOG(LogTemp,Error,TEXT("FluxPadCheck FAIL offscreen gate"));F.TrialFail=true;FPlatformMisc::RequestExit(false);return;
 }
 auto& Link=F.PadLink;
 Link.Simulated=true;
 auto& State=Link.Status;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float At){return Previous<At&&T>=At;};
 auto Button=[&](float At,FKey K){
  if(Tap(At)||Tap(At+.08f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,T-Previous,1,FPlatformTime::Cycles64()));};
 auto Check=[&](bool Pass,const TCHAR* Label){
  if(!Pass){F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("FluxPadCheck FAIL %s t=%.2f"),Label,T);}
  else UE_LOG(LogTemp,Display,TEXT("FluxPadCheck synthetic OK %s"),Label);
 };
 auto Snap=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
 };
 // Only the local presentation model is driven. No simulated descriptor
 // is ever registered and no platform-user mapping is changed.
 if(Tap(.05f))State.Observe(EState::Missing,T,false,true,false);
 if(Tap(.18f)){Check(!F.Ready&&!State.Ready(),TEXT("keyboard title"));Snap(TEXT("PadCheckTitle"));}
 Button(.32f,EKeys::O);
 if(Tap(.57f)){Check(F.Settings&&!F.PadFeel.Page,TEXT("control room by keyboard"));Snap(TEXT("PadCheckRoom"));}
 Button(.76f,EKeys::E);
 if(Tap(1.0f)){Check(F.PadFeel.Page,TEXT("lab without controller"));Snap(TEXT("PadCheckAbsent"));}
 Axis(EKeys::Gamepad_RightX,T>1.09f&&T<2.14f?.47f:0.f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,T>1.59f&&T<2.14f?.54f:0.f);
 Axis(EKeys::Gamepad_RightTriggerAxis,T>1.59f&&T<2.14f?.83f:0.f);
 if(Tap(1.39f))Check(F.PadFeel.LookRaw.X>.3&&!State.Ready(),TEXT("synthetic key cannot confirm hardware"));
 if(Tap(1.56f))State.Observe(EState::Ready,T,true,false,false);
 if(Tap(1.94f)){
  Check(F.PadFeel.Page&&State.Ready()&&PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.5f,TEXT("simulated calibration"));
  Snap(TEXT("PadCheckLab"));
 }
 Button(2.37f,EKeys::Escape);
 if(Tap(2.61f)){Check(!F.Settings&&!F.Ready,TEXT("back to title"));Snap(TEXT("PadCheckAssigned"));}
 Button(2.78f,EKeys::SpaceBar);
 Axis(EKeys::Gamepad_LeftY,T>3.01f&&T<3.47f?.74f:0.f);
 if(Tap(3.31f)){
  Check(F.Ready&&!F.Menu&&F.PadFeel.MoveRaw.Y>.3,TEXT("movement before simulated unplug"));
  State.Observe(EState::Ready,T,true,false,true);
 }
 if(Tap(3.59f))State.Observe(EState::Missing,T,false,false,true);
 if(Tap(3.87f))State.Observe(EState::Missing,T,false,false,true);
 if(Tap(4.04f)){
  Check(!F.Menu&&State.Warn(T)&&F.PadFeel.MoveRaw.Radius()<.01&&PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)<.01f,TEXT("unplug guidance and neutral pad"));
  Snap(TEXT("PadCheckDisconnect"));
 }
 if(Tap(4.19f))State.Observe(EState::Missing,T,false,true,true);
 Button(4.32f,EKeys::Tab);
 if(Tap(4.53f))Check(F.Menu&&!State.Warn(T),TEXT("keyboard control after unplug"));
 Button(4.65f,EKeys::Tab);
 if(Tap(4.90f))State.Observe(EState::Ready,T,false,false,true);
 if(Tap(5.06f)){
  Check(!F.Menu&&F.Ready&&State.Ready()&&!State.Warn(T),TEXT("simulated reconnect"));
  UE_LOG(LogTemp,Display,TEXT("FluxPadCheck synthetic complete %s"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
}
#endif
