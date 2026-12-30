#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "LootUI.h"

void FluxVaultTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static int Shots,Seen,Prior,Gold;
 static bool Stop;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Stop=false;Shots=0;Seen=Prior=Gold=-1;}
 if(Stop)return;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto End=[&](bool Good){
  Stop=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Vault complete FAIL t=%.2f"),F.Clock);}
  else{UE_LOG(LogTemp,Display,TEXT("Vault complete PASS shots=%d"),Shots);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||!F.P||F.Story||F.Practice||F.Proof.Active||F.Clock>12||F.TrialFail||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxVault"))||
    (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){End(false);return;}
 auto& P=*F.P;auto& V=F.ArmoryDesk;
 auto At=[&](float T){return Previous<T&&F.Clock>=T;};
 auto Key=[&](float T,FKey K,float Span=.075f){
  if(At(T)||At(T+Span))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
   At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool Pass,const TCHAR* What){
  if(Pass){UE_LOG(LogTemp,Display,TEXT("Vault OK %s"),What);}
  else{F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Vault failed %s t=%.2f active=%d cell=%d row=%d filter=%d"),What,F.Clock,int(V.Active),V.Cell,V.Selection,F.LootFilter);}
 };
 auto Snap=[&](const TCHAR* File){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(File)+TEXT(".png")),false,false);
  ++Shots;
 };
 if(At(.12f)){
  F.Ready=F.Menu=true;F.Tree=F.Chart=F.HeroPage=false;
  F.Spawn=999;F.Left=12;F.BossPending=false;F.Cursor=F.LootFilter=F.LootSort=0;V.Reset();P.Findings={};
 }
 Key(.29f,EKeys::End);
 if(At(.44f)){Check(V.Active&&V.Timeline&&!P.Findings.Count,TEXT("Fresh timeline"));Snap(TEXT("VaultStart"));}
 Key(.55f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(.69f))Check(V.Active&&!P.Equipped,TEXT("Empty selection stays safe"));
 Key(.78f,EKeys::Escape);
 if(At(.96f)){
  Check(F.Menu&&!V.Active,TEXT("Cancel returns to armory"));
  P.Level=950;P.Wave=233;
  for(int I=0;I<P.GunCount();++I)P.Owned.AddUnique(I);
  P.Rolls[1].Favorite=true;
  for(int I=0;I<32;++I)P.RollLoot(I%2==0,I%2==0?VaultTrail::ESource::Cache:VaultTrail::ESource::Foe);
  Prior=P.LootSerial;Gold=P.Alloy;
 }
 Key(1.11f,EKeys::Gamepad_DPad_Left);
 if(At(1.29f))Check(!V.Active&&F.LootFilter==17,TEXT("Legacy tap to Favorites"));
 Key(1.38f,EKeys::Gamepad_DPad_Right);
 Key(1.56f,EKeys::Gamepad_DPad_Right,.75f);
 if(At(2.21f))Check(V.Active&&!V.Timeline&&V.Cell==0&&F.LootFilter==0,TEXT("Held direction restores original cursor before grid"));
 Key(2.32f,EKeys::Gamepad_DPad_Up);
 if(At(2.46f))Check(V.Cell==47,TEXT("Afterstorm shortcut on the last row"));
 Key(2.52f,EKeys::Gamepad_DPad_Up);
 Key(2.72f,EKeys::Gamepad_DPad_Right);
 if(At(2.92f)){Check(V.Cell==36,TEXT("Wrap to drum family"));Snap(TEXT("VaultFamilies"));}
 Key(3.10f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(3.3f))Check(!V.Active&&F.Menu&&F.LootFilter==36&&P.Gun(P.Owned[F.Cursor]).Model==44,TEXT("Filter without equipping"));
 Key(3.42f,EKeys::Tab);Key(3.69f,EKeys::Tab);
 if(At(3.91f))Check(F.Menu&&F.LootFilter==36,TEXT("Grid filter restored on reopen"));
 Key(4.06f,EKeys::Gamepad_DPad_Left,.62f);
 if(At(4.87f)){Check(V.Active&&V.Timeline&&P.Findings.Count==24,TEXT("History survives menu changes"));Snap(TEXT("VaultRecent"));}
 Key(5.1f,EKeys::Right);Key(5.28f,EKeys::Gamepad_DPad_Down);Key(5.28f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(5.45f)){
  Check(V.Active&&V.Selection==9&&P.Findings.At(9),TEXT("Navigation wins over accept"));
  if(!P.Findings.At(9)){End(false);return;}
  Seen=P.Findings.At(9)->Id;
 }
 Key(5.58f,EKeys::Enter);
 if(At(5.8f)){
  Check(!V.Active&&F.Menu&&F.LootFilter==0&&P.Owned[F.Cursor]==Seen&&!P.Equipped,TEXT("Inspect only"));
  Snap(TEXT("VaultInspect"));
 }
 Key(5.97f,EKeys::Home);Key(6.15f,EKeys::R);
 if(At(6.35f))Check(V.Active&&V.Timeline,TEXT("Keyboard route"));
 Key(6.45f,EKeys::Gamepad_FaceButton_Right);
 if(At(6.65f)){
  Check(!V.Active&&F.Menu&&P.LootSerial==Prior&&P.Alloy==Gold&&P.Owned.Num()==1120&&!P.Equipped,TEXT("No rerolls, loss, or equip"));
  End(!Gallery||Shots==4);
 }
}
#endif
