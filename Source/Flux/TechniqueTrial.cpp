#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "ShotCredit.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxTechniqueTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Done;
 static int Views;
 static float Deadline;
 static FFluxOffense Old;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Views=0;Done=false;Deadline=0;}
 if(Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Techniques complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Techniques complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>24.f||
   !FParse::Param(FCommandLine::Get(),TEXT("FluxTechniques"))||
   (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& P=*F.P;auto& G=F.Technique;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Span=[&](float A,float B){return T>=A&&T<B;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.078f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,bool Pressed){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Pressed?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));};
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Techniques OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Techniques FAILED %s t=%.2f page=%d board=%d spec=%d code=%d step=%d ammo=%d reload=%.2f magic=%d/%d"),
     Label,T,int(F.Tree),int(G.Board),P.Spec,G.Run.Code,G.Run.Step,F.Ammo,F.Reload,F.Magic.Casts[0],F.Magic.Casts[1]);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);++Views;
 };
 auto Prepare=[&](int S){
  P.CampaignSeed=F.Seed=757;P.Wave=10;P.Level=150;P.Spec=S;P.Hero=0;P.CacheWave=0;P.Equip(0);
  P.EquipSpell(0,0);P.EquipSpell(1,1);
  P.RepairLens();
  if(S){
   P.LensSelect(0,S==2?2:1);P.LensSelect(1,2);P.LensSelect(2,1);P.LensSelect(3,S==2?2:1);
  }
  F.Sector();F.Ready=true;F.Anomaly=0;F.Spawn=999;F.Left=12;F.BossPending=false;F.ToastTime=0;
  for(auto& B:F.Bots)if(B.Actor)B.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();F.AddBot(1);
  if(F.Bots.IsEmpty()){Stop(false);return;}
  auto& B=F.Bots[0];B.HP=B.Max=1000000;B.Attack=B.Stun=60;B.Wind=0;
  B.Pos=B.Prev=F.Nav.OnFloor(FVector(795,0,0));B.Actor->SetActorLocation(B.At(85));
  F.HP=P.MaxHP();F.Ammo=P.Magazine();F.Mags.Add(0,F.Ammo);
 };
 if(At(.14f))Prepare(0);
 if(At(9.4f))Prepare(1);
 if(At(13.2f))Prepare(2);
 if(T>=.3f&&F.Bots.IsEmpty()){Stop(false);return;}
 if(!F.Menu&&!F.Bots.IsEmpty()){
  auto& B=F.Bots[0];B.Stun=30;B.Attack=60;
  PC->SetControlRotation((B.At(105)-F.Eye->GetComponentLocation()).Rotation());
 }
 Key(.49f,EKeys::Gamepad_DPad_Up);Key(.73f,EKeys::Gamepad_Special_Left);
 if(At(.89f))Check(F.Menu&&F.Tree&&G.Board&&!G.Enabled(F),TEXT("Skills View opens unarmed board"));
 Key(1.f,EKeys::Gamepad_FaceButton_Bottom);
 Key(1.19f,EKeys::Gamepad_DPad_Down);Key(1.38f,EKeys::Gamepad_DPad_Right);
 Key(1.57f,EKeys::Gamepad_FaceButton_Bottom);
 Key(1.76f,EKeys::Gamepad_DPad_Down);Key(1.95f,EKeys::Gamepad_DPad_Left);
 Key(2.14f,EKeys::Gamepad_FaceButton_Bottom);Key(2.33f,EKeys::Gamepad_DPad_Down);
 Key(2.52f,EKeys::Gamepad_FaceButton_Bottom);
 Key(2.71f,EKeys::Gamepad_DPad_Right);Key(2.90f,EKeys::Gamepad_DPad_Left);
 if(At(3.06f)){
  Check(G.Board&&G.Row==3&&G.Run.Code==89&&P.LensCode(0)==89,TEXT("Four independent rows with exclusive selection"));
  Snap(TEXT("LensBoard"));
 }
 Key(3.20f,EKeys::Gamepad_FaceButton_Right);
 Key(3.40f,EKeys::Gamepad_FaceButton_Right);
 Key(3.60f,EKeys::Gamepad_FaceButton_Right);
 Axis(EKeys::Gamepad_RightTriggerAxis,Span(3.88f,4.13f)||Span(6.59f,6.84f)||Span(7.65f,7.88f)||
  Span(10.02f,10.26f)||Span(11.09f,11.38f)||Span(14.f,14.24f)||Span(18.56f,19.19f));
 Axis(EKeys::Gamepad_LeftTriggerAxis,Span(10.45f,10.92f)||Span(14.36f,14.84f)||Span(17.97f,18.4f));
 if(At(4.25f))Check(!F.Menu&&G.Run.Step==1&&F.Ammo<P.Magazine(),TEXT("Gun hit advances one step only"));
 Key(4.36f,EKeys::Gamepad_FaceButton_Left);
 if(At(6.50f)){
  Check(G.Run.Step==2&&F.Reload<=0&&F.Ammo==P.Magazine(),TEXT("Actual reload completion charges second step"));
  Old=FFluxShotCredit::Capture(F);
 }
 if(At(6.97f)){
  Check(G.Ready(F)&&G.Dial(F)==1,TEXT("Fresh trigger readies Gunner"));
  Snap(TEXT("LensCharged"));
 }
 Key(7.21f,EKeys::Gamepad_RightShoulder);
 if(At(7.43f)){
  Check(G.Live(F)&&G.Run.Unlock>F.Age+15&&F.Ammo==P.Magazine()&&F.Pulse>0,TEXT("Nova releases Crossfire and tops up rounds"));
  Deadline=G.Run.Unlock;
  FTechnique::FShot Credit;
  Check(G.Contact(F,F.Bots[0],Old.LensSerial,Credit)==1&&!Credit.Used,TEXT("Older launched shot cannot inherit Crossfire"));
  Snap(TEXT("LensCrossfire"));
 }
 if(At(8.02f))Check(G.Run.Victim,TEXT("Gunfire during Crossfire tracked the victim"));
 Key(8.10f,EKeys::K);Key(8.31f,EKeys::C);Key(8.55f,EKeys::C);Key(8.79f,EKeys::C);
 if(At(8.96f))Check(F.Tree&&P.Spec==0&&G.Enabled(F)&&!G.Live(F)&&!G.Run.Step&&G.Run.Unlock==Deadline,TEXT("Round trip via spec hotkeys cannot duplicate a release"));
 Key(9.01f,EKeys::Tab);Key(9.19f,EKeys::Tab);
 Key(10.66f,EKeys::Gamepad_RightShoulder);
 if(At(11.53f)){
  Check(G.Ready(F)&&F.Magic.Casts[1]==1,TEXT("Medic requires gun-spell-gun"));
  F.HP=P.MaxHP()*.55f;
 }
 Key(11.72f,EKeys::Gamepad_LeftShoulder);
 if(At(11.92f)){
  Check(G.Live(F)&&F.Heal>0&&F.HP>P.MaxHP()*.55f,TEXT("Heal releases Sanctuary"));
  Snap(TEXT("LensSanctuary"));
 }
 if(At(12.38f)){
  F.SinceHit=5;F.Shield=F.Evade=0;
  const float Before=F.HP;F.TakeHit(35);
  Check(G.Run.Rooted&&G.Run.Guard>0&&G.Run.Guard<.2f&&F.HP<Before&&F.HP>Before-35,TEXT("Actual hostile hit consumed bounded anchored guard"));
 }
 Key(14.57f,EKeys::Gamepad_RightShoulder);
 Key(15.f,EKeys::R);
 if(At(17.25f))Check(G.Ready(F)&&F.Magic.Casts[1]==1&&F.Reload<=0,TEXT("Arcanist Spellsteel charged from an actual school cast and reload"));
 Key(17.47f,EKeys::Gamepad_RightShoulder);
 if(At(17.69f)){
  Check(G.Live(F)&&G.Run.School<0&&F.Pulse>0,TEXT("Nova opens Parallax, no automatic spell"));
  Snap(TEXT("LensParallax"));
 }
 Key(18.17f,EKeys::Gamepad_LeftShoulder);
 if(At(18.45f)){
  Check(G.Run.School==0&&G.Run.Threads==3&&F.Magic.Casts[0]==1,TEXT("First spell binds three threads"));
  Old=FFluxShotCredit::Capture(F);
 }
 if(At(19.36f))Check(!G.Run.Threads&&F.Magic.Cooldown[0]<P.Spell(0).Cooldown-2,TEXT("Three direct contacts return school recovery"));
 Key(19.53f,EKeys::K);Key(19.75f,EKeys::BackSpace);Key(19.96f,EKeys::R);
 if(At(20.14f)){
  Check(G.Board&&!G.Enabled(F)&&!G.Live(F)&&G.Run.Unlock>F.Age&&P.LensCode(0)==89,TEXT("Keyboard disable preserves other specs and lockout"));
  Stop(!Gallery||Views==5);
 }
}
#endif
