#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void FluxSignalTrial(AField& F,float Previous)
{
 auto* PC=Cast<APlayerController>(F.GetController());
 const float T=F.Clock;
 if(!F.Test||!F.TrialMode||!PC||T>20||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
  UE_LOG(LogTemp,Error,TEXT("FluxSignal FAIL offscreen gate"));F.TrialFail=true;FPlatformMisc::RequestExit(false);return;
 }
 struct FProgress
 {
  int32 Checks=0,Ammo=0;
  float Health=0,Age=0;
  double Angle=0;
  FVector Pos=FVector::ZeroVector;
 };
 static FProgress Run;
 if(Previous<=0)Run={};
 using SignalPad::EHold;
 auto& Route=F.PadLink;
 auto& G=Route.Protection;
 auto& Pointer=F.Pointer;
 auto Check=[&](bool Ok,const TCHAR* Task){
  ++Run.Checks;
  if(!Ok){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("FluxSignal FAIL %s T=%.3f hold=%d ready=%d menu=%d look=%.2f pitch=%.2f ammo=%d"),
    Task,T,int(G.Hold),int(F.Ready),int(F.Menu),F.PadFeel.Look.Y,F.GetControlRotation().Pitch,F.Ammo);
  }else UE_LOG(LogTemp,Display,TEXT("FluxSignal OK %s"),Task);
 };
 auto Snap=[&](const TCHAR* File){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(File)+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto During=[&](float A,float B){return T>=A&&T<B;};
 auto Tap=[&](float At){return Previous<At&&T>=At;};
 auto Click=[&](float At,float X,float Y){
  if(Tap(At)){Pointer.Px=X;Pointer.Py=Y;Pointer.Inject=true;}
 };
 auto Button=[&](float At,FKey Key,float Duration=.07f){
  if(Tap(At)||Tap(At+Duration))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey Key,float Value){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,T-Previous,1,FPlatformTime::Cycles64()));
 };
 auto Pitch=[&](){return FRotator::NormalizeAxis(F.GetControlRotation().Pitch);};
 Pointer.Synthetic=true;
 Route.Fixture.Enabled=true;Route.Fixture.Now=T;
 Route.Fixture.Ready=!During(4.58f,4.72f)&&!During(5.45f,6.13f)&&!During(7.4f,8.27f);
 if(Tap(.15f)){Check(!F.Ready&&Route.Status.Ready(),TEXT("operator screen"));Snap(TEXT("SignalTitle"));}
 Click(.22f,833,385);
 if(Tap(.3f)){
  Check(!F.Ready,TEXT("background click stays on title"));
  Check(F.Deck.Selected!=F.P->Hero,TEXT("left stick browses once without deploying"));
 }
 Click(.34f,1135,681);
 if(Tap(.44f)){Check(F.ConfirmQuit&&!F.Ready,TEXT("exit button"));Snap(TEXT("SignalExit"));}
 Click(.50f,303,465);
 if(Tap(.58f))Check(!Pointer.ExitIntent&&F.ConfirmQuit&&!F.Ready,TEXT("modal consumes deploy"));
 Click(.63f,750,406);
 if(Tap(.70f)){
  Check(Pointer.ExitIntent,TEXT("normal save and desktop request"));
  Pointer.ExitIntent=false;F.SaveFail=true;
 }
 Click(.75f,744,403);
 if(Tap(.81f)){Check(F.ConfirmQuit&&!Pointer.ExitIntent,TEXT("failed checkpoint blocks normal exit"));Snap(TEXT("SignalTrouble"));}
 Click(.86f,622,470);
 if(Tap(.92f)){Check(Pointer.ExitIntent,TEXT("explicit abandon on error"));Pointer.ExitIntent=false;F.SaveFail=false;}
 Click(.98f,486,410);
 if(Tap(1.06f))Check(!F.ConfirmQuit&&!F.Ready,TEXT("stay returns to title"));
 Button(1.10f,EKeys::Gamepad_FaceButton_Right);
 Button(1.24f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(1.36f)){Check(Pointer.ExitIntent&&F.ConfirmQuit,TEXT("pad desktop request"));Pointer.ExitIntent=false;}
 Button(1.4f,EKeys::Escape);
 Click(1.53f,414,682);
 if(Tap(1.61f)){Check(!F.Ready&&F.Tune[4]<0,TEXT("one click inversion"));Snap(TEXT("SignalInvert"));}
 Axis(EKeys::Gamepad_LeftX,During(.18f,.27f)?.82f:During(1.74f,1.84f)?-.83f:0.f);
 Button(1.67f,EKeys::Gamepad_RightThumbstick);
 if(Tap(1.78f))Check(F.Tune[4]>0&&!F.Ready,TEXT("right stick click restores normal"));
 Button(1.84f,EKeys::I);
 if(Tap(1.94f))Check(F.Tune[4]<0&&!F.Ready,TEXT("I toggles inversion"));
 Click(2.00f,125,684);
 if(Tap(2.1f))Check(F.Settings&&F.Menu,TEXT("click settings"));
 Click(2.19f,839,386);
 if(Tap(2.29f)){Check(F.SettingsRow==4&&F.Tune[4]>0,TEXT("normal pitch option"));Snap(TEXT("SignalNormal"));}
 Button(2.34f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(2.46f)){Check(F.Tune[4]<0,TEXT("inverted pitch option"));Snap(TEXT("SignalSettings"));}
 Click(2.52f,794,589);
 if(Tap(2.6f))Check(!F.Menu&&!F.Ready,TEXT("save and close controls"));
 Click(2.67f,388,150);
 if(Tap(2.77f))Check(F.Journey.Screen.Open&&!F.Ready,TEXT("modes pointer"));
 Click(2.79f,JourneyArt::X(FluxJourney::Expedition)+.5f*JourneyArt::Width,323);
 if(Tap(2.85f))Check(F.Journey.Screen.Selected==FluxJourney::Expedition&&F.P->JourneyId==FluxJourney::Campaign,TEXT("preview mode does not switch saves"));
 Click(2.87f,1090,681);
 Click(2.96f,382,185);
 if(Tap(3.06f))Check(F.Lighthouse.Book.Active()&&!F.Ready,TEXT("guide pointer"));
 Click(3.09f,1060,60);
 if(Tap(3.15f))Check(F.Lighthouse.Book.Page==2&&F.Lighthouse.Book.Active(),TEXT("guide page click"));
 Click(3.17f,1090,655);
 Click(3.25f,1216,306);
 if(Tap(3.34f))Check(F.Deck.Selected!=F.P->Hero&&!F.Ready,TEXT("preview next operator"));
 Click(3.4f,609,306);
 Click(3.54f,280,461);
 if(Tap(3.63f))Check(F.Ready&&!F.Menu&&F.Tune[4]<0,TEXT("explicit deploy keeps inversion"));
 Axis(EKeys::Gamepad_RightY,During(3.72f,3.97f)?.20f:During(4.f,4.21f)?.65f:During(8.7f,8.94f)?.61f:0.f);
 Axis(EKeys::Gamepad_LeftY,During(4.06f,4.48f)||During(7.04f,7.38f)?.53f:
   During(9.55f,10.23f)?.74f:During(10.79f,12.36f)?.045f:0.f);
 Axis(EKeys::Gamepad_RightX,During(10.79f,12.36f)?.083f:0.f);
 Axis(EKeys::Gamepad_RightTriggerAxis,During(4.26f,4.58f)||During(4.72f,4.99f)||During(5.12f,5.45f)||
    During(6.13f,6.88f)?1.f:0.f);
 if(Tap(3.94f))Check(Pitch()<-.35&&F.PadFeel.Look.Y>.035,TEXT("small inverted stick moves below old threshold"));
 if(Tap(4.15f)){
  Check(Pitch()<-5.&&F.PadFeel.Move.Y>.2,TEXT("inverted pitch and independent left stick"));
  Check(F.Bots.Num()==5&&F.Opening.Placed>=3,TEXT("five opening contacts"));Snap(TEXT("SignalPlay"));
 }
 if(Tap(4.55f)){
  Check(F.Ammo<F.P->Magazine()&&G.OnPad,TEXT("fire before brief loss"));Run.Ammo=F.Ammo;
 }
 if(Tap(4.68f))Check(G.Hold==EHold::Brief&&!G.Visible()&&!F.Firing,TEXT("brief interruption cancels fire"));
 if(Tap(4.91f))Check(G.Hold==EHold::Live&&F.Ammo==Run.Ammo&&!F.Firing,TEXT("automatic recovery with held RT suppressed"));
 if(Tap(5.38f))Check(F.Ammo<Run.Ammo,TEXT("fresh trigger fires after recovery"));
 if(Tap(5.58f)){
  Run.Health=F.HP;Run.Age=F.Age;Run.Pos=F.GetActorLocation();Run.Ammo=F.Ammo;
 }
 if(Tap(5.95f)){
  Check(G.Hold==EHold::Lost&&!F.GetCharacterMovement()->IsComponentTickEnabled(),TEXT("extended loss suspends movement"));Snap(TEXT("SignalLost"));
 }
 Button(6.13f,EKeys::Gamepad_FaceButton_Bottom,.22f);
 if(Tap(6.27f)){
  Check(G.Hold==EHold::Returned&&!G.Armed,TEXT("held A does not resume"));
  Check(Run.Health==F.HP&&Run.Age==F.Age&&F.GetActorLocation().Equals(Run.Pos,.5)&&F.Ammo==Run.Ammo,TEXT("unchanged player and combat during pause"));
 }
 if(Tap(6.48f)){Check(G.Armed&&G.Visible(),TEXT("release arms prompt"));Snap(TEXT("SignalReturned"));}
 Button(6.52f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(6.79f)){
  Check(!G.Visible()&&F.Age>Run.Age&&F.GetCharacterMovement()->IsComponentTickEnabled(),TEXT("fresh A resumes combat"));
  Check(!F.Firing&&F.Ammo==Run.Ammo,TEXT("held trigger after long loss cannot fire"));
 }
 if(Tap(7.88f))Check(G.Hold==EHold::Lost,TEXT("second extended loss"));
 Button(7.96f,EKeys::Enter);
 if(Tap(8.14f))Check(!G.Visible()&&!G.OnPad&&G.Losses==3&&G.Recoveries==2,TEXT("Enter resumes before hardware returns"));
 Button(8.32f,EKeys::Gamepad_Special_Left);
 Click(8.46f,833,389);
 Click(8.56f,787,586);
 if(Tap(8.67f)){Check(!F.Menu&&F.Tune[4]>0,TEXT("normal stick restored"));Run.Angle=Pitch();}
 if(Tap(9.02f)){
  Check(Pitch()>Run.Angle+6.,TEXT("normal upward look"));
  Check(Route.Scans>=6&&Route.Status.Ready(),TEXT("active discovery and reattachment"));
 }
 Button(9.07f,EKeys::Gamepad_Special_Left);
 Button(9.21f,EKeys::Gamepad_RightShoulder);
 Button(9.38f,EKeys::Gamepad_LeftThumbstick);
 if(Tap(10.08f)){
  Check(F.Settings&&F.PadFeel.Calibration.Stage==FluxPad::EStage::Unsteady,TEXT("reject displaced stick"));
  Snap(TEXT("SignalMotion"));
 }
 Button(10.14f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(10.29f))Check(F.PadFeel.Page&&!F.PadFeel.Calibration.Open()&&!F.PadFeel.Config.Radial(),TEXT("cancel leaves settings alone"));
 Button(10.42f,EKeys::C);
 if(Tap(11.58f))Snap(TEXT("SignalMeasure"));
 if(Tap(12.22f)){
  Check(F.PadFeel.Calibration.Stage==FluxPad::EStage::Review&&!F.PadFeel.Config.Radial(),TEXT("hold proposal for player"));
  Snap(TEXT("SignalReview"));
 }
 Button(12.32f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(12.47f)){
  const auto& Config=F.PadFeel.Config;
  Check(!F.PadFeel.Calibration.Open()&&Config.Radial()&&FMath::IsNearlyEqual(Config.V[FluxPad::MoveCenter],.08f)&&
   FMath::IsNearlyEqual(Config.V[FluxPad::LookCenter],.12f)&&F.Tune[4]>0,TEXT("independent calibrated centers"));
  Snap(TEXT("SignalLab"));
 }
 Button(12.58f,EKeys::Escape);
 if(Tap(12.74f)){
  Check(F.Ready&&!F.Menu&&!F.Settings&&!F.PadFeel.Sprinting,TEXT("return from lab without sprinting"));
 }
 Button(12.85f,EKeys::O);
 Click(13.00f,397,157);
 if(Tap(13.10f))Check(F.OutputCab.Active&&F.Menu,TEXT("open audio by mouse"));
 Click(13.13f,510,110);
 if(Tap(13.23f))Check(F.OutputCab.Active&&F.OutputCab.Draft.Compact!=F.OutputCab.Applied.Compact,TEXT("preview a HUD change"));
 Click(13.28f,438,625);
 if(Tap(13.38f))Check(F.Settings&&!F.OutputCab.Active&&F.OutputCab.Returned,TEXT("discard with pointer"));
 Click(13.43f,752,128);
 if(Tap(13.54f))Check(F.PadFeel.Page,TEXT("enter lab via pointer"));
 Click(13.58f,174,590);
 if(Tap(13.67f))Check(F.PadFeel.Calibration.Open(),TEXT("calibration click"));
 Click(13.71f,634,448);
 if(Tap(13.81f))Check(F.PadFeel.Page&&!F.PadFeel.Calibration.Open(),TEXT("cancel calibration by pointer"));
 Click(13.87f,950,641);
 if(Tap(13.96f))Check(!F.Settings&&!F.Menu&&F.Ready,TEXT("close lab via pointer"));
 Button(14.04f,EKeys::Tab);
 Button(14.20f,EKeys::BackSpace);
 if(Tap(14.34f))Check(!F.Ready&&!F.Menu,TEXT("return to operator screen"));
 Click(14.40f,284,596);
 Click(14.54f,855,350);
 if(Tap(14.66f))Check(F.Proof.Picker&&!F.Proof.Loan&&!F.Ready,TEXT("practice kit preview by mouse"));
 Click(14.72f,977,516);
 if(Tap(14.87f)){
  Check(!F.Proof.Picker&&!F.Ready&&!F.Menu,TEXT("cancel practice without entering"));
  UE_LOG(LogTemp,Display,TEXT("FluxSignal complete %s checks=%d losses=%d recovered=%d scans=%d"),
   F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Run.Checks,G.Losses,G.Recoveries,Route.Scans);
  FPlatformMisc::RequestExit(false);
 }
}
#endif
