#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Campaign.h"
#include "Riptide.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

// -FluxTrial -FluxTidepool [-FluxShots -RenderOffscreen]. In-memory profile only.
void FluxTidepoolTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Done;
 static int Captures;
 static float Lock,TimeAtPause;
 static TArray<uint8> Snapshot;
 if(Previous<=0||Owner.Get()!=&F){
  Owner=&F;Done=false;Captures=0;Lock=TimeAtPause=0;Snapshot.Reset();
 }
 if(Done)return;
 const float ClockNow=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  F.TrialFail|=!OK;Done=true;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Tidepool complete FAIL t=%.3f"),ClockNow);}
  else{UE_LOG(LogTemp,Display,TEXT("Tidepool complete PASS views=%d"),Captures);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.P||!PC||F.TrialFail||!F.TrialMode||!F.Test||F.Proof.Active||ClockNow>15||
   !FParse::Param(FCommandLine::Get(),TEXT("FluxTidepool"))||
   (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& V=F.Vault;
 auto At=[&](float S){return Previous<S&&ClockNow>=S;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float S,FKey K){
  if(At(S)||At(S+.071f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(S)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,bool Down){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?1.f:0.f,ClockNow-Previous,1,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Tidepool OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Tidepool failed %s t=%.3f age=%.3f menu=%d row=%d modes=%d hits=%d routes=%d pulses=%d"),
    Label,ClockNow,F.Age,int(F.Menu),V.Row,F.P->TideModes,V.Tide.Hits,V.RoutedCount,V.BloodCount);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture queue free"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);++Captures;
 };
 if(At(.14f)){
  if(F.Practice||F.Story){Stop(false);return;}
  int Witness=0;
  for(int K=757;K<10000;++K)if(FluxRun::Encounter(K,8)==11){Witness=K;break;}
  if(!Witness){Stop(false);return;}
  auto& P=*F.P;
  F.Seed=P.CampaignSeed=Witness;P.Wave=8;P.CacheWave=P.EliteRewardWave=P.RelicWave=0;
  P.BossKills=6;P.Relic=FluxRelic::Echo;P.RelicChosen=true;P.Scion=0;P.RelicVersion=1;
  P.KrakenMarks=P.TideModes=0;P.HydraMarks=3;P.RelicStock.Init(0,FluxRelic::Slots);
  P.Equip(0);F.Ready=true;F.Sector();F.Spawn=100;F.Evade=60;F.ToastTime=0;
  if(F.Bots.IsEmpty()||F.Bots[0].Type!=11||!F.Bots[0].Mael){Stop(false);return;}
  auto& Kraken=F.Bots[0];Kraken.Pattern=0;Maelstrom::Wind(F,Kraken);
 }
 if(At(.58f)){
  if(F.Bots.IsEmpty()){Stop(false);return;}
  auto& B=F.Bots[0];
  B.Surge.Reveal(.6f);
  Maelstrom::Spell(F,B,0);Maelstrom::Spell(F,B,1);
  const int Last=B.Surge.First();
  Check(Last>=0&&Maelstrom::Cut(F,B,Maelstrom::BodyIndex(11,Last))&&B.Surge.Interrupts==1&&B.Surge.Severs==2,
   TEXT("two schools and a coil complete the real counter"));
  F.Damage(0,1.e9f,false,0);F.Spawn=100;
  Check(F.P->KrakenMarks==2&&F.P->RelicWave==8&&F.P->EliteRewardWave==8&&!F.P->TideModes,TEXT("campaign win unlocks without auto-switch"));
 }
 if(At(.82f))Snap(TEXT("TideEarn"));
 if(At(1.10f)){
  F.Sector();F.Spawn=100;F.Anomaly=0;F.Evade=60;F.ToastTime=0;
  if(F.Bots.IsEmpty()){Stop(false);return;}
  auto& B=F.Bots[0];B.Max=B.HP=100000.f;B.Stun=35;B.Attack=45;
  for(auto& Item:F.Supplies)Item.Actor->Destroy();
  F.Supplies.Reset();
  B.Prev=B.Pos=FVector(1120,0,0);B.Turn=180;F.Anim(B,1.f/60,0);
  F.P->Equipped=0;F.Equip();F.FillMag();F.Fire=F.Swap=0;
  F.Magic.Mana=F.Magic.MaxMana;
  V.Reward(F,11,2,1);
  Check(F.P->KrakenMarks==2&&F.P->Relic==FluxRelic::Echo,TEXT("replayed encounter cannot add marks"));
 }
 if(!F.Menu&&!F.Practice&&ClockNow>=1.17f&&ClockNow<8.9f&&!F.Bots.IsEmpty()){
  PC->SetControlRotation((F.Bots[0].At(116)-F.Eye->GetComponentLocation()).Rotation());
 }
 Key(1.33f,EKeys::Gamepad_Special_Right);Key(1.53f,EKeys::Gamepad_FaceButton_Left);
 Key(1.75f,EKeys::Gamepad_LeftThumbstick);
 if(At(1.96f)){
  Check(F.Menu&&V.Active&&V.Row==4&&F.P->TideActive(4)&&!V.Grafting,TEXT("L3 changes only the selected core"));
  Snap(TEXT("TideRipple"));
 }
 Key(2.18f,EKeys::Gamepad_FaceButton_Right);Key(2.39f,EKeys::Gamepad_FaceButton_Right);
 Key(2.65f,EKeys::Gamepad_RightShoulder);
 if(At(2.84f)){
  Check(!F.Menu&&V.Tide.Open(4,F.Age)&&F.Echo<=0,TEXT("Nova arms a directed repeat only"));
  Snap(TEXT("TideReady"));
 }
 Axis(EKeys::Gamepad_RightTriggerAxis,(ClockNow>=3.1f&&ClockNow<3.65f)||(ClockNow>=6.6f&&ClockNow<7.31f));
 if(At(3.28f))Snap(TEXT("TideBurst"));
 if(At(3.77f)){
  Check(V.RoutedCount==1&&!V.Tide.Pending&&F.Echo<=0&&F.Bots.Num()>0&&F.Bots[0].HP<100000,
   TEXT("trigger fire routes exactly one repeat"));
 }
 Key(3.91f,EKeys::Gamepad_Special_Right);Key(4.11f,EKeys::R);
 Key(4.31f,EKeys::Gamepad_DPad_Down);Key(4.52f,EKeys::Gamepad_DPad_Down);
 Key(4.73f,EKeys::V);Key(4.73f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(4.90f))Check(V.Active&&V.Row==6&&F.P->Relic==4&&!F.P->TideActive(6),TEXT("simultaneous toggle and equip rejected"));
 Key(5.05f,EKeys::V);Key(5.24f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(5.45f)){
  Check(V.Active&&F.P->Relic==6&&F.P->TideActive(6)&&F.P->TideActive(4),TEXT("independent core choices retained"));Snap(TEXT("TideTrio"));
 }
 Key(5.63f,EKeys::Gamepad_FaceButton_Right);Key(5.84f,EKeys::Gamepad_FaceButton_Right);
 if(At(6.04f)){F.HP=.44f*F.P->MaxHP();F.Magic.Mana=F.Magic.MaxMana;}
 Axis(EKeys::Gamepad_LeftTriggerAxis,ClockNow>=6.07f&&ClockNow<6.48f);
 Key(6.25f,EKeys::Gamepad_RightShoulder);
 if(At(6.54f)){
  Check(V.Tide.Open(6,F.Age)&&!V.ClassicBlood(F),TEXT("a successful spell starts Threefold"));
 }
 if(At(7.15f)){
  Check(V.BloodCount==1&&V.Tide.NextBlood>F.Age&&F.HP>.48f*F.P->MaxHP()&&V.Tide.Trim>0,TEXT("three contacts heal once and bank one reload cut"));
  Lock=V.Tide.NextBlood;Snap(TEXT("TidePulse"));
 }
 Key(7.44f,EKeys::Gamepad_FaceButton_Left);
 if(At(7.60f))Check(F.Reload>0&&F.Reload<F.P->ReloadTime()-.4f&&!V.Tide.Trim,TEXT("bank spent once on manual reload"));
 Key(7.74f,EKeys::Gamepad_Special_Right);Key(7.94f,EKeys::R);Key(8.16f,EKeys::Gamepad_LeftThumbstick);
 if(At(8.36f)){
  Check(F.Menu&&V.Active&&!F.P->TideActive(6)&&!V.ClassicBlood(F)&&V.Tide.NextBlood==Lock,TEXT("classic cannot double dip during recovery"));
  TimeAtPause=F.Age;
 }
 if(At(8.64f)){
  Check(F.Age==TimeAtPause&&V.Tide.NextBlood==Lock,TEXT("menu pauses shared recovery"));
  if(!UGameplayStatics::SaveGameToMemory(F.P.Get(),Snapshot)){Stop(false);return;}
  F.EnterGauntlet();
 }
 if(At(8.94f)){
  Check(F.Practice&&F.Story&&F.P->KrakenMarks==6&&F.P->HydraMarks==6&&F.P->ToggleTide(6),TEXT("Gauntlet lends both modes"));
  V.Reward(F,21,3,1);
  TArray<uint8> AfterBytes;
  Check(F.Story&&UGameplayStatics::SaveGameToMemory(F.Story.Get(),AfterBytes)&&Snapshot==AfterBytes,TEXT("practice preserves campaign byte-for-byte"));
  F.ReturnHome();
  Check(!F.Practice&&!F.Story&&F.P->KrakenMarks==2&&F.P->HydraMarks==3&&F.P->TideModes==1,TEXT("restore independent preferences"));
 }
 if(ClockNow>=9.24f&&(!Gallery||!FScreenshotRequest::IsScreenshotRequested()))Stop(!Gallery||Captures==6);
}
#endif
