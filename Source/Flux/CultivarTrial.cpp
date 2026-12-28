#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Campaign.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

// -FluxTrial -FluxCultivar [-FluxShots -RenderOffscreen]. Never references a slot.
void FluxCultivarTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Done;
 static int Views,AmmoAtStart;
 static float Frozen,BeforeHP;
 static TArray<uint8> StoryBytes;
 if(Previous<=0||Owner.Get()!=&F){
  Owner=&F;Done=false;Views=AmmoAtStart=0;Frozen=BeforeHP=0;StoryBytes.Reset();
 }
 if(Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Cultivar complete FAIL t=%.3f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Cultivar complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||!F.P||F.Proof.Active||F.TrialFail||T>16||
   !FParse::Param(FCommandLine::Get(),TEXT("FluxCultivar"))||
   (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& V=F.Vault;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float S){return Previous<S&&T>=S;};
 auto Press=[&](float When,FKey K){
  if(At(When)||At(When+.074f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,bool Down){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));};
 auto Expect=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Cultivar OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Cultivar FAILED %s t=%.3f age=%.3f row=%d root=%d graft=%d boss=%d"),
    Label,T,F.Age,V.Row,F.P->Relic,F.P->Scion,F.BossType);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Expect(false,TEXT("capture queue free"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Views;
 };
 if(At(.14f)){
  int Witness=0;
  for(int K=757;K<15000;++K)if(FluxRun::Encounter(K,8)==32&&FluxRun::CarillonEncounter(K,7)!=FluxRun::Encounter(K,7)){
   Witness=K;break;
  }
  if(!Witness||F.Story||F.Practice){Stop(false);return;}
  auto& P=*F.P;
  F.Seed=P.CampaignSeed=Witness;
  P.Wave=P.CacheWave=P.StormRosterWave=P.DistrictWave=P.HighlineWave=P.DriftWave=P.RelayfallWave=P.CarillonRosterWave=7;
  P.RootwakeRosterWave=0;P.CacheMask=5;P.BossKills=6;P.RelicVersion=1;
  P.Relic=1;P.RelicChosen=true;P.RelicStock.Init(0,FluxRelic::Slots);
  P.RelicStock[8]=4;P.RelicStock[15]=2;P.RelicFocus=8;P.RelicMeter=3;
  P.Equip(0);F.Sector();
  Expect(F.BossType==FluxRun::CarillonEncounter(Witness,7)&&P.RootwakeRosterWave!=7&&P.CacheMask==5,
    TEXT("pinned fourteen-card roster and paid cache retained"));
  P.Advance();F.Ready=true;F.Sector();F.Spawn=100;F.Anomaly=0;F.Evade=60;
  if(F.Bots.IsEmpty()){Stop(false);return;}
  Expect(P.Wave==8&&P.RootwakeRosterWave==8&&F.HasBoss&&F.BossType==32&&F.Bots[0].Boss()&&F.Bots[0].Type==32,
    TEXT("next campaign sector spawns Brambleheart"));
  auto& Boss=F.Bots[0];Boss.Max=Boss.HP=50000;
  BeforeHP=Boss.HP;F.ToastTime=0;F.Magic.Mana=F.Magic.MaxMana;AmmoAtStart=F.Ammo;
 }
 if(!F.Menu&&T>=.24f&&T<=6.65f&&!F.Bots.IsEmpty()){
  const auto& B=F.Bots[0];
  PC->SetControlRotation((B.At(169)-F.Eye->GetComponentLocation()).Rotation());
 }
 Press(.43f,EKeys::Gamepad_Special_Right);Press(.64f,EKeys::Gamepad_FaceButton_Left);Press(.85f,EKeys::Gamepad_DPad_Up);
 if(At(1.07f)){
  Expect(F.Menu&&V.Active&&!V.Grafting&&V.Row==15,TEXT("new core on third page"));Snap(TEXT("CultivarAmber"));
 }
 Press(1.28f,EKeys::Gamepad_FaceButton_Bottom);Press(1.50f,EKeys::Gamepad_RightThumbstick);
 Press(1.72f,EKeys::Gamepad_LeftShoulder);Press(1.95f,EKeys::Gamepad_DPad_Up);Press(2.17f,EKeys::Gamepad_DPad_Up);
 if(At(2.40f)){
  const auto Plan=Cultivar::Plan(F.P->Relic,F.P->RelicRank(15),V.Row,F.P->RelicRank(V.Row));
  Expect(V.Active&&V.Grafting&&V.Row==8&&F.P->Relic==15&&Plan.Lock==11.5f&&Cultivar::PerMinute(Plan)==6,
    TEXT("preview shows real pair recovery and theoretical maximum"));
  Snap(TEXT("CultivarPair"));
 }
 Press(2.62f,EKeys::Gamepad_FaceButton_Bottom);Press(2.85f,EKeys::Gamepad_FaceButton_Right);
 Press(3.08f,EKeys::Gamepad_FaceButton_Right);
 Axis(EKeys::Gamepad_LeftTriggerAxis,T>=3.24f&&T<3.83f);
 Press(3.53f,EKeys::Gamepad_RightShoulder);
 Axis(EKeys::Gamepad_RightTriggerAxis,T>=5.02f&&T<6.48f);
 if(At(3.87f)){
  Expect(!F.Menu&&F.P->Scion==8&&V.Garden.Seed==1&&V.Garden.BloomAt>F.Age&&F.Magic.Casts[1]>0,
   TEXT("LT plus RB plants the seed against a live boss"));
  Snap(TEXT("CultivarPlant"));
 }
 Press(4.06f,EKeys::Gamepad_Special_Right);
 if(At(4.27f)){Frozen=F.Age;Expect(F.Menu,TEXT("armory pause during germination"));}
 if(At(4.52f))Expect(F.Menu&&F.Age==Frozen&&V.Garden.Seed==1&&!V.Activations,TEXT("paused growth and graft timers"));
 Press(4.72f,EKeys::Gamepad_FaceButton_Right);
 if(At(6.12f)){
  Expect(!F.Menu&&V.Activations==1&&V.Garden.Next>F.Age&&!V.Garden.Seed&&F.Shield>0&&F.Turbo>0&&F.Ammo<AmmoAtStart,
   TEXT("bloom shield and Wing haste in live combat"));
  Snap(TEXT("CultivarBloom"));
 }
 if(At(6.73f)){
  if(F.Bots.IsEmpty()){Stop(false);return;}
  Expect(F.Bots[0].Type==32&&F.Bots[0].HP<BeforeHP,TEXT("gun or spell damaged the siege predator"));
  const float Deadline=V.Garden.Next;
  V.Switch();V.Sprout(F,15);
  Expect(!V.Garden.Pending.Leaf&&V.Garden.Next==Deadline,TEXT("refit cannot restart growth"));
  F.Damage(0,1.e9f,false,0);F.Spawn=100;
  Expect(F.P->RelicCopies(15)==4&&F.P->RelicCopies(8)==5&&F.P->RelicWave==8&&!F.P->RelicMeter&&
    F.P->Scion==8&&F.P->EliteRewardWave==8,TEXT("two native copies plus targeted bonus"));
 }
 if(At(7.04f))Snap(TEXT("CultivarHarvest"));
 if(At(7.25f)){
  const auto Before=F.P->RelicStock;
  F.Sector();
  if(F.Bots.IsEmpty()){Stop(false);return;}
  F.Damage(0,1.e9f,false,0);
  Expect(F.P->RelicStock==Before&&F.P->Scion==8&&!F.P->RelicMeter,TEXT("same sector retry cannot farm the graft"));
  F.Sector();
  if(!UGameplayStatics::SaveGameToMemory(F.P.Get(),StoryBytes)){Stop(false);return;}
  F.EnterGauntlet();F.Evade=60;
 }
 Press(7.56f,EKeys::Gamepad_FaceButton_Right);Press(7.78f,EKeys::R);Press(8.00f,EKeys::Up);
 Press(8.22f,EKeys::C);
 if(At(8.46f)){
  Expect(F.Practice&&V.Active&&V.Row==15&&V.Confirm&&V.TrialType<0,TEXT("keyboard challenge waits for confirmation"));
  Snap(TEXT("CultivarGauntlet"));
 }
 Press(8.69f,EKeys::SpaceBar);
 if(At(9.04f)){
  Expect(F.Practice&&!F.Menu&&V.TrialType==32&&F.BossType==32&&!F.Bots.IsEmpty()&&F.Bots[0].Type==32,
    TEXT("confirmed fifteenth Gauntlet boss launches"));
  F.Sector();
  Expect(V.TrialType==32&&F.BossType==32,TEXT("retry retains chosen boss"));
  if(!F.Bots.IsEmpty())F.Damage(0,1.e9f);
  TArray<uint8> After;
  Expect(F.Story&&UGameplayStatics::SaveGameToMemory(F.Story.Get(),After)&&After==StoryBytes,
   TEXT("practice preserved serialized campaign byte for byte"));
  F.ReturnHome();
  Expect(!F.Practice&&!F.Story&&F.P->Scion==8&&F.P->Relic==15&&F.P->RelicCopies(15)==4,TEXT("campaign restored"));
 }
 if(T>=9.38f&&(!Gallery||!FScreenshotRequest::IsScreenshotRequested()))Stop(!Gallery||Views==6);
}
#endif
