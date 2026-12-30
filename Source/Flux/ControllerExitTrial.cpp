#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

const FString& FluxControlTestIni();
namespace OutputDesk { bool TryOutputFile(AField& F,const FString& File,bool AfterReload); }

void FluxExitReplay(AField& F,float Prev)
{
 auto* PC=Cast<APlayerController>(F.GetController());
 const float T=F.Clock;
 auto Fail=[](const TCHAR* Reason){
  UE_LOG(LogTemp,Error,TEXT("FluxExitReplay FAIL %s"),Reason);
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Automation||!PC||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||T>2.f){
  Fail(TEXT("isolation or shutdown time"));return;
 }
 const FString& File=FluxControlTestIni();
 if(!FPaths::IsUnderDirectory(File,FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()))||File==GGameUserSettingsIni){
  Fail(TEXT("settings isolation"));return;
 }
 const auto Tap=[&](float At){return Prev<At&&T>=At;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Button=[&](float At,FKey Key){
  if(Tap(At)||Tap(At+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 if(Tap(.12f)){
  if(F.Tune[4]!=1||F.Ready||F.Menu||FPaths::FileExists(File)){Fail(TEXT("disposable defaults"));return;}
  // Unlike GameUserSettings, our one-off file is not a built-in config
  // branch. Register it before SetFloat looks it up.
  FConfigFile Empty;
  GConfig->LoadFile(File,&Empty);
  if(!GConfig->FindConfigFile(File)){Fail(TEXT("unregistered private branch"));return;}
  F.PadFeel.Config.V[FluxPad::Mode]=1;
  F.PadFeel.Config.V[FluxPad::LookCenter]=.11f;
 }
 Button(.19f,EKeys::Gamepad_RightThumbstick);
 if(Tap(.35f)){
  if(F.Tune[4]!=-1){Fail(TEXT("title R3 invalid inversion"));return;}
  if(!FPaths::FileExists(File)){Fail(TEXT("missing private settings file"));return;}
  if(!OutputDesk::TryOutputFile(F,File,false)){Fail(TEXT("isolated legacy and malformed minimap settings"));return;}
  GConfig->UnloadFile(File);
  F.Tune[4]=1;F.PadFeel.Config={};
  GConfig->LoadFile(File);
  F.Options(false);
  if(!OutputDesk::TryOutputFile(F,File,true)){Fail(TEXT("north up and HUD choices after settings reload"));return;}
  UE_LOG(LogTemp,Display,TEXT("FluxExitReplay minimap PASS absent=rotate malformed=rotate reload=north compact=1 sight=0 flash=50"));
  UE_LOG(LogTemp,Display,TEXT("FluxExitReplay bold map PASS absent=off malformed=off independent=1 reload=on"));
  if(F.Tune[4]!=-1||!F.PadFeel.Config.Radial()||!FMath::IsNearlyEqual(F.PadFeel.Config.V[FluxPad::LookCenter],.11f)){
   Fail(TEXT("inversion and separate dead zone"));return;
  }
  UE_LOG(LogTemp,Display,TEXT("FluxExitReplay settings persisted across cache reload"));
 }
 if(Tap(.44f)){
  F.Pointer.Synthetic=true;F.Pointer.Px=1151;F.Pointer.Py=678;F.Pointer.Inject=true;
 }
 if(Tap(.62f)){
  if(F.Ready||!F.ConfirmQuit||F.Pointer.ExitIntent||F.SaveFail){Fail(TEXT("save and quit prompt"));return;}
  F.Pointer.ExitProbe=true;
 }
 Button(.70f,EKeys::Gamepad_FaceButton_Bottom);
}
#endif
