#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxLodestarKitTrial(AField& F,float Previous)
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
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("LodestarKit complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("LodestarKit complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>15.f||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxLodestarKit"))||
    (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& P=*F.P;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("LodestarKit OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("LodestarKit FAILED %s t=%.2f equipped=%d cursor=%d forge=%d menu=%d request=%d"),
     Label,T,P.Equipped,F.Cursor,F.ForgeRow,int(F.Menu),P.Requests.Pending);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);++Views;
 };
 auto Focus=[&](int Id){return F.Menu&&P.Owned.IsValidIndex(F.Cursor)&&P.Owned[F.Cursor]==Id;};
 if(At(.14f)){
  P.CampaignSeed=F.Seed=757;P.Level=4;P.Wave=2;P.Spec=1;P.Owned={0,1};P.Equip(0);
  for(int Id:{128,129,130,131,152,153,154,155})if(P.Gun(Id).Unlock<=4)P.Owned.AddUnique(Id);
  P.Requests=FSalvageBook{};F.Sector();F.Ready=true;F.Spawn=999;F.Left=20;F.Evade=40;
  F.ToastTime=0;F.BossPending=false;F.Menu=false;
  Check(P.Requests.Cards.Num()==3&&P.Requests.Cards[2]==272,TEXT("New element on third card"));
 }
 Key(.35f,EKeys::Gamepad_Special_Right);
 const float X=T>=.66f&&T<.87f?-1.f:0.f;
 PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightX,X,T-Previous,1,FPlatformTime::Cycles64()));
 Key(1.01f,EKeys::Gamepad_DPad_Left);
 if(At(1.21f)){
  Check(F.RequestMenu.Active&&F.RequestMenu.Row==2&&P.Requests.Pending<0,TEXT("Right-stick flick opens, left wraps to Sundog"));
  Snap(TEXT("LodestarRequest"));
 }
 Key(1.56f,EKeys::Gamepad_FaceButton_Bottom);
 Key(1.80f,EKeys::Gamepad_FaceButton_Right);
 Key(2.02f,EKeys::Gamepad_Special_Right);
 if(At(2.23f)){
  Check(!F.Menu&&!F.RequestMenu.Active&&P.Requests.Pending==272&&!P.Owned.Contains(272),TEXT("Reservation survives exit"));
  const int Drop=P.RollLoot(true);
  Check(Drop==272&&P.Requests.Paid==2&&P.Requests.Pending<0&&P.Owned.Contains(272)&&P.Rarity(272)>=2,TEXT("Actual elite order honored"));
  if(Drop!=272){Stop(false);return;}
  F.Prize(Drop,F.GetActorLocation()+FVector(800,0,30));
 }
 Key(2.45f,EKeys::Tab);Key(2.69f,EKeys::N);
 Key(2.92f,EKeys::Enter);
 if(At(3.12f)){
  Check(Focus(272)&&!F.RequestMenu.Active&&P.Equipped==0,TEXT("Receipt inspects without equipping"));
  Snap(TEXT("LodestarFirst"));
 }
 Key(3.52f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(3.78f)){
  Check(P.Equipped==272&&!F.Menu,TEXT("Equip reserved carbine"));
  P.Level=500;P.Alloy=2550;P.GunXP[272]=85440;
  auto& R=P.Rolls[272];R.Quality=7;R.ItemLevel=500;R.Primary=5;R.Secondary=1;R.FirstValue=21;R.SecondValue=16;R.TemperHits=59;
  R.Refract=false;
 }
 Key(3.99f,EKeys::Gamepad_Special_Right);
 Key(4.19f,EKeys::Gamepad_LeftThumbstick);Key(4.42f,EKeys::Gamepad_FaceButton_Top);
 if(At(4.60f)){
  Check(Focus(272)&&F.ForgeRow==0&&!P.Roll(272).Refract&&P.Spec==1,TEXT("Cannot switch early or change specialization"));
  P.Rolls[272].TemperHits=60;F.Magic.Cooldown[1]=5;
 }
 Key(4.77f,EKeys::Gamepad_FaceButton_Top);Key(4.77f,EKeys::Gamepad_DPad_Right);
 Key(4.99f,EKeys::Gamepad_DPad_Left);Key(4.99f,EKeys::Gamepad_DPad_Up);
 if(At(5.16f))Check(F.ForgeRow==8&&!P.Roll(272).Refract,TEXT("Movement wins over accidental switch and wraps to rarity"));
 Key(5.31f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(5.49f))Check(P.Rarity(272)==8&&P.Alloy==1450,TEXT("Promote to Zenith"));
 Key(5.66f,EKeys::SpaceBar);
 Key(5.93f,EKeys::Gamepad_FaceButton_Top);
 if(At(6.19f)){
  Check(P.Rarity(272)==9&&!P.Alloy&&P.Offense().Refract&&P.Offense().Matched&&F.Magic.Cooldown[1]==5,
      TEXT("Polaris and Conduit selection preserve timers and cost exactly 2550"));
  Snap(TEXT("LodestarConduit"));
 }
 Key(6.62f,EKeys::C);
 if(At(6.83f))Check(!P.Offense().Refract&&P.Spec==1&&!P.Alloy,TEXT("Free keyboard restore"));
 Key(6.96f,EKeys::C);
 Key(7.13f,EKeys::Gamepad_FaceButton_Right);
 if(At(7.39f)){
  Check(Focus(272)&&F.ForgeRow<0&&P.Roll(272).Refract&&F.Magic.Cooldown[1]==5,TEXT("Forge returns to same gun"));
  P.Rolls[272].Primary=0;
  Snap(TEXT("LodestarPolaris"));
 }
 Key(7.84f,EKeys::P);Key(8.07f,EKeys::Gamepad_DPad_Right);
 Key(8.30f,EKeys::Gamepad_DPad_Down);Key(8.52f,EKeys::Gamepad_DPad_Down);
 if(At(8.75f)){
  Check(F.Workshop.Active&&F.Workshop.GunId==272&&F.Workshop.Research&&!P.Attuned(272),TEXT("Workshop preview for neutral traits"));
  if(Gallery)Check(F.Workshop.RenderedResearch==272,TEXT("research pane drew the selected receiver"));
  Snap(TEXT("LodestarResearch"));
 }
 Key(9.23f,EKeys::Gamepad_FaceButton_Right);
 Key(9.5f,EKeys::Tab);
 if(At(9.78f)){
  Check(!F.Menu&&!F.Workshop.Active&&P.Equipped==272&&P.Roll(272).Refract&&!P.Alloy,TEXT("Clean exit and no research spend"));
  Stop(!Gallery||Views==5);
 }
}
#endif
