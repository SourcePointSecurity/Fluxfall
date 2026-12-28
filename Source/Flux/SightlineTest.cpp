#include "Field.h"
#include "Sightline.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>
// Portable tests begin
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSightlineRadial,"Flux.Sightline.Radial",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSightlineRadial::RunTest(const FString& Parameters)
{
 using namespace FluxPad;
 FConfig C;
 TestTrue(TEXT("Classic defaults"),!C.Radial()&&C.V[InvertX]==0&&C.V[ToggleSprint]==0&&C.V[AimSpeed]==.48f&&C.V[AssistGain]==1);
 C.Change(MoveCenter,1);
 TestTrue(TEXT("Inactive rows have no effect"),C.V[MoveCenter]==.13f);
 const FPair Legacy{.75,-.39};
 const FPair Original=Map(C,true,{.62,-.41},Legacy);
 TestTrue(TEXT("Classic retains filtered axes and held LT assist"),Original.X==Legacy.X&&Original.Y==Legacy.Y&&Deliberate(C,{},{}));
 C.Change(Mode,1);
 C.V[MoveCenter]=.45f;C.V[MoveFull]=.55f;
 C.V[LookCenter]=.1f;C.V[LookFull]=.8f;
 TestTrue(TEXT("Independent centers"),Map(C,false,{.20,0},{}).Radius()==0&&Map(C,true,{.2,0},{}).X>.05);
 TestTrue(TEXT("Remain inert in the drift buffer"),!Deliberate(C,{.451,0},{.13,0}));
 TestTrue(TEXT("Strafe or look commands enable assistance"),Deliberate(C,{.48,0},{})&&Deliberate(C,{},{0,.2}));
 for(int Dir=0;Dir<8;++Dir){
  const double Angle=Dir*3.14159265358979323846/4;
  const double X=std::cos(Angle),Y=std::sin(Angle);
  for(int Profile=0;Profile<=3;++Profile){
   bool Bounded=true,AngleStable=true,Endpoints=true;
   double Last=0;
   for(int Percent=0;Percent<=100;++Percent){
    const double R=Percent*.01;
    const FPair V=Radial({X*R,Y*R},.1,.8,Profile);
    const double M=V.Radius();
    Bounded&=M+1.e-12>=Last&&M<=1.+1.e-12&&std::isfinite(M);
    AngleStable&=std::abs(V.X*Y-V.Y*X)<1.e-12&&V.X*X+V.Y*Y>=0;
    Endpoints&=(Percent>10||M==0)&&(Percent<80||std::abs(M-1)<1.e-12);
    Last=M;
   }
   TestTrue(TEXT("Monotone magnitude bounded by 1"),Bounded);
   TestTrue(TEXT("No diagonal distortion or reversal"),AngleStable);
   TestTrue(TEXT("Zero at center, reaches full speed"),Endpoints);
  }
 }
 TestTrue(TEXT("Diagonal clamped by radius"),std::abs(Radial({1,1},.1,1,Linear).Radius()-1)<1.e-12);
 TestTrue(TEXT("Response presets ordered at midpoint"),Shape(.5,Precision)<Shape(.5,Balanced)&&Shape(.5,Balanced)<Shape(.5,Linear)&&Shape(.5,Linear)<Shape(.5,Quick));
 C.Change(InvertX,1);
 TestTrue(TEXT("Invert right stick horizontal only"),Map(C,true,{1,1},{}).X<0&&Map(C,true,{1,1},{}).Y>0&&Map(C,false,{1,1},{}).X>0);
 C.V[LookCenter]=std::numeric_limits<float>::quiet_NaN();C.V[LookFull]=-3;C.V[Curve]=9;C.V[AimSpeed]=999;C.V[AssistGain]=-1;
 C.Clamp();
 TestTrue(TEXT("Invalid config recovers safely"),C.V[LookCenter]==.13f&&C.V[LookFull]==.55f&&C.V[Curve]==3&&C.V[AimSpeed]==1&&C.V[AssistGain]==0);
 TestTrue(TEXT("Invalid input cannot propagate"),Radial({std::numeric_limits<double>::quiet_NaN(),0},.1,.8,Linear).Radius()==0);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSightlineResponse,"Flux.Sightline.Response",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSightlineResponse::RunTest(const FString& Parameters)
{
 using namespace FluxPad;
 FConfig C;
 for(int Hz:{20,30,60,90,120,144,240}){
  const double Dt=1./Hz;
  FPair Previous;
  double Yaw=0,Error=4;
  for(int I=0;I<Hz;++I){
   const auto V=Filter(Previous,{.5,.25},Dt);
   Yaw+=225*V.Mean.X*Dt;Previous=V.End;
   Error*=1.-AssistAlpha(1,Dt);
  }
  TestTrue(TEXT("One-second radial turn is frame independent"),std::abs(Yaw-112.5*(1.-1./44.))<1.e-8);
  TestTrue(TEXT("One-second target response is frame independent"),std::abs(Error-4*std::exp(-5.))<1.e-8);
  const auto Stop=Filter(Previous,{},Dt);
  TestTrue(TEXT("Release stops immediately"),Stop.End.Radius()==0&&Stop.Mean.Radius()==0);
 }
 TestTrue(TEXT("Controller ADS default unchanged"),SightMultiplier(C,0)==1&&std::abs(SightMultiplier(C,1)-.48)<1.e-6);
 C.Change(AimSpeed,1);
 TestTrue(TEXT("ADS blends separately from hip"),std::abs(SightMultiplier(C,.5)-.75)<1.e-6);
 TestTrue(TEXT("Zero strength and monotone gain"),AssistAlpha(0,.05)==0&&AssistAlpha(1,.05)<AssistAlpha(1.5,.05));
 bool Running=false;
 TestTrue(TEXT("Hold is not sticky"),Sprint(Running,false,true,true,false,false,false)&&!Running);
 TestTrue(TEXT("Toggle starts on press"),Sprint(Running,true,true,true,false,false,false));
 TestTrue(TEXT("Toggle survives release"),Sprint(Running,true,false,false,false,false,false));
 TestTrue(TEXT("Second press stops"),!Sprint(Running,true,true,true,false,false,false));
 Running=true;
 TestTrue(TEXT("Aiming cancels toggle"),!Sprint(Running,true,true,true,false,true,false)&&!Running);
 Running=true;
 TestTrue(TEXT("Equip cancels toggle"),!Sprint(Running,true,false,false,false,false,true)&&!Running);
 TestTrue(TEXT("A held menu click is ignored"),!Sprint(Running,true,true,true,true,false,false)&&!Running);
 return true;
}
// Portable tests end
#endif

// -FluxTrial -FluxSightline [-FluxShots]. Controller events reach the next player-input tick.
void AField::SightlineTest(float Previous)
{
#if !UE_BUILD_SHIPPING
 if(!Test||!TrialMode)return;
 auto* PC=CastChecked<APlayerController>(Controller);
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float At){return Previous<At&&Clock>=At;};
 auto During=[&](float A,float B){return Clock>=A&&Clock<B;};
 auto Button=[&](float At,FKey K){
  if(Tap(At)||Tap(At+.075f)){
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  }
 };
 auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,Clock-Previous,1,FPlatformTime::Cycles64()));};
 auto Check=[&](bool Good,const TCHAR* What){
  if(Good){UE_LOG(LogTemp,Display,TEXT("Sightline OK %s"),What);}
  else{
   TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Sightline FAILED %s t=%.2f page=%d row=%d menu=%d raw=%.3f mapped=%.3f aim=%.3f"),
    What,Clock,int32(PadFeel.Page),PadFeel.Row,int32(Menu),PadFeel.LookRaw.X,PadFeel.Look.X,Aim);
  }
 };
 auto Capture=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  }
 };
 const bool HeldOpen=During(3.12f,4.10f),HeldCombat=During(6.26f,7.35f);
 const bool HoldingAim=During(7.55f,8.90f);
 Axis(EKeys::Gamepad_RightTriggerAxis,HeldOpen||HeldCombat?1.f:0.f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,HeldOpen||HeldCombat||HoldingAim?1.f:0.f);
 Axis(EKeys::Gamepad_LeftX,HeldOpen||HeldCombat?-.48f:0.f);
 Axis(EKeys::Gamepad_LeftY,HeldOpen||HeldCombat?.39f:During(8.02f,8.56f)?.38f:0.f);
 Axis(EKeys::Gamepad_RightX,HeldOpen||HeldCombat?.60f:During(4.88f,5.13f)?.20f:0.f);
 Axis(EKeys::Gamepad_RightY,HeldOpen||HeldCombat?-.42f:0.f);
 if(Tap(.08f)){
  Check(!Ready&&!Settings&&!PadFeel.Config.Radial()&&Tune[3]==.13f&&Tune[7]==.45f,TEXT("disposable title with original defaults"));
 }
 Button(.12f,EKeys::Gamepad_Special_Left);
 Button(.34f,EKeys::Gamepad_RightShoulder);
 if(Tap(.52f)){Check(Settings&&PadFeel.Page&&PadFeel.Row==0,TEXT("bumper enters lab"));Capture(TEXT("SightlineClassic"));}
 Button(.60f,EKeys::Gamepad_DPad_Down);
 Button(.78f,EKeys::Gamepad_DPad_Right);
 if(Tap(.92f)){Check(!PadFeel.Config.Radial()&&PadFeel.Row==0,TEXT("inactive row points to explicit opt-in"));}
 Button(.97f,EKeys::Gamepad_DPad_Right);
 Button(1.14f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(1.28f)){Check(PadFeel.Config.Radial()&&PadFeel.ConfirmReset,TEXT("first reset requires confirmation"));}
 Button(1.34f,EKeys::Gamepad_FaceButton_Left);
 if(Tap(1.49f)){Check(!PadFeel.Config.Radial()&&!PadFeel.ConfirmReset&&Tune[3]==.13f,TEXT("second reset restores page two only"));}
 Button(1.55f,EKeys::Gamepad_DPad_Right);
 Button(1.75f,EKeys::Gamepad_DPad_Up);
 Button(1.95f,EKeys::Gamepad_DPad_Right);
 Button(2.13f,EKeys::Gamepad_DPad_Down);
 Button(2.30f,EKeys::Gamepad_DPad_Down);
 Button(2.46f,EKeys::Gamepad_DPad_Right);
 Button(2.65f,EKeys::Gamepad_DPad_Down);
 Button(2.84f,EKeys::Gamepad_DPad_Down);
 Button(3.02f,EKeys::Gamepad_DPad_Down);
 Button(3.20f,EKeys::Gamepad_DPad_Down);
 Button(3.38f,EKeys::Gamepad_DPad_Left);
 if(Tap(3.62f)){
  Check(PadFeel.Row==FluxPad::Curve&&PadFeel.Config.V[FluxPad::Curve]==float(FluxPad::Quick)&&PadFeel.Config.V[FluxPad::MoveCenter]==.14f&&PadFeel.Config.V[FluxPad::ToggleSprint]==1,TEXT("wrap sprint, isolated move zone and quick response"));
  Check(PadFeel.LookRaw.X>.4&&PadFeel.LookRaw.Y<-.25&&PadFeel.MoveRaw.X<-.2&&PadFeel.MoveRaw.Y>.2,TEXT("live two-stick input through PlayerInput"));
  Capture(TEXT("SightlineLab"));
 }
 Button(3.78f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(4.f)){
  Check(!Settings&&!Menu&&!Ready&&!PadFeel.Page&&PadFeel.BlockLeft&&PadFeel.BlockRight&&PadFeel.Move.Radius()==0&&PadFeel.Look.Radius()==0,TEXT("held lab inputs cannot deploy from title"));
 }
 Button(4.28f,EKeys::Gamepad_FaceButton_Left);
 Button(4.48f,EKeys::Gamepad_FaceButton_Bottom);
 Button(4.68f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(5.05f)){
  Check(Proof.Active&&Ready&&!Menu&&Bots.Num()==1,TEXT("entered disposable range through picker"));
  Check(PadFeel.LookRaw.X>.18&&PadFeel.LookRaw.X<.22&&PadFeel.Look.X>.10&&Stick.X>.04,TEXT("raw input survives engine component dead zone"));
 }
 if(Tap(5.28f)){Check(Stick.IsNearlyZero(),TEXT("release stops right-stick turn"));}
 Button(5.32f,EKeys::Gamepad_LeftThumbstick);
 if(Tap(5.51f)){
  Check(PadFeel.Sprinting,TEXT("toggle persists after L3 release"));
  Equip();Check(!PadFeel.Sprinting,TEXT("weapon equip clears sprint"));
 }
 Button(5.95f,EKeys::O);
 Button(6.12f,EKeys::E);
 Button(6.30f,EKeys::Down);
 Button(6.49f,EKeys::Right);
 if(Tap(6.63f)){Check(Settings&&PadFeel.Page&&PadFeel.Config.V[FluxPad::AimSpeed]==.50f,TEXT("keyboard page and slider in range"));}
 Button(6.69f,EKeys::Escape);
 Button(6.90f,EKeys::Gamepad_LeftShoulder);
 Button(7.10f,EKeys::Gamepad_DPad_Up);
 if(Tap(7.29f)){
  Check(!Menu&&!Tree&&!Settings,TEXT("held trigger chord cannot open another menu"));
  Check(!Firing&&!Proof.Current.Started&&PadFeel.BlockRight&&BlockTrigger,TEXT("held right trigger cannot fire or start the lane"));
  // Both ready timers tick below zero on each simulation frame, including in the range.
  Check(Heal<=0&&Pulse<=0&&!SpellAim&&PadFeel.BlockLeft,TEXT("held left trigger chord cannot cast or heal"));
  Check(Stick.IsNearlyZero()&&PadFeel.BlockLook&&PadFeel.BlockMove,TEXT("held sticks still wait for center after leaving the lab"));
 }
 if(Tap(7.56f)&&Bots.Num()){
  FRotator ToTarget=(Wildhunt::Aim(Bots[0])-Eye->GetComponentLocation()).Rotation();
  ToTarget.Yaw+=2.;PC->SetControlRotation(ToTarget);
 }
 if(Tap(7.94f)){Check(Aim>.85f&&!PadFeel.Assisted&&!PadFeel.BlockLeft&&!PadFeel.BlockRight,TEXT("radial stationary LT stays still after re-arm"));}
 if(Tap(8.38f)){
  Check(PadFeel.Assisted&&Aim>.9f,TEXT("deliberate movement enables assistance on visible target"));
  Capture(TEXT("SightlineAim"));
 }
 if(Tap(8.77f)&&Bots.Num()){
  auto& Target=Bots[0];
  const FVector Origin=Eye->GetComponentLocation(),Goal=Wildhunt::Aim(Target);
  auto Probe=[&](){
   FRotator Angles=(Goal-Origin).Rotation();
   Angles.Yaw+=3.;const double Initial=Angles.Yaw;
   PadFeel.Assist(*this,Angles,1.f/60,true);
   return PadFeel.Assisted&&Angles.Yaw<Initial;
  };
  Check(!Probe(),TEXT("no residual pull after movement stops"));
  PadFeel.Config.V[FluxPad::Mode]=0;
  Check(Probe(),TEXT("classic keeps idle assist on visible target"));
  PadFeel.Config.V[FluxPad::Mode]=1;
  PadFeel.MoveRaw={0,.6};
  Check(Probe(),TEXT("same target with radial movement"));
  PadFeel.Config.V[FluxPad::AssistGain]=0;
  Check(!Probe(),TEXT("zero strength disables aim correction"));
  PadFeel.Config.V[FluxPad::AssistGain]=1;
  Tune[5]=0;
  Check(!Probe(),TEXT("general assist switch overrides strength"));Tune[5]=1;
  Target.Cloaked=true;Check(!Probe(),TEXT("cloaked target excluded"));Target.Cloaked=false;
  auto& Screen=Squad.Panel;
  Screen.Owner=Target.Actor;Screen.Ward=Target.Actor;
  Screen.Center=(Origin+Goal)*.5;Screen.Normal=FVector(-1,0,0);Screen.Right=FVector(0,1,0);
  Screen.HP=Screen.Max=100;Screen.Life=1;
  Check(!Probe(),TEXT("one-way panel blocks correction"));
  Screen.Normal=-Screen.Normal;
  Check(Probe(),TEXT("back side of panel is clear"));Squad.Reset();
  auto* Wall=NewObject<UBoxComponent>(GetWorld()->GetWorldSettings());
  Wall->SetBoxExtent(FVector(20,200,220));
  Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
  Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Wall->SetWorldLocation((Origin+Goal)*.5);Wall->RegisterComponent();
  Check(!Probe(),TEXT("real visibility blocker prevents correction"));
  Wall->DestroyComponent();
  Check(Probe(),TEXT("assistance resumes when cover is removed"));
 }
 Button(9.06f,EKeys::Gamepad_DPad_Right);
 Button(9.26f,EKeys::Gamepad_Special_Left);
 if(Tap(9.56f)){
  Check(!Proof.Active&&!Ready&&!Settings&&!Story&&PadFeel.Config.V[FluxPad::AimSpeed]==.48f&&PadFeel.Config.Radial()&&PadFeel.Config.V[FluxPad::MoveCenter]==.14f,TEXT("Proofroom restores the entering settings"));
  UE_LOG(LogTemp,Display,TEXT("Sightline complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
