#include "Field.h"

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"

// -FluxTrial -FluxPadJourney -RenderOffscreen. Controller events enter through
// PlayerInput. The disconnect is a final neutral sample plus a local status
// observation. Never map a device or change the host's input configuration.
void FluxPadJourneyTrial(AField& F,float Previous)
{
 using FluxRoute::EState;
 struct FRun {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Magazine=0,PausedAmmo=0,IdleAmmo=0,Checks=0;
  float PausedAge=0;
  bool Done=false,Pulled=false;
 };
 static FRun Run;
 if(Run.Owner.Get()!=&F||Previous<=0){
  Run=FRun{};Run.Owner=&F;Run.Profile=F.P.Get();
 }
 if(Run.Done)return;
 const float T=F.Clock;
 auto Finish=[&](bool Passed){
  Run.Done=true;
  if(!Passed||F.TrialFail){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("PadJourney complete FAIL t=%.3f checks=%d"),T,Run.Checks);
  }else{
   UE_LOG(LogTemp,Display,TEXT("PadJourney complete PASS checks=%d"),Run.Checks);
  }
  // Only the offscreen test runner terminates. The title's production
  // Store / quit branch stays disabled throughout the test.
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||!F.P||Run.Profile.Get()!=F.P.Get()||F.Story||F.Practice||
    F.Proof.Active||F.Dead||F.Clear||F.TrialFail||T>11.f||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxPadJourney"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
  Finish(false);return;
 }
 auto Check=[&](bool Pass,const TCHAR* Case){
  ++Run.Checks;
  if(Pass){UE_LOG(LogTemp,Display,TEXT("PadJourney OK %s"),Case);}
  else{
   UE_LOG(LogTemp,Error,TEXT("PadJourney FAIL %s t=%.3f ready=%d menu=%d prompt=%d block=%d ammo=%d"),
    Case,T,int(F.Ready),int(F.Menu),int(F.ConfirmQuit),int(F.PadFeel.BlockRight),F.Ammo);
   F.TrialFail=true;
  }
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 const auto At=[&](float Moment){return Previous<Moment&&T>=Moment;};
 const auto During=[&](float Start,float End){return T>=Start&&T<End;};
 auto Tap=[&](float Moment,FKey Key){
  if(At(Moment)||At(Moment+.085f)){
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(Moment)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  }
 };
 auto Axis=[&](FKey Key,float Value){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,FMath::Max(.001f,T-Previous),1,FPlatformTime::Cycles64()));
 };
 auto Title=[&](){return !F.Ready&&!F.Menu&&!F.Settings&&!F.ConfirmQuit;};
 auto Playing=[&](){return F.Ready&&!F.Menu&&!F.Settings&&!F.ConfirmQuit;};
 auto& Status=F.PadLink.Status;
 const FKey View=EKeys::Gamepad_Special_Left,Menu=EKeys::Gamepad_Special_Right;
 const FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 // Keep the starter encounter isolated from deaths and extra spawns.
 F.Evade=30;F.Spawn=99;
 const bool Fire=During(.51f,.99f)||During(1.49f,2.78f)||During(3.57f,4.16f)||
   During(4.40f,4.82f)||During(5.08f,5.61f)||During(6.78f,7.04f)||During(8.f,8.85f);
 Axis(EKeys::Gamepad_RightTriggerAxis,Fire?1.f:0.f);
 // The Windows backend reports an analog axis and a threshold key.
 if(Run.Pulled!=Fire){
  Run.Pulled=Fire;
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightTrigger,Fire?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 }
 Axis(EKeys::Gamepad_LeftY,During(5.08f,5.61f)?.72f:0.f);
 if(At(.15f)){
  Run.Magazine=F.Ammo;
  Check(Title()&&Run.Magazine>8&&F.P->Equipped==0,TEXT("Disposable starter title"));
 }
 Tap(.25f,View);
 if(At(.43f))Check(F.Settings&&F.Menu&&!F.Ready,TEXT("View opens controls"));
 Tap(.68f,B);
 if(At(.89f))Check(Title()&&F.PadFeel.BlockRight,TEXT("Returning from controls with RT held"));
 Tap(1.18f,A);
 if(At(1.38f))Check(Playing()&&!F.PadFeel.BlockRight,TEXT("A deploy and neutral trigger"));
 Tap(1.92f,Menu);
 if(At(2.10f)){
  Run.PausedAmmo=F.Ammo;Run.PausedAge=F.Age;
  Check(F.Menu&&!F.Tree&&!F.Workshop.Active&&F.Ammo<Run.Magazine,TEXT("Menu pauses real starter fire"));
 }
 if(At(2.30f))Check(F.Menu&&Run.PausedAmmo==F.Ammo&&Run.PausedAge==F.Age,TEXT("Held RT cannot advance encounter or spend ammo"));
 Tap(2.38f,View);
 if(At(2.62f))Check(Title()&&F.PadFeel.BlockRight,TEXT("View returns home without automatic redeploy"));
 if(At(2.95f)){
  Check(Title()&&!F.PadFeel.BlockRight,TEXT("Release clears the home fence"));
  Run.Magazine=F.Ammo;
 }
 Tap(3.02f,B);
 if(At(3.22f))Check(F.ConfirmQuit&&!F.Ready,TEXT("B opens quit confirmation"));
 Tap(3.29f,A);
 if(At(3.49f))Check(F.ConfirmQuit&&!F.Ready,TEXT("Synthetic confirm cannot save or quit"));
 Tap(3.79f,B);
 if(At(4.01f))Check(Title()&&F.PadFeel.BlockRight,TEXT("Cancel keeps title despite a new held RT"));
 if(At(4.34f))Check(Title()&&!F.PadFeel.BlockRight,TEXT("Re-arm after cancel"));
 if(At(4.66f))Check(Playing()&&F.BlockTrigger&&!F.Firing&&F.Ammo==Run.Magazine,TEXT("Fresh RT deploy without firing"));
 if(At(4.99f))Check(Playing()&&!F.BlockTrigger,TEXT("Fresh deploy trigger released"));
 if(At(5.43f)){
  Check(F.Firing&&F.Ammo<Run.Magazine&&F.PadFeel.MoveRaw.Y>.25,TEXT("Second RT fires while moving"));
  Status.Observe(EState::Ready,T,true,false,true);
 }
 if(At(5.73f)){
  Status.Observe(EState::Missing,T,false,false,true);
  Run.IdleAmmo=F.Ammo;
  Check(Status.Suspect&&Status.Ready()&&!F.Firing&&!F.PadFeel.TriggerHeld,TEXT("Final neutral sample stops automatic fire before notice"));
 }
 if(At(6.01f)){
  Status.Observe(EState::Missing,T,false,false,true);
  Check(Status.Warn(T)&&Playing()&&F.PadFeel.MoveRaw.Radius()<.01&&F.Ammo==Run.IdleAmmo,TEXT("Confirmed loss changes guidance only"));
 }
 // A gamepad event can arrive before the next quarter-second route poll.
 Tap(6.15f,Menu);
 if(At(6.34f)){
  Check(F.Menu&&Status.Warn(T),TEXT("First pad event still opens armory during stale notice"));
  Status.Observe(EState::Ready,T,false,false,false);
  Check(!Status.Warn(T)&&Status.Ready(),TEXT("Reassignment clears the warning"));
 }
 Tap(6.45f,B);
 if(At(6.65f))Check(Playing()&&F.DashCD<=0&&F.Ammo==Run.IdleAmmo,TEXT("B resumes without dash or shot"));
 if(At(7.18f))Check(Playing()&&F.Ammo<Run.IdleAmmo,TEXT("Fresh RT fires after reconnect"));
 Tap(7.26f,Menu);Tap(7.54f,View);
 if(At(7.74f)){
  Check(Title(),TEXT("Second home transition"));
  Run.Magazine=F.Ammo;
 }
 Tap(7.82f,B);
 if(At(8.03f))Check(F.ConfirmQuit,TEXT("Quit confirmation repeats"));
 Tap(8.10f,A);Tap(8.10f,B);
 if(At(8.32f))Check(Title()&&F.PadFeel.BlockRight,TEXT("Cancel wins simultaneous A and B"));
 Tap(8.42f,A);
 if(At(8.71f))Check(Playing()&&!F.Firing&&F.Ammo==Run.Magazine,TEXT("Deliberate A stays available under the trigger fence"));
 if(At(9.02f))Finish(Playing()&&!F.PadFeel.BlockRight&&Run.Checks==25);
}
#endif
