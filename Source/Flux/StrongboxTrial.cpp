#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "WhitecapRules.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void FluxGallerySalvage(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Done;
 static int Views,Stock,Ammo,Metal,XP;
 static FVector OldSite;

 static TWeakObjectPtr<AActor> Earlier;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Done=false;Views=Stock=Ammo=Metal=XP=0;Earlier.Reset();}
 if(Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Cabinet complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Cabinet complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>18.f||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxGallerySalvage"))||
    (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& P=*F.P;auto& Q=F.Cabinet;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K,float Duration=.075f){
  if(At(When)||At(When+Duration))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Cabinet OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Cabinet FAILED %s t=%.2f sector=%d dead=%d chart=%d alive=%d slot=%d idle=%d guard=%d stock=%d"),
     Label,T,P.Wave,int(F.Dead),int(F.Chart),int(Q.Stand.IsValid()),Q.Selection,int(Q.Hold.Armed),int(Q.Guard),P.CaseFind);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);++Views;
 };
 auto Still=[&](){
  F.Ready=true;F.Anomaly=0;F.Spawn=999;F.Left=12;F.BossPending=false;F.ToastTime=0;
  for(auto& B:F.Bots)if(B.Actor)B.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();F.HP=P.MaxHP();F.Evade=0;F.Menu=false;
 };
 auto Aim=[&](int Side){
  const FVector Pos=Q.Place+Q.Facing*216.+FVector(0,0,95);
  F.GetCharacterMovement()->StopMovementImmediately();
  F.SetActorLocation(Pos,false,nullptr,ETeleportType::TeleportPhysics);
  PC->SetControlRotation((Q.Sights[Side]-Pos-FVector(0,0,68)).Rotation());
 };
 auto Axis=[&](FKey K,bool On){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,On?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 };
 Axis(EKeys::Gamepad_LeftTriggerAxis,(T>.98f&&T<2.52f)||(T>2.94f&&T<4.12f)||(T>6.12f&&T<7.34f)||
  (T>8.65f&&T<9.31f)||(T>9.95f&&T<10.63f)||(T>11.83f&&T<12.24f)||(T>13.02f&&T<14.14f)||(T>15.37f&&T<16.5f));
 Axis(EKeys::Gamepad_RightTriggerAxis,T>8.98f&&T<9.16f);
 if(At(.14f)){
  P.CampaignSeed=F.Seed=757;P.Wave=2;P.Level=20;P.Equip(0);P.CacheWave=0;
  Check(P.ChooseCalling(FluxClasses::Gunner,FluxClasses::Plan(0,1)),TEXT("Learn first Gunner path"));
  F.Sector();Still();Stock=P.CaseFind;Earlier=Q.Stand;OldSite=Q.Place;
  const auto* M=Q.Stand.IsValid()?Cast<UProceduralMeshComponent>(Q.Stand->GetRootComponent()):nullptr;
  Check(M&&M->GetNumSections()>0&&M->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&Q.Refreshes==2&&
   Stock>=0&&!P.Owned.Contains(Stock),TEXT("Fresh indoor stock without collision"));
 }
 Key(.43f,EKeys::Gamepad_DPad_Right);
 if(At(.72f)){Check(F.Chart,TEXT("Map opens on controller"));Snap(TEXT("GalleryTreasureMap"));}
 Key(.82f,EKeys::Gamepad_FaceButton_Right);
 if(At(1.21f))Aim(0);
 if(At(2.42f))Check(Q.Near&&!Q.Hold.Pressing&&P.CaseFind==Stock,TEXT("Walking up aiming cannot redeem"));
 if(At(2.85f)){Check(Q.Selection==0&&Q.Hold.Armed&&Q.Refreshes==2,TEXT("Neutral preview re-arms without reloading geometry"));Snap(TEXT("GalleryFind"));}
 if(At(3.21f))Check(Q.Hold.Pressing&&F.SpellAim,TEXT("LT alone starts alignment even when spell chord available"));
 // Each interrupted hold outlasts the full purchase interval. Even after
 // the skill button is released, aim alone must not re-arm the cabinet.
 Key(3.31f,EKeys::Gamepad_FaceButton_Top);
 auto Kept=[&](){
  return Q.Stand.IsValid()&&Q.Selection==0&&P.CaseFind==Stock&&!P.Owned.Contains(Stock)&&
   !Q.Hold.Armed&&!Q.Hold.Pressing&&Q.Hold.Time==0;
 };
 if(At(3.55f))Check(Kept()&&P.Equipped==0&&F.Calling.Starts==1&&F.Calling.Active(),
    TEXT("LT plus Y starts signature and cancels alignment without swapping"));
 if(At(4.04f))Check(Kept()&&Q.Refreshes==2,TEXT("Keeping LT down after a signature cannot redeem"));
 Key(4.52f,EKeys::RightMouseButton,1.2f);
 if(At(4.76f))Check(Q.Hold.Pressing&&F.Calling.Active(),TEXT("Neutral aim can re-arm while a signature lasts"));
 Key(4.88f,EKeys::Four);
 if(At(5.13f))Check(Kept()&&P.Equipped==0&&F.Arts.Slots[0].Starts==1,
    TEXT("Keyboard path cast interrupts mouse alignment"));
 if(At(5.61f))Check(Kept()&&Q.Refreshes==2,TEXT("Holding mouse aim after a path cannot redeem"));
 if(At(6.39f))Check(Q.Hold.Pressing&&Q.Shown==P.Gun().Model,TEXT("Fresh alignment before swap"));
 Key(6.50f,EKeys::Q);
 if(At(7.25f))Check(Kept()&&P.Equipped==1&&Q.Shown==P.Gun().Model&&Q.Refreshes==3,
    TEXT("Weapon swap cancels and refreshes held model"));
 // The controller weapon tap is evaluated on release with LT neutral.
 // The trial profile owns three weapons. Check the third model and
 // the wrap back to the first, with one model refresh on each release.
 Key(7.48f,EKeys::Gamepad_FaceButton_Top);
 if(At(7.77f))Check(P.Equipped==2&&Q.Shown==P.Gun().Model&&Q.Refreshes==4&&
    Q.Stand.IsValid()&&P.CaseFind==Stock&&F.Calling.Starts==1&&!Q.Hold.Pressing,
    TEXT("Neutral Y advances to third weapon without consuming an offer"));
 Key(7.89f,EKeys::Gamepad_FaceButton_Top);
 if(At(8.18f))Check(P.Equipped==0&&Q.Shown==P.Gun().Model&&Q.Refreshes==5&&
    Q.Stand.IsValid()&&P.CaseFind==Stock&&F.Calling.Starts==1&&!Q.Hold.Pressing,
    TEXT("Neutral Y swaps back and refreshes exactly one model"));
 if(At(8.29f))Aim(1);
 if(At(8.92f))Check(Q.Hold.Pressing&&Q.Selection==1,TEXT("Tune armed on swapped gun"));
 if(At(9.26f))Check(!Q.Hold.Pressing&&F.Ammo<P.Magazine()&&P.CaseFind==Stock,TEXT("Firing cancels channel"));
 if(At(9.53f))Aim(1);
 if(At(10.23f)){Check(Q.Hold.Pressing,TEXT("New channel before hit"));F.TakeHit(4);}
 if(At(10.52f))Check(!Q.Hold.Pressing&&P.CaseFind==Stock,TEXT("Taking damage cancels"));
 if(At(10.87f)){
  F.ReturnHome();
  Check(!F.Ready&&!Earlier.IsValid()&&Q.Stand.IsValid()&&P.CaseFind==Stock&&Q.Place.Equals(OldSite,1.),TEXT("Title recreates the same stock and site"));
  Still();Aim(0);
 }
 // A new sector resets SinceHit. Separate the 650 ms protection interval
 // and 160 ms neutral preview from the following fresh LT edge.
 if(At(11.43f))Check(!Q.Hold.Armed&&!Q.Hold.Pressing,TEXT("Retry protects interaction during spawn"));
 if(At(11.78f))Check(Q.Hold.Armed&&Q.Guard,TEXT("Neutral after retry"));
 if(At(11.99f))Check(Q.Hold.Pressing,TEXT("Ready after retry"));
 Key(12.03f,EKeys::Gamepad_FaceButton_Right);
 if(At(12.21f))Check(F.Slide>0&&!Q.Hold.Pressing&&P.CaseFind==Stock,TEXT("Dash cancels"));
 if(At(12.61f))Aim(0);
 if(At(13.52f)){Check(Q.Hold.Pressing,TEXT("Controller confirmation"));Snap(TEXT("GalleryTaking"));}
 if(At(14.06f)){
  Check(P.Owned.Contains(Stock)&&P.CaseFind==GalleryCase::Claimed&&!Q.Stand.IsValid()&&!Q.DropLine.IsEmpty(),TEXT("One permanent find"));
  Snap(TEXT("GalleryReceipt"));
 }
 if(At(14.43f)){
  F.Sector();Still();
  Check(!Q.Stand.IsValid()&&!P.PrepareCase(false),TEXT("Retry cannot duplicate"));
  P.Level=200;P.Wave=3;P.CacheWave=0;P.Equip(0);
  auto& R=P.Rolls[0];R.Quality=9;R.Primary=3;R.Secondary=2;R.FirstValue=R.SecondValue=26;
  F.Sector();Still();Check(Q.Stand.IsValid(),TEXT("Second cabinet"));
  F.Ammo=Ammo=2;Metal=P.Alloy;XP=P.GunXP[0];Aim(1);
 }
 if(At(15.29f)){
  Check(Q.Selection==1&&Q.Hold.Armed&&Q.Card.After.XP-XP==240&&Q.Card.After.Alloy-Metal==12,TEXT("Exact capped payout preview"));Snap(TEXT("GalleryTune"));
 }
 if(At(16.44f)){
  Check(!Q.Stand.IsValid()&&P.GunXP[0]==XP+240&&P.Alloy==Metal+12&&F.Ammo==Ammo&&P.Owned.Contains(Stock),
    TEXT("No magazine refill or inventory loss"));
  Snap(TEXT("GalleryTuneReceipt"));
 }
 if(At(17.1f))Stop(!Gallery||Views==6);
}
#endif
