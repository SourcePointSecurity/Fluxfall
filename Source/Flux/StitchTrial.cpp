#include "Crossstitch.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
// Two identical sight lines. Player damage and crit detection come from Shoot
// and ShotCredit. Fixtures place ordinary actors and launch real enemy bolts.
void FluxStitchTrial(AField& F,float Previous)
{
 struct FRun {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Checks=0,Shots=0;
  bool Done=false;
 };
 static FRun Run;
 if(Previous<=0||Run.Owner.Get()!=&F){Run={};Run.Owner=&F;Run.Profile=F.P.Get();}
 if(Run.Done)return;
 const float T=F.Clock;
 auto& S=F.Stitch;
 auto Stop=[&](bool OK){
  Run.Done=true;F.Rejoin.Sim={};
  if(OK&&!F.TrialFail){
   UE_LOG(LogTemp,Display,TEXT("StitchTrial complete PASS checks=%d shots=%d"),Run.Checks,Run.Shots);
  }else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("StitchTrial complete FAIL t=%.3f checks=%d lines=%d cuts=%d"),T,Run.Checks,S.Lines,S.Cuts);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||F.TrialFail||!PC||!F.P||F.P.Get()!=Run.Profile.Get()||F.Story||
    F.Practice||F.Proof.Active||T>18||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxStitch"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(false);return;}
 auto& P=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&Stamp<=T;};
 auto Check=[&](bool OK,const TCHAR* What){
  ++Run.Checks;
  if(OK){UE_LOG(LogTemp,Display,TEXT("StitchTrial OK %s"),What);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("StitchTrial FAIL %s at %.2f ammo=%d rank=%d active=%f mark=%f tags=%d guard=%d"),
    What,T,F.Ammo,P.PrecisionRank(0),S.Time.Field,S.Time.Primed,S.Time.Tagged,int(S.Time.Guard));
  }
 };
 auto Snap=[&](const TCHAR* Tag){
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("overlapping captures"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
   FString::Printf(TEXT("Stitch%s.png"),Tag),false,false);++Run.Shots;
 };
 auto Axis=[&](FKey Button,float Value){
  PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Button,Value,T-Previous,1,FPlatformTime::Cycles64()));
 };
 for(int Case=0;Case<2;++Case){
  const float Start=.12f+Case*6.f;
  const float Age=T-Start;
  if(Age<0||Age>5.95f)continue;
  if(At(Start)){
   F.Rejoin.Sim={};F.Menu=false;F.Ready=true;P.JourneyId=1;P.Wave=1;P.TrekPaid=0;
   P.TrekHall=1;P.TrekLane=2;P.TrekGun=0;P.TrekSeals=0;
   P.CampaignSeed=F.Seed=757;P.CacheWave=0;P.Level=60;P.Hero=0;P.Spec=0;P.Equipped=0;
   P.Rolls[0].PrecisionXP=Case?70:10;
   F.Sector();F.Spawn=120;
   F.AddBot(0);F.AddBot(1);
   Check(F.Bots.Num()==3&&!F.Trek.Pending&&!F.Menu&&!S.Lines&&!S.Time.Lock,TEXT("signed expedition starts clean"));
   for(auto& B:F.Bots){B.HP=B.Max=99999;B.Stun=0;}
   F.Ammo=20;F.Mags.Add(0,F.Ammo);F.Aim=0;F.Fire=0;
  }
  if(F.Bots.Num()!=3){Stop(false);return;}
  F.Spawn=120;
  F.GetCharacterMovement()->StopMovementImmediately();
  F.SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  for(int I=0;I<3;++I){
   auto& B=F.Bots[I];
   B.Pos=B.Prev=F.Nav.OnFloor(FVector(730,I==0?-202:I==1?202:0,0));
   B.Attack=120;B.Wind=B.Dash=0;
   B.StitchProtected=I==2&&Age<2.75f;
   F.Anim(B,1.f/60.f,0);
  }
  const int Target=Age<1.65f?0:Age<2.47f?1:2;
  PC->SetControlRotation((F.Bots[Target].At(Target==2?119:174)-F.Eye->GetComponentLocation()).Rotation());
  const bool Down=(Age>.61f&&Age<.94f)||(Age>1.95f&&Age<2.27f);
  Axis(EKeys::Gamepad_LeftTriggerAxis,Age<2.38f?.95f:0.f);
  Axis(EKeys::Gamepad_RightTriggerAxis,Case&&Down?.93f:0.f);
  if(!Case){
   F.Rejoin.Sim.Enabled=true;F.Rejoin.Sim.Focus=true;F.Rejoin.Sim.Click=Down;
  }
  if(At(Start+1.34f)){
   Check(F.Ammo<20&&S.Time.Primed>0&&!S.Lines&&P.Roll(0).PrecisionXP>(Case?70:10),
    TEXT("repeated critical hits on one foe retain one anchor"));
   if(Case)Snap(TEXT("Prime"));
  }
  if(At(Start+2.64f)){
   Check(S.Lines==1&&S.Time.Field>0&&S.Time.Guard==bool(Case)&&S.Time.Tagged==0,
    TEXT("distinct target links once, protected runner remains free"));
   F.Bolt(FVector(1020,0,108),FVector(0,0,108),920,1);
   F.Bolts.Last().StitchProtected=true;
  }
  if(At(Start+3.21f)){
   Check(S.Time.Tagged==1&&S.Time.Hold[0]>0&&!S.Cuts&&S.Time.Guard==bool(Case),
    TEXT("normal crossing slows once, protected projectile bypasses"));
   if(Case)Snap(TEXT("Line"));
   F.Bolt(FVector(1020,0,108),FVector(0,0,108),820,1);
  }
  if(At(Start+3.65f)){
   Check(S.Cuts==Case&&!S.Time.Guard,TEXT("only rank three cuts incoming ordinary bolt"));
   if(Case)Snap(TEXT("Cut"));
   F.Bolt(FVector(1020,0,108),FVector(0,0,108),820,1);
  }
  if(At(Start+4.70f))Check(S.Time.Tagged==1&&S.Time.Hold[0]<=0&&S.Cuts==Case,
    TEXT("standing in line never renews slow or grants another cut"));
  if(At(Start+5.55f)){
   Check(!S.Time.Field&&S.Time.Lock>0&&!S.Time.Tagged&&S.Lines==1&&S.Cuts==Case,
    TEXT("field expires on schedule, recovery remains"));
   F.Rejoin.Sim={};
  }
 }
 if(At(11.94f))Stop(Run.Checks==14);
}
#endif
