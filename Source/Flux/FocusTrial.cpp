#include "FocusRules.h"
#include "Field.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxFocusPolicy,"Flux.Sightline.Focus",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxFocusPolicy::RunTest(const FString&)
{
 for(int Hz:{20,30,60,120,144,240}){
  for(bool Radial:{false,true}){
   FluxPad::FPair End{};
   double Yaw=0.,ADS=0.;
   for(int J=0;J<Hz/2;++J){
    auto S=FocusPad::Turn(End,{1.,0.},1./Hz,Radial);
    End=S.End;Yaw+=S.Mean.X*225./Hz;
    ADS=FocusPad::Fraction(ADS,1.,1./Hz);
   }
   const double Expected=225.*(.5-(Radial?1./44.:1./32.-1./60.));
   TestTrue(TEXT("constant angular stroke"),FMath::Abs(Yaw-Expected)<.0001&&ADS>.9998);
   TestTrue(TEXT("release and deliberate reversal"),FocusPad::Turn(End,{},1./Hz,Radial).Mean.Radius()==0.&&FocusPad::Turn(End,{-1.,0.},1./Hz,Radial).Mean.X<0.);
  }
 }
 TestTrue(TEXT("scope ratio bounded"),FocusPad::Scope(false,52,1)==1.&&FocusPad::Scope(true,52,1)<.58);
 TestTrue(TEXT("no brake on escape or assist off"),FocusPad::Adjust(1.,-1.,1.,.2,1.,.05).Brake==0.&&FocusPad::Adjust(1.,1.,1.,.2,0.,.05).Brake==0.);
 TestTrue(TEXT("trigger at release edge"),FocusPad::Pull(true,.21,true)&&!FocusPad::Pull(false,.21,true)&&!FocusPad::Pull(true,.7,false));
 return true;
}
#endif

void FluxFocusTrial(AField& F,float Previous)
{
#if !UE_BUILD_SHIPPING
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||!PC||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
  UE_LOG(LogTemp,Error,TEXT("Focus requires disposable offscreen profile"));F.TrialFail=true;FPlatformMisc::RequestExit(false);return;
 }
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float At){return Previous<At&&T>=At;};
 auto During=[&](float A,float B){return T>=A&&T<B;};
 auto Check=[&](bool Pass,const TCHAR* Label){
  if(!Pass){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Focus FAIL %s t=%.3f aim=%.3f stick=%.3f charge=%.3f held=%d"),Label,T,F.Aim,F.Stick.X,F.Vector.Charge,int(F.PadFeel.TriggerHeld));
  }else UE_LOG(LogTemp,Display,TEXT("Focus OK %s"),Label);
 };
 auto Button=[&](float At,FKey K){
  if(Tap(At)||Tap(At+.1f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,T-Previous,1,FPlatformTime::Cycles64()));};
 auto Snap=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
 };
 auto& Pad=F.PadFeel;
 auto& Mode=Pad.Config;
 const bool Lab=During(.71f,1.39f);
 Axis(EKeys::Gamepad_RightX,Lab?.43f:During(2.68f,3.04f)?.69f:During(4.22f,4.42f)?.19f:0.f);
 Axis(EKeys::Gamepad_RightY,Lab?.18f:0.f);
 Axis(EKeys::Gamepad_LeftX,Lab?-.38f:During(3.78f,4.11f)?.45f:0.f);
 Axis(EKeys::Gamepad_LeftY,0.f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,During(3.32f,4.75f)?1.f:0.f);
 Axis(EKeys::Gamepad_RightTriggerAxis,During(5.26f,5.42f)||During(6.28f,6.55f)?1.f:During(5.42f,5.72f)?.25f:0.f);
 Button(.14f,EKeys::Gamepad_Special_Left);
 Button(.36f,EKeys::Gamepad_RightShoulder);
 Button(.57f,EKeys::Gamepad_RightThumbstick);
 if(Tap(.83f)){Check(F.Settings&&Pad.Page&&Mode.Focus&&!Mode.Radial(),TEXT("R3 toggles focus independently"));Snap(TEXT("FocusClassic"));}
 Button(.95f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(1.23f)){Check(Mode.Radial()&&Mode.Focus&&Pad.LookRaw.X>.3,TEXT("independent calibrated samples"));Snap(TEXT("FocusRadial"));}
 Button(1.49f,EKeys::H);Button(1.72f,EKeys::H);
 Button(1.95f,EKeys::Gamepad_FaceButton_Right);
 Button(2.16f,EKeys::Gamepad_FaceButton_Left);
 Button(2.36f,EKeys::Gamepad_FaceButton_Bottom);
 Button(2.56f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(2.93f))Check(Mode.Focus&&F.Proof.Active&&F.Ready&&!F.Menu&&F.Stick.X>.25,TEXT("Proofroom stick action"));
 if(Tap(3.23f)){
  Check(F.Stick.IsNearlyZero(),TEXT("stick release"));
  if(F.Bots.Num()){
   auto View=(Wildhunt::Aim(F.Bots[0])-F.Eye->GetComponentLocation()).Rotation();View.Yaw+=1.7;PC->SetControlRotation(View);
  }
 }
 if(Tap(3.72f))Check(!Pad.Assisted&&F.Aim>.98,TEXT("rest at full zoom without magnetism"));
 if(Tap(3.93f)){
  Check(Pad.Assisted&&Pad.Track.IsValid(),TEXT("visible target tracked while strafing"));
  Snap(TEXT("FocusAim"));
 }
 if(Tap(4.6f)){
  Check(!Pad.Track.IsValid()&&F.Stick.IsNearlyZero(),TEXT("recentering clears acquisition"));
  if(F.Bots.Num()){
   const auto& B=F.Bots[0];
   const auto Goal=(Wildhunt::Aim(B)-F.Eye->GetComponentLocation()).Rotation();
   Pad.LookRaw=Pad.Look={.3,0};
   auto Test=[&](double Delta){
    auto Rotation=Goal;Rotation.Yaw+=1.5;
    Pad.Assist(F,Rotation,1.f/60.f,true,FVector2D(Delta,0));
    return Pad.Assisted;
   };
   Check(Test(-.12)&&Pad.Brake>0,TEXT("brake on approach"));
   Check(!Test(.12)&&Pad.Brake==0,TEXT("release on pull-away"));
   F.Tune[5]=0;
   Check(!Test(-.12)&&Pad.Brake==0&&!Pad.Track.IsValid(),TEXT("general assist switch"));
   F.Tune[5]=1;
  }else Check(false,TEXT("range target"));
 }
 if(Tap(5.02f)){
  if(!F.Proof.Active||!F.Proof.Loan){Check(false,TEXT("loaner only"));FPlatformMisc::RequestExit(false);return;}
  F.P->Equip(154);F.Equip();F.Swap=F.Fire=0;F.FillMag();
 }
 if(Tap(5.63f)){
  Check(F.Vector.Charging&&Pad.TriggerHeld&&F.Vector.Launched[2]==0,TEXT("partial RT retains a live charge"));
  Snap(TEXT("FocusCharge"));
 }
 if(Tap(5.98f))Check(!Pad.TriggerHeld&&!F.Vector.Charging&&F.Vector.Launched[2]==1,TEXT("release fires once"));
 if(Tap(6.09f)){F.Fire=0;F.Swap=0;}
 if(Tap(6.47f)){Check(F.Vector.Charging,TEXT("second live charge"));F.Equip();}
 if(Tap(6.93f)){
  Check(!F.Vector.Charging&&!Pad.TriggerHeld&&F.Ammo>0,TEXT("equip cancels charge without a deferred pull"));
  F.Tune[6]=0;F.Evade=.35f;F.Shock=1;
 }
 if(Tap(7.09f))Check(FMath::Abs(F.Eye->FieldOfView-94.)<.15&&FMath::Abs(F.Eye->GetRelativeLocation().Z-68.)<.01,TEXT("motion disabled during evade"));
 Button(7.32f,EKeys::Gamepad_DPad_Right);
 Button(7.56f,EKeys::Gamepad_Special_Left);
 if(Tap(7.93f)){
  Check(!F.Proof.Active&&Mode.Focus&&Mode.Radial(),TEXT("restore entering control preferences"));
  UE_LOG(LogTemp,Display,TEXT("Focus complete %s"),F.TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
