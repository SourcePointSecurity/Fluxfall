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
 static float Deadline,PulseLeft;
 static unsigned Epoch;
 static FFluxOffense Old;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Views=0;Done=false;Deadline=PulseLeft=0;Epoch=0;}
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
   UE_LOG(LogTemp,Error,TEXT("Techniques FAILED %s t=%.2f page=%d board=%d spec=%d code=%d step=%d ammo=%d reload=%.2f magic=%d/%d class=%d picker=%d focus=%d lock=%.3f age=%.3f live=%d"),
     Label,T,int(F.Tree),int(G.Board),P.Spec,G.Run.Code,G.Run.Step,F.Ammo,F.Reload,F.Magic.Casts[0],F.Magic.Casts[1],
     P.Calling(),int(F.Classes.Active),F.Classes.Id,G.Run.Unlock,F.Age,int(G.Live(F)));
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);++Views;
 };
 auto Prepare=[&](int S){
  P.CampaignSeed=F.Seed=757;P.Wave=10;P.Level=150;P.Hero=0;P.CacheWave=0;P.Equip(0);
  if(!P.ChooseCalling(S,0,0)||P.Spec!=S||P.Calling()!=S){Stop(false);return;}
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
 if(At(11.4f))Prepare(1);
 if(At(15.2f))Prepare(2);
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
  Span(12.02f,12.26f)||Span(13.09f,13.38f)||Span(16.f,16.24f)||Span(20.56f,21.19f));
 Axis(EKeys::Gamepad_LeftTriggerAxis,Span(12.45f,12.92f)||Span(16.36f,16.84f)||Span(19.97f,20.4f));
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
 // C opens the class gallery. Merely browsing must keep Crossfire
 // live. Committing a different base cancels it and carries the lock.
 Key(8.10f,EKeys::K);Key(8.31f,EKeys::C);Key(8.51f,EKeys::Right);
 if(At(8.67f)){
  Check(F.Menu&&F.Tree&&F.Classes.Active&&F.Classes.Id==FluxClasses::Medic&&
    P.Calling()==FluxClasses::Gunner&&G.Live(F)&&G.Run.Unlock==Deadline&&F.Pulse>0,
    TEXT("Browsing Medic preserves Gunner and active Crossfire"));
  Epoch=G.Run.Epoch;PulseLeft=F.Pulse/P.Cooldown();
 }
 auto Committed=[&](int Id,const TCHAR* Description){
  Check(F.Menu&&F.Tree&&!F.Classes.Active&&P.Calling()==Id&&P.Spec==Id&&G.Run.Spec==Id&&
    G.Run.Epoch!=Epoch&&!G.Live(F)&&!G.Ready(F)&&!G.Run.Step&&!G.Run.Victim&&
    G.Run.Unlock==Deadline&&Deadline>F.Age&&P.LensCode(0)==89&&
    FMath::IsNearlyEqual(F.Pulse/P.Cooldown(),PulseLeft,.0001f),Description);
  Epoch=G.Run.Epoch;
 };
 Key(8.73f,EKeys::F);
 if(At(8.89f))Committed(FluxClasses::Medic,TEXT("Applying Medic clears the active release and preserves both cooldowns"));
 Key(9.01f,EKeys::C);Key(9.21f,EKeys::Right);Key(9.41f,EKeys::F);
 if(At(9.57f))Committed(FluxClasses::Arcanist,TEXT("Applying Arcanist preserves the lock across the second switch"));
 Key(9.69f,EKeys::C);Key(9.88f,EKeys::Left);Key(10.07f,EKeys::Left);Key(10.26f,EKeys::F);
 if(At(10.43f)){
  Committed(FluxClasses::Gunner,TEXT("Round trip via class hotkeys cannot duplicate a release"));
  Check(G.Enabled(F)&&G.Run.Code==89,TEXT("Returning to Gunner restores its four technique choices"));
 }
 Key(10.64f,EKeys::Tab);Key(10.84f,EKeys::Tab);
 if(At(11.06f))Check(!F.Menu&&!F.Classes.Active&&G.Enabled(F)&&!G.Live(F)&&!G.Ready(F)&&
   !G.Run.Step&&G.Run.Unlock==Deadline&&Deadline>F.Age&&F.Pulse>0,TEXT("Cooldown remains spent when combat resumes"));
 Key(12.66f,EKeys::Gamepad_RightShoulder);
 if(At(13.53f)){
  Check(G.Ready(F)&&F.Magic.Casts[1]==1,TEXT("Medic requires gun-spell-gun"));
  F.HP=P.MaxHP()*.55f;
 }
 Key(13.72f,EKeys::Gamepad_LeftShoulder);
 if(At(13.92f)){
  Check(G.Live(F)&&F.Heal>0&&F.HP>P.MaxHP()*.55f,TEXT("Heal releases Sanctuary"));
  Snap(TEXT("LensSanctuary"));
 }
 if(At(14.38f)){
  F.SinceHit=5;F.Shield=F.Evade=0;
  const float Before=F.HP;F.TakeHit(35);
  Check(G.Run.Rooted&&G.Run.Guard>0&&G.Run.Guard<.2f&&F.HP<Before&&F.HP>Before-35,TEXT("Actual hostile hit consumed bounded anchored guard"));
 }
 Key(16.57f,EKeys::Gamepad_RightShoulder);
 Key(17.f,EKeys::R);
 if(At(19.25f))Check(G.Ready(F)&&F.Magic.Casts[1]==1&&F.Reload<=0,TEXT("Arcanist Spellsteel charged from an actual school cast and reload"));
 Key(19.47f,EKeys::Gamepad_RightShoulder);
 if(At(19.69f)){
  Check(G.Live(F)&&G.Run.School<0&&F.Pulse>0,TEXT("Nova opens Parallax, no automatic spell"));
  Snap(TEXT("LensParallax"));
 }
 Key(20.17f,EKeys::Gamepad_LeftShoulder);
 if(At(20.45f)){
  Check(G.Run.School==0&&G.Run.Threads==3&&F.Magic.Casts[0]==1,TEXT("First spell binds three threads"));
  Old=FFluxShotCredit::Capture(F);
 }
 if(At(21.36f))Check(!G.Run.Threads&&F.Magic.Cooldown[0]<P.Spell(0).Cooldown-2,TEXT("Three direct contacts return school recovery"));
 Key(21.53f,EKeys::K);Key(21.75f,EKeys::BackSpace);Key(21.96f,EKeys::R);
 if(At(22.14f)){
  Check(G.Board&&!G.Enabled(F)&&!G.Live(F)&&G.Run.Unlock>F.Age&&P.LensCode(0)==89,TEXT("Keyboard disable preserves other specs and lockout"));
  Stop(!Gallery||Views==5);
 }
}
#endif
