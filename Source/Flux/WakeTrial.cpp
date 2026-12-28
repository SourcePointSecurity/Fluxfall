#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"

// Existing throwaway test profile only. Skip the ordinary combat between
// junctions, but use the real signing, settlement, casting and bolt code.
void FluxWakeTrial(AField& F,float Previous)
{
 struct FRehearsal{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Checks=0,Views=0;
  float Countdown=0;
  bool Done=false;
 };
 static FRehearsal Run;
 if(Previous<=0||Run.Owner.Get()!=&F){Run=FRehearsal{};Run.Owner=&F;Run.Profile=F.P.Get();}
 if(Run.Done)return;
 const float T=F.Clock;
 auto Stop=[&](bool Success){
  Run.Done=true;
  if(Success&&!F.TrialFail){
   UE_LOG(LogTemp,Display,TEXT("WakeTrial complete PASS checks=%d views=%d"),Run.Checks,Run.Views);
  }else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("WakeTrial complete FAIL t=%.2f checks=%d"),T,Run.Checks);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.TrialFail||F.Proof.Active||F.Practice||!F.P||F.Story||
    Run.Profile.Get()!=F.P.Get()||T>16||!FParse::Param(FCommandLine::Get(),TEXT("FluxWake"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(false);return;}
 auto& P=*F.P;
 auto& W=F.Trek.Wake;
 const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto At=[&](float Time){return Previous<Time&&Time<=T;};
 auto Check=[&](bool OK,const TCHAR* Note){
  ++Run.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("WakeTrial FAIL %s t=%.2f wave=%d pick=%d worn=%d primed=%d active=%d"),Note,T,P.Wave,W.Pick,P.WakeWorn,W.Window.Primed,W.Window.Active);
  }else{
   UE_LOG(LogTemp,Display,TEXT("WakeTrial OK %s"),Note);
  }
 };
 auto Snap=[&](const TCHAR* Tag){
  if(!Shots)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture overlap"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
   FString::Printf(TEXT("Wake%s.png"),Tag),false,false);
  ++Run.Views;
 };
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Time,FKey K){
  if(At(Time)||At(Time+.07f))PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,
    At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,V,T-Previous,1,FPlatformTime::Cycles64()));};
 if(At(.09f)){
  F.Ready=true;P.JourneyId=1;P.Wave=1;P.TrekPaid=P.TrekHall=0;
  P.WakeWorn=0;P.WakeTrack=1;P.WakeStudy.Reset();F.Sector();
 }
 F.Spawn=90;
 for(auto& Enemy:F.Bots)Enemy.Stun=10.f;
 Axis(EKeys::Gamepad_RightX,T>.37f&&T<.82f?.96f:0.f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,(T>2.55f&&T<2.98f)||(T>3.58f&&T<3.98f)?1.f:0.f);
 if(At(.86f)){
  Check(F.Trek.Choosing(F)&&W.Pick==2&&!P.WakeWorn,TEXT("hold browses exactly one entry"));
  Snap(TEXT("Choice"));
 }
 Key(.92f,EKeys::G);
 if(At(1.1f))Check(!F.Menu&&!F.Tree&&W.Notice>0&&!P.WakeWorn&&P.TrekPaid==0,TEXT("locked G never opens the spellbook or buys a grant"));
 Key(1.22f,EKeys::Gamepad_FaceButton_Bottom);
 auto ClearKeep=[&](int Wave,int Mask){
  P.Wave=Wave;P.TrekSeals=Mask;F.Sector();
  F.Clear=true;F.Wait=2.f;
  F.Trek.Finish(F);
  const auto Ledger=P.WakeStudy;
  F.Trek.Finish(F);
  Check(P.WakeStudy==Ledger&&!W.Prize.IsEmpty()&&P.TrekPaid==Wave/4,TEXT("single payment from keep ledger"));
 };
 if(At(1.48f)){
  Check(!F.Trek.Pending&&P.WakeTrack==2&&Driftbound::Signed(P)&&!P.TrekPaid,TEXT("signing binds the preview"));
  ClearKeep(4,0);
  Check(Wakecraft::Study(P,1)==3&&!P.WakeWorn,TEXT("starter pattern with no seals, no auto equip"));
 }
 if(At(1.91f))Snap(TEXT("Found"));
 if(At(2.24f)){P.Wave=5;F.Sector();}
 if(At(3.07f)){
  Check(F.Trek.Choosing(F)&&W.Pick==2&&P.WakeWorn==2,TEXT("held LT equips once"));
  Snap(TEXT("Worn"));
 }
 Key(3.25f,EKeys::Enter);
 if(At(3.48f)){
  Check(!F.Trek.Pending&&Driftbound::Signed(P),TEXT("keyboard commits normal route"));
  PC->SetControlRotation(FRotator(16,0,0));
  F.Magic.Mana=F.Magic.MaxMana;
  F.Magic.Cooldown[P.SpellSlot(1)]=0;
 }
 Key(3.79f,EKeys::Gamepad_RightShoulder);
 if(At(4.05f)){
  Check(W.Window.Primed==2&&W.School==P.SpellSlot(1),TEXT("real LT and RB cast primes Screen"));
  PC->SetControlRotation(FRotator::ZeroRotator);
 }
 Key(4.22f,EKeys::Gamepad_FaceButton_Right);
 if(At(4.74f)){
  Check(W.Left&&W.Window.Active==2&&W.Window.Charges==2,TEXT("physical dash leaves the trail"));
  PC->SetControlRotation(FRotator(-19,180,0));
 }
 if(At(5.02f))Snap(TEXT("Trail"));
 if(At(5.16f)){
  const FVector Mid=(W.Origin+W.Tip)*.5;
  const FVector Side=(W.Tip-W.Origin).GetSafeNormal2D().RotateAngleAxis(90,FVector::UpVector);
  F.Bolt(Mid+Side*195,Mid,1100.f,1.f);
 }
 if(At(5.55f)){
  Check(W.Window.Charges==1,TEXT("one crossing bolt caught once"));
  Run.Countdown=W.Window.Lock;
 }
 Key(5.66f,EKeys::Gamepad_Special_Right);
 if(At(6.02f))Check(F.Menu&&W.Window.Charges==1&&W.Window.Lock>=Run.Countdown-.2f,TEXT("armory pauses wake lifetime"));
 Key(6.18f,EKeys::Gamepad_Special_Right);
 if(At(6.52f)){
  Check(!F.Menu&&W.Window.Charges==1,TEXT("armory closed without losing the trail"));
  const FVector Mid=(W.Origin+W.Tip)*.5;
  Check(W.Stop(F,Mid+FVector(0,120,0),Mid)&&!W.Stop(F,Mid+FVector(0,120,0),Mid),TEXT("no third block"));
  W.Cast(F,0);Check(!W.Window.Primed&&W.Window.Lock>0,TEXT("cooldown survives exhaustion"));
  ClearKeep(8,7);
  Check(P.WakeWorn==2&&Wakecraft::Learned(P,5),TEXT("alternate never replaces the player's choice"));
 }
 if(At(6.97f)){P.Wave=9;F.Sector();}
 if(At(7.36f)){
  Check(W.Pick==5&&P.WakeWorn==2&&!W.Window.Lock,TEXT("preview new option at the junction"));
  Snap(TEXT("Master"));
 }
 Key(7.48f,EKeys::G);Key(7.77f,EKeys::J);Key(8.04f,EKeys::L);
 if(At(8.27f)){
  Check(W.Pick==5&&P.WakeWorn==5&&F.Trek.Choosing(F)&&!F.Menu,TEXT("keyboard wear and browse preserve the junction"));
 }
 Key(8.45f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(8.82f)){
  // Isolated status probes after earning and wearing Screen/Aegis through the
  // normal keep path. Exercise every other choice with the actual effect code.
  if(F.Bots.IsEmpty()||!Driftbound::Signed(P)||F.Trek.Pending){Stop(false);return;}
  auto& Target=F.Bots[0];
  P.WakeStudy.Init(7,3);
  const FVector Start=F.GetActorLocation();
  auto Place=[&](const FVector& AtPoint){
   F.SetActorLocation(AtPoint,false,nullptr,ETeleportType::TeleportPhysics);
   F.GetCharacterMovement()->StopMovementImmediately();
  };
  for(int Id:{1,4,3,6,5}){
   Place(Start);
   W.Window={};P.WakeWorn=Id;
   F.Magic.Mana=22.f;F.Magic.Cooldown[1]=6.f;F.Magic.Cooldown[0]=7.f;
   F.Shield=0;Target.Pos=Start+FVector(132,0,-98);Target.Stun=0;
   W.Cast(F,1);W.Dash(F);
   Place(Start+FVector(282,0,0));W.Tick(F,.04f);
   if(Id==1||Id==4){
    Check(Target.Stun>1.f&&W.Window.Charges==(Id==1?1:0)&&
      F.Magic.Mana==(Id==4?28.f:22.f),TEXT("snare or anchor applied to a real ordinary actor"));
    Target.Stun=0;W.Tick(F,.04f);
    Check(W.Window.Charges==(Id==1?1:0),TEXT("one actor cannot consume both catches"));
   }else if(Id==5){
    const FVector Center=(W.Origin+W.Tip)*.5;
    Check(W.Stop(F,Center+FVector(0,120,0),Center)&&!W.Window.Active&&
     FMath::IsNearlyEqual(F.Shield,.09f*P.MaxHP()),TEXT("Aegis converts one bolt to shield"));
   }else{
    W.Tick(F,.24f);
    Check(W.Window.Active==Id&&F.Magic.Mana==22.f,TEXT("dash does not itself count as a return"));
    Place(Start);W.Tick(F,.04f);
    Check(!W.Window.Active&&F.Magic.Mana==(Id==3?37.f:22.f)&&F.Magic.Cooldown[1]==(Id==6?3.5f:6.f)&&
     F.Magic.Cooldown[0]==7.f,TEXT("retrace restores only chosen resource or priming school"));
   }
  }
  Stop(!Shots||Run.Views==5);
 }
}
#endif
