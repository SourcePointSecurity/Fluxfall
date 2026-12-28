#include "Field.h"
#include "Campaign.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// Controlled attack windows over real sector geometry, warnings, action,
// damage, inventory and presentation. Inject damage to isolate thresholds
// from weapon rolls. The movement inputs use the normal gamepad axis route.
void FluxBossPactTrial(AField& F,float Previous)
{
 enum EPlay {Prepare,Start,Tell,Respond,After,Chest};
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  float Since=0,StartHP=0;
  FVector Home=FVector::ZeroVector;
  int32 Index=0,Round=0,Checks=0,Views=0,Zones=0,Marks=0,Evades=0,Cuts=0,Strikes=0,Prizes=0;
  int32 Baseline=0,Peak=0;
  bool FirstStorm=false,Finished=false,Photo=false;
  EPlay Step=Prepare;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& Pact=F.BossPact;
 auto& Sc=Pact.Score;
 auto End=[&](bool OK,const TCHAR* Why){
  S.Finished=true;F.TrialFail|=!OK;
  if(F.TrialFail){
   UE_LOG(LogTemp,Error,TEXT("BossPact complete FAIL %s step=%d index=%d round=%d time=%.2f age=%.2f hp=%.2f loc=%s hits=%d live=%d placed=%d won=%d zones=%d targets=%d"),
    Why,int(S.Step),S.Index,S.Round,T,F.Age,F.HP,*F.GetActorLocation().ToString(),Sc.Marks,Sc.Live,Sc.Placed,Sc.Won,F.Zones.Num(),F.Bots.Num());
  }else{
   UE_LOG(LogTemp,Display,TEXT("BossPact complete PASS checks=%d views=%d sectors=4 zones=%d peak=%d damage=%d evades=%d breaks=%d payouts=%d saves=0"),
    S.Checks,S.Views,S.Zones,S.Peak,S.Strikes,S.Evades,S.Cuts,S.Prizes);
  }
  FPlatformMisc::RequestExit(false);
 };
 const auto* Flags=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||
    !PC||!F.P||!F.Eye||F.Dead||T>55||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||
    F.P->SaveRevision()||F.SaveFail||!FParse::Param(Flags,TEXT("FluxBossPact"))||
    !FParse::Param(Flags,TEXT("NoGamepad"))||!FParse::Param(Flags,TEXT("RenderOffscreen"))){
  End(false,TEXT("guard"));return;
 }
 auto Check=[&](bool OK,const TCHAR* Text){++S.Checks;if(!OK)End(false,Text);return OK;};
 auto& P=*F.P;
 constexpr int32 Sectors[]={2,3,8,16};
 const int32 Wave=Sectors[S.Index];
 const bool Strong=Wave%4==0;
 const bool Interrupt=Strong&&!(Wave==8&&S.Round==1);
 auto Next=[&](EPlay Step){S.Since=T;S.Step=Step;S.Photo=false;};
 const float Since=T-S.Since;
 auto Axis=[&](float Value){
  PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   Pact.Electric?EKeys::Gamepad_LeftY:EKeys::Gamepad_LeftX,Value,T-Previous,1,FPlatformTime::Cycles64()));
 };
 auto Snap=[&](const TCHAR* Label){
  if(!FParse::Param(Flags,TEXT("FluxShots")))return;
  ++S.Views;
  const auto Path=FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("BossPact%02d_%d%s.png"),Wave,S.Round+1,Label);
  FScreenshotRequest::RequestScreenshot(Path,false,false);
 };
 if(S.Step==Prepare){
  if(Since<.25f)return;
  int32 Seed=757;
  while(!Strong&&FluxRun::NextBoss(Seed,Wave)==Wave)++Seed;
  F.Ready=true;P.CampaignSeed=F.Seed=Seed;P.Level=12;P.Equipped=0;P.Spec=0;P.Wave=Wave;P.PetSlot=0;
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Aim=0;
  if(!Check(F.HasBoss==Strong&&P.EliteRewardWave<Wave&&FBossPact::Eligible(F),TEXT("fresh eligible sector")))return;
  // Same control enemy on all four maps means the window is the only
  // difference in this test. Real roster tests run separately.
  for(auto& B:F.Bots){
   if(B.Beacon)TitanBeam::End(B);
   if(IsValid(B.Actor))B.Actor->Destroy();
  }
  F.Bots.Reset();F.BossPending=false;F.Left=1;F.AddBot(6);F.Left=0;
  if(!Check(F.Bots.Num()==1&&Pact.Main&&Pact.Warden==Strong&&Sc.Goal==(Strong?2:1),TEXT("one live pact")))return;
  auto& B=F.Bots[0];
  const float Base=920*(1+.088f*(Wave-1)+.055f*FMath::Max(0,Wave-15));
  const float Growth=Strong?1+FMath::Min(4.f,.045f*FMath::Max(0,Wave-15)):.48f;
  if(!Check(FMath::IsNearlyEqual(B.Max,Base*Growth*BossPact::Extra(Wave,Strong),.1f)&&B.Max==B.HP,TEXT("scaled health")))return;
  S.Round=0;S.Baseline=P.Alloy;
  Next(Start);
 }
 if(S.Step==Chest){
  if(Since<.34f)return;
  if(!Check(F.Clear&&F.Wait>0&&P.Wave==Wave+1&&P.EliteRewardWave==Wave&&Pact.Paid&&Pact.Defeated,TEXT("sector advance")))return;
  Snap(TEXT("Receipt"));
  if(++S.Index==4){End(S.Strikes==1&&S.Evades==2&&S.Cuts==3&&S.Prizes==4,TEXT("coverage"));return;}
  Next(Prepare);return;
 }
 if(!Check(F.Bots.Num()==1&&F.Bots[0].HP>0&&!F.Menu&&!F.Clear,TEXT("active boss")))return;
 auto& B=F.Bots[0];
 B.Pos=B.Prev=F.Nav.OnFloor(FVector(1160,0,0));B.Attack=99;B.Turn=180;
 if(S.Step==Start){
  PC->SetControlRotation(FRotator(-13,0,0));F.GetCharacterMovement()->StopMovementImmediately();
  F.SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  const float Fraction=Strong?(S.Round?.31f:.71f):.62f;
  F.Damage(0,B.HP-B.Max*Fraction,false);
  Next(Tell);return;
 }
 if(S.Step==Tell){
  if(!Check(Since<7.3f,TEXT("warning in valid window")))return;
  if(!Sc.Live)return;
  if(!Check(Sc.Need==(Wave==16?3:2)&&Sc.Marks==0&&!F.Zones.IsEmpty(),TEXT("timed critical hits")))return;
  if(S.Round==0)S.FirstStorm=Pact.Electric;
  else if(!Check(Pact.Electric!=S.FirstStorm,TEXT("element swapped")))return;
  const int32 N=F.Zones.Num();
  if(!Check(N<=BossPact::Lanes(Wave,Strong,S.Round)&&N>=1,TEXT("valid lanes")))return;
  for(const auto& Z:F.Zones){
   if(!Check(Pact.Live(Z.PactId)&&Z.Element==(Pact.Electric?Sunforge::EMark::Storm:Sunforge::EMark::Fire),TEXT("tagged element")))return;
  }
  S.Peak=FMath::Max(S.Peak,N);S.Zones+=N;
  S.StartHP=F.HP;S.Home=F.GetActorLocation();S.Marks=0;
  Next(Respond);return;
 }
 if(S.Step==Respond){
  if(!Sc.Live){
   if(!Interrupt&&Wave>2)Axis(0);
   if(!Check(Sc.Resolved==S.Round+1&&Sc.Tagged==(Wave==2),TEXT("one outcome per gate")))return;
   if(Interrupt){
    if(!Check(S.Marks==Sc.Need&&Sc.Marks==Sc.Need&&F.HP>=S.StartHP,TEXT("crit cancel")))return;
    ++S.Cuts;
   }else if(Wave==2){
    if(!Check(F.HP<S.StartHP&&Sc.Won==0,TEXT("accountable damage")))return;
    ++S.Strikes;
   }else{
    if(!Check(FVector::Dist2D(S.Home,F.GetActorLocation())>175&&F.HP>=S.StartHP,TEXT("controller escape")))return;
    ++S.Evades;
   }
   Next(After);return;
  }
  if(!Check(Since<3.2f,TEXT("no stalled mark")))return;
  if(!S.Photo&&Since>.31f){S.Photo=true;Snap(Pact.Electric?TEXT("Storm"):TEXT("Fire"));}
  if(Interrupt&&Since>.59f+S.Marks*.24f){
   F.Damage(0,1.f,true);++S.Marks;
   if(S.Marks==1){
    F.Damage(0,1.f,true);F.Damage(0,1.f,false);
    if(!Check(Sc.Live&&Sc.Marks==1,TEXT("pellets count once and body does not advance")))return;
   }
  }else if(!Interrupt&&Wave>2&&Since>.39f)Axis(Since<1.1f?.89f:0.f);
  return;
 }
 if(!S.Photo&&Since>.14f){S.Photo=true;Snap(Interrupt?TEXT("Break"):TEXT("Impact"));}
 if(Since<.61f)return;
 if(!Check(F.Zones.IsEmpty()&&!Sc.Live,TEXT("warning and collision cleared")))return;
 if(S.Round+1<Sc.Goal){++S.Round;Next(Start);return;}
 const bool Clean=Wave>2;
 if(!Check(Sc.Clean()==Clean,TEXT("earned premium")))return;
 const auto Pay=BossPact::Pay(Wave,Strong,Clean);
 F.Damage(0,B.Max+600,false,P.Equipped);
 if(!Check(Pact.Paid&&Pact.Grade==Pay.Grade&&!Pact.Report.IsEmpty()&&P.Alloy>=S.Baseline+Pay.Alloy&&
   P.EliteRewardWave==Wave&&F.Bots.IsEmpty(),TEXT("one elite award")))return;
 const auto* Prize=P.Findings.At(0);
 if(!Check(Prize&&Prize->Source==VaultTrail::ESource::Warden&&Prize->NewGrade>=Pay.Grade,TEXT("actual gun roll")))return;
 const int32 Wallet=P.Alloy;
 if(!Check(!Pact.Reward(F,P.Equipped)&&P.Alloy==Wallet,TEXT("no duplicate award")))return;
 ++S.Prizes;
 Next(Chest);
}
#endif
