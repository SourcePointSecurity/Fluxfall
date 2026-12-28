#include "Field.h"
#include "Skyvault.h"
#include "Finish.h"
#include "PolarGallery.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxCircuitTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Finished;
 static int Views;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Finished=false;Views=0;}
 if(Finished)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Finished=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Circuit complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Circuit complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>25.f||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxCircuit"))||
    (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& P=*F.P;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Circuit OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Circuit FAILED %s t=%.2f equipped=%d cursor=%d forge=%d menu=%d request=%d"),
     Label,T,P.Equipped,F.Cursor,F.ForgeRow,int(F.Menu),P.Requests.Pending);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);++Views;
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto Right=EKeys::Gamepad_DPad_Right,Up=EKeys::Gamepad_DPad_Up;
 auto Deploy=[&](int Which){
  const int W0=PolarGallery::Sector(757,104),W1=PolarGallery::Sector(757,105);
  if(W0<=0||W1<=0||W0==W1){Check(false,TEXT("Two playable routes"));return;}
  P.CampaignSeed=F.Seed=757;
  P.CacheWave=0;P.Wave=Which?FMath::Max(W0,W1):FMath::Min(W0,W1);
  F.Sector();F.Ready=true;F.Spawn=999;F.Left=20;F.Evade=45;
  F.ToastTime=F.BossReportTime=0;F.BossPending=F.Menu=false;
  for(auto& Bot:F.Bots)Bot.Stun=99;
  auto* Zone=FluxSkyvault(F.GetWorld());
  Check(Zone&&(Zone->Plan.Id==0||Zone->Plan.Id==1),TEXT("Requested district loaded"));
 };
 auto Pay=[&](int Target,int Amount){
  auto* Zone=FluxSkyvault(F.GetWorld());
  if(!Zone){Check(false,TEXT("District missing"));return;}
  F.DashCD=3;F.ToastTime=0;
  const int Before=P.GunXP[0];
  F.Circuit.Land(F,Zone->Plan.Id,Target);
  Check(P.GunXP[0]==Before+Amount&&FMath::IsNearlyEqual(F.DashCD,Amount?1.8f:3.f),TEXT("Exact landing payment and cooldown"));
 };
 if(At(.15f)){
  P.Equip(0);P.Skins[0]=0;Deploy(0);
  Check(!P.SkyMap&&!P.SkyPaid&&!P.SkyTicket&&!Enamel::Owned(&P,12),TEXT("New profile"));
 }
 if(At(.35f)){Pay(0,30);Pay(0,0);}
 Key(.62f,Right);
 if(At(.88f)){Check(F.Chart,TEXT("Open chart"));Pay(1,0);Snap(TEXT("SkyCircuitMap"));}
 Key(1.22f,B);
 if(At(1.44f)){Check(!F.Menu,TEXT("Resume"));Pay(1,30);Check(SkyRuns::Wins(P.SkyMap,0)==1&&!Enamel::Owned(&P,12),TEXT("First stamp"));}
 if(At(1.75f)){Deploy(0);Pay(1,0);Pay(0,0);}
 if(At(2.12f)){Deploy(1);Pay(1,30);}
 if(At(2.44f)){Pay(0,30);Check(Enamel::Owned(&P,12)&&!Enamel::Owned(&P,13),TEXT("Reverse order unlock"));}
 if(At(2.72f))Snap(TEXT("SkyCircuitFinish"));
 Key(3.08f,EKeys::Gamepad_Special_Right);
 Key(3.38f,EKeys::Gamepad_LeftTrigger);
 if(At(3.63f))Check(F.Menu&&F.StyleView==0,TEXT("LT opens Skins"));
 Key(3.8f,Up);Key(3.8f,A);
 if(At(4.02f))Check(F.StyleView==12&&!P.Skins[0],TEXT("Navigate before apply"));
 Key(4.2f,A);
 if(At(4.42f)){Check(P.Skins[0]==12,TEXT("Equip Festival Kite"));Snap(TEXT("SkyKite"));}
 Key(4.66f,Right);Key(4.88f,A);
 if(At(5.12f)){Check(P.Skins[0]==12&&F.StyleView==13,TEXT("Locked preview"));Snap(TEXT("SkyPearlLocked"));}
 Key(5.45f,B);
 if(At(5.66f))Check(F.Menu&&F.StyleView<0,TEXT("Return to Armory"));
 Key(5.84f,EKeys::RightMouseButton);
 if(At(6.08f))Check(F.StyleView==12,TEXT("Mouse entry"));
 Key(6.25f,EKeys::MouseScrollUp);Key(6.25f,EKeys::LeftMouseButton);
 if(At(6.48f)){
  Check(F.StyleView==11&&P.Skins[0]==12,TEXT("Wheel input wins"));
  P.SkyMap|=(3<<6)|(3<<12)|(3<<18);
 }
 Key(6.65f,EKeys::MouseScrollDown);Key(6.92f,EKeys::MouseScrollDown);Key(7.17f,EKeys::LeftMouseButton);
 if(At(7.44f)){Check(F.StyleView==13&&P.Skins[0]==13,TEXT("Mouse apply"));Snap(TEXT("SkyPearl"));}
 Key(7.75f,EKeys::Right);Key(8.01f,EKeys::SpaceBar);
 if(At(8.3f)){Check(P.Skins[0]==14,TEXT("Keyboard apply"));Snap(TEXT("SkyPear"));}
 Key(8.65f,Right);Key(8.94f,A);
 if(At(9.23f)){Check(P.Skins[0]==15,TEXT("Final slot"));Snap(TEXT("SkyInk"));}
 Key(9.6f,EKeys::RightMouseButton);
 if(At(9.88f))Check(F.Menu&&F.StyleView<0&&Enamel::Index(&P,0)==15,TEXT("Exit studio via mouse"));
 Key(10.05f,B);
 if(At(10.48f)){Check(!F.Menu&&(!Gallery||Views==7),TEXT("Return to play"));Stop(!F.TrialFail);}
}
#endif
