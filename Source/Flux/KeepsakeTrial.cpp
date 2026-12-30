#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "ShotCredit.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"

void FluxKeepsakeTrial(AField& F,APlayerController& PC,float Before)
{
 struct FReplay {
  int Checks=0,Views=0,Next=1,Ammo=0;
  bool Ended=false;
  float OldHP=0;
 };
 static FReplay R;
 if(R.Ended)return;
 const float T=F.Clock;
 auto& P=*F.P;
 auto& Bank=P.Bench;
 auto& FX=F.BenchFX;
 auto& M=FX.Pendant;
 auto& D=F.BenchDesk;
 auto End=[&](bool OK){
  F.TrialFail|=!OK;R.Ended=true;
  UE_LOG(LogTemp,Display,TEXT("Keepsakes complete %s checks=%d kinds=%d views=%d"),OK?TEXT("PASS"):TEXT("FAIL"),R.Checks,R.Next-1,R.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool OK,const TCHAR* Detail){
  ++R.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("Keepsakes FAIL %s t=%.2f A=%.2f slot=%d part=%d active=%d hits=%d item=%d grade=%d mag=%d reload=%.2f"),
    Detail,T,F.Age,D.Slot,D.Item,D.Active,M.Hits,M.Item,M.Grade,F.Ammo,F.Reload);
   End(false);
  }
  return OK;
 };
 auto At=[&](float Time){return Before<Time&&T>=Time;};
 auto Image=[&](const TCHAR* Name){
  ++R.Views;
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Charm"))+Name+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](FKey K,float Time){
  if(At(Time)||At(Time+.074f))PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float Time,int X,int Y){
  if(!At(Time))return;
  F.Pointer.Synthetic=true;F.Pointer.Px=X;F.Pointer.Py=Y;F.Pointer.Inject=true;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Proof.Active&&!F.SaveFail&&!P.SaveRevision()&&
  FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")),TEXT("isolated profile")))return;
 if(At(.18f)){
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=46;P.PetSlot=0;P.Spec=0;P.Wave=1;P.Hero=0;P.QuickEnabled=false;
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Swap=0;F.Aim=F.Fire=F.Kick=F.Reload=0;
  PC.SetControlRotation(FRotator::ZeroRotator);
  if(!Check(F.Bots.Num()>0&&Bank.CharmsFound()==1,TEXT("free lantern")))return;
  for(auto& Bot:F.Bots)Bot.Attack=99;
  auto& Target=F.Bots[0];Target.Stun=99;
  Target.Pos=Target.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(960,0,0));Target.HP=Target.Max=200000;Target.Turn=180;
  F.Anim(Target,.017f,0);
  Bank.Spares=999;
 }
 if(T<.2f)return;
 Tap(EKeys::N,.37f);Click(.58f,112,548);Tap(EKeys::Gamepad_DPad_Left,.84f);
 if(At(1.03f)){
  if(!Check(D.Active&&D.Slot==BenchRules::Charm&&D.Item==8&&!Bank.Tier(D.Slot,D.Item),TEXT("undiscovered preview")))return;
  Image(TEXT("Find"));
 }
 Tap(EKeys::Gamepad_RightTrigger,1.16f);
 Tap(EKeys::Gamepad_RightThumbstick,1.36f);Tap(EKeys::Gamepad_FaceButton_Bottom,1.58f);
 if(At(1.76f)){
  if(!Check(Bank.Spares==933&&Bank.TrackedSlot()==BenchRules::Charm&&Bank.Tier(BenchRules::Charm,8)==4&&
     Bank.TrackedPart()==8&&Bank.Tracker==0&&D.Draft==0,TEXT("pin, buy and preserve draft")))return;
  Image(TEXT("Craft"));
 }
 Tap(EKeys::Gamepad_DPad_Right,1.92f);Tap(EKeys::Gamepad_DPad_Right,2.1f);
 Tap(EKeys::Gamepad_FaceButton_Bottom,2.3f);Tap(EKeys::Gamepad_FaceButton_Left,2.51f);
 Tap(EKeys::Gamepad_Special_Right,2.76f);Tap(EKeys::Gamepad_FaceButton_Left,3.02f);
 if(At(3.51f)){
  if(!Check(D.Studio.Active&&D.Studio.Pendulum.Visible()&&D.Studio.Focus&&Bank.Part(0,BenchRules::Charm)==1,TEXT("animated studio charm")))return;
  Image(TEXT("Inspect"));
 }
 Tap(EKeys::Gamepad_FaceButton_Right,3.69f);Tap(EKeys::Gamepad_FaceButton_Right,3.93f);
 if(F.Bots.IsEmpty()){End(false);return;}
 auto& Bot=F.Bots[0];
 if(At(4.24f)||At(4.57f)||At(4.91f)){
  F.Fire=F.Kick=0;PC.SetControlRotation((Bot.At(110)-F.Eye->GetComponentLocation()).Rotation());
  F.Shoot();
 }
 if(At(5.12f)){
  if(!Check(!D.Active&&!F.Menu&&M.Hits==3&&M.Item==1&&M.Releases==0&&F.Ammo==P.Magazine()-3,TEXT("3 actual hits")))return;
  Image(TEXT("Reload"));
 }
 Tap(EKeys::Gamepad_FaceButton_Left,5.28f);
 if(At(5.64f)&&!Check(F.Reload>0,TEXT("controller reload")))return;
 if(At(7.75f)){
  if(!Check(F.Ammo==P.Magazine()&&M.Live(0,1,F.Age)&&!M.Hits&&M.Releases==1,TEXT("finish a genuine reload")))return;
  Image(TEXT("Live"));
  F.HP=.31f*P.MaxHP();R.OldHP=F.HP;
  PC.SetControlRotation((Bot.At(110)-F.Eye->GetComponentLocation()).Rotation());F.Shoot();
  if(!Check(F.HP>R.OldHP&&M.Used,TEXT("first impact heals")))return;
 }
 if(T<8.15f)return;
 namespace K=Keepsakes;
 if(R.Next>K::Count){
  if(!Check(!P.SaveRevision()&&!F.SaveFail&&!P.Kills,TEXT("no artificial XP or permanent save")))return;
  End(true);return;
 }
 if(T<8.16f+R.Next*.2f)return;
 const int Id=R.Next++;
 Bank.Charms.Init(6,K::Count);
 if(!Check(Bank.Fit(P,0,BenchRules::Set(0,BenchRules::Charm,Id)),TEXT("selected token")))return;
 M={};FX.AidUntil=0;M.Bind(0,Id);
 Bot.HP=.2f*Bot.Max;Bot.Burn=Bot.ChilledUntil=Bot.ArcUntil=Bot.FresnelUntil=Bot.Stun=0;
 auto Shot=FFluxShotCredit::Capture(F);
 auto Hit=[&](bool InHand,bool& Paid){return FX.Contact(F,Bot,Shot,true,860,22,InHand,Paid);};
 bool Paid=false;
 Hit(false,Paid);if(!Check(!M.Hits,TEXT("stowed shot cannot charge")))return;
 for(int J=0;J<3;++J){
  Paid=false;for(int Kx=0;Kx<12;++Kx)Hit(true,Paid);
  if(!Check(M.Hits==J+1,TEXT("one pip for any pellet count")))return;
 }
 FX.Reload(F,0);if(!Check(!M.Releases,TEXT("no reload bypass")))return;
 FX.Reload(F,3);Shot=FFluxShotCredit::Capture(F);
 if(!Check(Shot.SurgeTier==6&&Shot.SurgeIndex==1&&Shot.CharmId==Id,TEXT("release stamp")))return;
 F.HP=.32f*P.MaxHP();F.Shield=0;
 const float HP=F.HP;const int Cash=Bank.Spares;
 Paid=false;const float First=Hit(true,Paid);
 const float Second=Hit(true,Paid);
 Paid=false;Hit(true,Paid);
 switch(Id){
  case K::Nightwick:if(!Check(FMath::IsNearlyEqual(F.HP-HP,.10f*P.MaxHP(),.001f),TEXT("one heal")))return;break;
  case K::Fresnel:if(!Check(Second>First&&Bot.FresnelUntil>F.Age,TEXT("mark follow-up")))return;break;
  case K::Talon:if(!Check(First>1.38f,TEXT("finisher")))return;break;
  case K::Dice:{
    const int Gain=Bank.Spares-Cash;
    if(!Check(Gain==3||Gain==6,TEXT("one spring roll")))return;
    M.Used=false;F.Practice=true;Paid=false;Hit(true,Paid);F.Practice=false;
    if(!Check(Bank.Spares==Cash+Gain,TEXT("no practice payout")))return;
    break;
   }
  case K::Redline:if(!Check(FX.Rate(F)>1.2f,TEXT("cycle speed")))return;break;
  case K::StormJar:if(!Check(Bot.ArcUntil>F.Age&&Second>First,TEXT("electrified follow-up")))return;break;
  case K::North:if(!Check(F.Shield>0&&First>=1.21f,TEXT("critical guard")))return;break;
  case K::Bell:if(!Check(Bot.Stun>=1.19f&&Bot.ChilledUntil>F.Age,TEXT("stagger nonboss")))return;break;
 }
 Bot.Stun=99;
}
#endif
