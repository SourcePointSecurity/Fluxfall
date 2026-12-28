#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -FluxTrial -FluxBuildGuide -NoGamepad -RenderOffscreen [-FluxShots]
void FluxBuildGuide(AField& F,float Previous)
{
 struct FPlayback{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Tests=0,Views=0,Stock=0;
  FFluxPreset Saved;
  bool Done=false;
 };
 static FPlayback Run;
 if(Previous<=0||Run.Owner.Get()!=&F){Run=FPlayback{};Run.Owner=&F;Run.Profile=F.P.Get();}
 if(Run.Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto End=[&](bool Pass){
  Run.Done=true;
  if(!Pass||F.TrialFail){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("BuildGuide complete FAIL tests=%d views=%d t=%.2f"),Run.Tests,Run.Views,T);
  }else{
   UE_LOG(LogTemp,Display,TEXT("BuildGuide complete PASS tests=%d views=%d"),Run.Tests,Run.Views);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||F.TrialFail||!PC||!F.P||Run.Profile.Get()!=F.P.Get()||F.Practice||F.Proof.Active||
    F.Story||T>13||!FParse::Param(FCommandLine::Get(),TEXT("FluxBuildGuide"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){End(false);return;}
 auto At=[&](float Time){return Previous<Time&&T>=Time;};
 auto Key=[&](float Time,FKey Button,float Hold=.08f){
  if(At(Time)||At(Time+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   Button,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Text){
  ++Run.Tests;
  if(OK){UE_LOG(LogTemp,Display,TEXT("BuildGuide OK %s"),Text);}
  else{F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("BuildGuide FAIL %s time=%.2f"),Text,T);}
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("One outstanding screenshot"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Run.Views;
 };

 using Rules=FLoadoutRules;
 auto& P=*F.P;auto& B=F.Builds;
 if(At(.11f)){
  P.Level=60;P.Wave=2;P.Spec=0;P.Hero=0;P.JourneyId=1;
  P.CampaignSeed=F.Seed=757;P.CacheWave=0;
  P.Owned={0,1};P.DungeonReceipts.Init(0,3);
  Check(P.DungeonPay(0,1,false)==407,TEXT("Sunspoke in synthetic Expedition"));
  P.Equipped=407;P.GunXP[407]=25000;
  P.TrekHall=1;P.TrekLane=2;P.TrekSeals=1;P.TrekPaid=0;P.TrekGun=407;
  for(int K=0;K<P.SchoolCount;++K)P.AwardSpellXP(K,3600);
  P.Learn(1);P.Learn(46);
  F.Ready=true;F.Sector();F.Spawn=999;
  for(auto& Enemy:F.Bots){Enemy.Stun=30;Enemy.Attack=31;}
  P.Presets[0]=Run.Saved=Rules::Capture(P,0);Run.Stock=P.Owned.Num();
 }
 Key(.47f,EKeys::Gamepad_DPad_Left);
 Key(.78f,EKeys::Gamepad_Special_Left);
 if(At(1.01f))Check(!F.Trek.Choosing(F)&&B.Active&&F.Menu&&F.HeroPage,TEXT("Crew to Loadouts in signed hall"));
 Key(1.18f,EKeys::Gamepad_LeftThumbstick);
 Key(1.18f,EKeys::Gamepad_FaceButton_Bottom,.44f);
 if(At(1.43f)){
  Check(B.Active&&B.Guided&&!B.Armed&&!B.Repath&&!B.BossPlan&&F.LoadoutPreview&&
   F.LoadoutPreview->SpellSlot(0)==1&&F.LoadoutPreview->SpellSlot(1)==0,TEXT("Opening chord never applies"));
  Snap(TEXT("BuildPacks"));
 }
 Key(1.94f,EKeys::Gamepad_RightShoulder);
 if(At(2.17f)){Check(B.Page==1&&B.Changes.Num()>9,TEXT("Rank audit"));Snap(TEXT("BuildChanges"));}
 Key(2.46f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(2.68f))Check(B.Armed&&!B.Page,TEXT("Confirmation returns to overview"));
 Key(2.83f,EKeys::Gamepad_FaceButton_Right);
 Key(3.14f,EKeys::Gamepad_DPad_Right);
 Key(3.45f,EKeys::Gamepad_FaceButton_Top);
 if(At(3.73f)){
  Check(B.BossPlan&&B.Repath&&!B.Armed&&F.LoadoutPreview&&F.LoadoutPreview->Rank(59),TEXT("Reroute in preview only"));
  Snap(TEXT("BuildBoss"));
 }
 Key(3.97f,EKeys::Gamepad_FaceButton_Left);
 if(At(4.18f)){Check(!B.Notice.IsEmpty()&&!B.Confirm,TEXT("Save shortcut disabled"));F.Reload=1;}
 Key(4.4f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(4.64f)){
  Check(!B.Armed&&B.Notice.Contains(TEXT("reloading")),TEXT("Live reload blocks commits"));F.Reload=0;
 }
 Key(4.81f,EKeys::Gamepad_FaceButton_Right);
 if(At(5.08f)){
  Check(B.Active&&!B.Guided&&Rules::Same(Run.Saved,Rules::Capture(P,0))&&Rules::Same(P.Presets[0],Run.Saved),
   TEXT("Discard preserves loadout and authored slot"));
  F.HP=.42f*P.MaxHP();F.Ammo=3;F.Magic.Mana=30;F.Magic.Cooldown[7]=2;
 }
 Key(5.25f,EKeys::T);
 Key(5.59f,EKeys::Right);
 Key(5.94f,EKeys::Enter,.5f);
 if(At(6.29f)){
  Check(B.Guided&&B.Armed&&B.BossPlan&&!B.Repath&&Rules::Same(Run.Saved,Rules::Capture(P,0)),TEXT("Holding Enter cannot auto-confirm"));
  Snap(TEXT("BuildConfirm"));
 }
 Key(6.75f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(7.12f)){
  Check(!B.Active&&!F.LoadoutPreview&&F.HeroPage&&P.Rank(59)&&P.Rank(46)&&P.Rank(1)&&
   P.SpellSlot(0)==7&&P.SpellSlot(1)==0,TEXT("Fresh confirmation accepts boss draft"));
  Check(FMath::Abs(F.HP/P.MaxHP()-.42f)<.001f&&F.Ammo==3&&F.Magic.Mana==30&&F.Magic.Cooldown[7]==2&&
   P.Owned.Num()==Run.Stock&&Rules::Same(P.Presets[0],Run.Saved),TEXT("No refill or saved slot mutation"));
  End(!Gallery||Run.Views==4);
 }
}
#endif
