#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "ShotCredit.h"

void FluxPrismTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static int Views,Start,Before;
 static bool Done;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Views=Start=Before=0;Done=false;}
 if(Done)return;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 const float T=F.Clock;
 auto Stop=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Prismforge complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Prismforge complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>15.f||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxPrism"))||
    (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& P=*F.P;auto& G=F.Prism;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.074f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,bool Down){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));};
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Prismforge OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Prismforge FAILED %s at %.2f menu=%d forge=%d active=%d row=%d pair=%d"),
      Label,T,int(F.Menu),F.ForgeRow,int(G.Active),G.Row,P.PrismKit(0));
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery){++Views;return;}
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Views;
 };
 if(At(.14f)){
  P.CampaignSeed=F.Seed=757;P.Wave=10;P.CacheWave=0;P.Equip(0);
  P.PrismMask=153;P.EliteRewardWave=P.PrismClaim=P.PrismTarget=0;P.PrismRepair();
  F.Sector();F.Ready=true;F.Anomaly=0;F.Spawn=999;F.Left=12;F.BossPending=false;F.ToastTime=0;
  for(auto& Bot:F.Bots)if(Bot.Actor)Bot.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();
  F.HP=P.MaxHP();F.Ammo=P.Magazine();Start=F.Ammo;F.Mags.Add(0,Start);
 }
 Key(.40f,EKeys::Gamepad_Special_Right);
 Key(.63f,EKeys::Gamepad_LeftThumbstick);
 Key(.85f,EKeys::Gamepad_RightShoulder);
 if(At(1.10f)){
  Check(G.Active&&G.Row==1&&F.Menu&&!F.Tree&&!P.PrismKit(0),TEXT("Forge shortcut opens on starter gun"));
  Snap(TEXT("PrismFirst"));
 }
 Key(1.30f,EKeys::Gamepad_FaceButton_Bottom);
 Key(1.51f,EKeys::Gamepad_DPad_Right);
 Key(1.73f,EKeys::Gamepad_FaceButton_Bottom);
 Key(1.96f,EKeys::Gamepad_DPad_Down);
 Key(2.18f,EKeys::Gamepad_FaceButton_Top);
 if(At(2.42f)){
  Check(G.Row==6&&P.PrismKit(0)==6&&P.PrismTarget==6&&P.PrismMask==153,TEXT("pair fitted, unowned coupler targeted"));
  Snap(TEXT("PrismTarget"));
 }
 Key(2.64f,EKeys::Gamepad_FaceButton_Left);
 Key(2.86f,EKeys::Gamepad_FaceButton_Left);
 if(At(3.09f)){
  Check(G.Row==9&&P.PrismKits[0].A==6&&P.PrismKits[0].B==-1,TEXT("first favorite scoped to weapon"));
  Snap(TEXT("PrismFavorite"));
 }
 Key(3.31f,EKeys::Gamepad_DPad_Down);
 Key(3.53f,EKeys::Gamepad_FaceButton_Bottom);
 Key(3.75f,EKeys::Gamepad_FaceButton_Left);
 Key(3.97f,EKeys::Gamepad_FaceButton_Left);
 if(At(4.11f))Check(G.Confirm==9&&P.PrismKit(0)==5&&P.PrismKits[0].A==6,TEXT("replacement protected"));
 Key(4.20f,EKeys::Gamepad_FaceButton_Right);
 Key(4.42f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(4.59f))Check(G.Active&&P.PrismKit(0)==6&&G.Confirm<0&&P.PrismKit(1)==0,TEXT("cancel overwrite then recall"));
 Key(4.68f,EKeys::Gamepad_FaceButton_Right);
 Key(4.90f,EKeys::Gamepad_FaceButton_Right);
 Key(5.12f,EKeys::Gamepad_FaceButton_Right);
 Axis(EKeys::Gamepad_RightTriggerAxis,(T>=4.31f&&T<5.41f)||(T>=6.47f&&T<7.11f));
 Axis(EKeys::Gamepad_LeftTriggerAxis,T>=5.63f&&T<7.19f);
 if(At(5.51f)){
  Check(!F.Menu&&!G.Active&&F.ForgeRow<0&&!F.Workshop.Active&&F.Ammo==Start,TEXT("held trigger does not leak into shots or Workshop"));
  F.AddBot(1);
  if(F.Bots.IsEmpty()){Stop(false);return;}
  auto& B=F.Bots[0];B.HP=B.Max=100000;B.Stun=B.Attack=30;B.Wind=0;
  B.Pos=B.Prev=F.Nav.OnFloor(FVector(795,0,0));B.Actor->SetActorLocation(B.At(85));
  PC->SetControlRotation((B.At(105)-F.Eye->GetComponentLocation()).Rotation());
 }
 if(At(6.28f)){
  Check(G.Motion.Ready(1,F.Age,F.Aim,0),TEXT("ADS settles while stationary"));
  Snap(TEXT("PrismBrace"));
 }
 if(At(7.33f)){
  Check(F.Ammo<=Start-3&&P.PrismMastery[0].Total==3&&P.PrismMastery[4].Total>=1&&
    G.LastBonus==18&&!F.Bots.IsEmpty(),TEXT("direct fire triggers Lockstep and capped rail credit"));
  if(F.Bots.IsEmpty())return;
  // Reproduce a delayed hit after active gear changes, without granting the
  // newly worn module credit. The second pellet shares the first multiplier.
  P.PrismFit(0,20);G.Changed();G.Motion.LastFire=-20;G.Launch(F);
  const auto O=FFluxShotCredit::Capture(F);G.Changed();P.PrismFit(0,6);
  FFluxShotCredit L;
  auto& B=F.Bots[0];B.Stun=0;
  const float Value=L.Multiplier(F,B,0,false,0,795,F.Ammo,O.S,&O);
  const float Again=L.Multiplier(F,B,0,false,0,795,F.Ammo,O.S,&O);
  Check(Value==Again&&L.PrismPower==10&&!P.PrismMastery[7].Total&&!G.LastBonus,TEXT("launch-only payload survives refit, no new credit"));
 }
 if(At(7.69f)){
  F.AddBot(5);
  if(F.Bots.Num()<2){Stop(false);return;}
  auto& Boss=F.Bots.Last();Boss.HP=1;Boss.Armor=0;
  F.Damage(F.Bots.Num()-1,1000000,false,0);F.Spawn=100;
  Before=P.PrismMask;
  Check((P.PrismMask&32)&&!P.PrismTarget&&P.PrismClaim==P.Wave&&P.EliteRewardWave==P.Wave&&
   !P.PrismReward()&&P.PrismMask==Before,TEXT("real sector boss awards requested part exactly once"));
 }
 if(At(8.08f))Snap(TEXT("PrismDiscovery"));
 Key(8.40f,EKeys::Tab);
 Key(8.65f,EKeys::T);
 Key(8.90f,EKeys::K);
 Key(9.15f,EKeys::Right);
 Key(9.39f,EKeys::Down);
 Key(9.64f,EKeys::SpaceBar);
 if(At(9.91f)){
  Check(G.Active&&G.Row==6&&P.PrismKit(0)==11&&P.PrismKits[0].A==6&&P.PrismMask==Before,TEXT("keyboard fits discovered coupler"));
  Snap(TEXT("PrismTandem"));
 }
 Key(10.17f,EKeys::Escape);
 if(At(10.40f))Check(!G.Active&&F.Menu&&F.ForgeRow>=0,TEXT("keyboard exit returns to same Forge"));
 if(T>=10.55f&&(!Gallery||!FScreenshotRequest::IsScreenshotRequested()))Stop(Views==6);
}
#endif
