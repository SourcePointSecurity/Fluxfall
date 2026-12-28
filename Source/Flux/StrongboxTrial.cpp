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
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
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
 Axis(EKeys::Gamepad_LeftTriggerAxis,(T>.98f&&T<2.52f)||(T>2.94f&&T<4.12f)||(T>4.65f&&T<5.31f)||
  (T>5.95f&&T<6.63f)||(T>7.83f&&T<8.24f)||(T>9.02f&&T<10.14f)||(T>11.37f&&T<12.5f));
 Axis(EKeys::Gamepad_RightTriggerAxis,T>4.98f&&T<5.16f);
 if(At(.14f)){
  P.CampaignSeed=F.Seed=757;P.Wave=2;P.Level=20;P.Equip(0);P.CacheWave=0;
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
 Key(3.31f,EKeys::Gamepad_FaceButton_Top);
 if(At(4.04f))Check(P.Equipped==1&&Q.Shown==P.Gun().Model&&P.CaseFind==Stock&&!Q.Hold.Pressing,TEXT("Weapon swap cancels and refreshes held model"));
 if(At(4.29f))Aim(1);
 if(At(4.92f))Check(Q.Hold.Pressing,TEXT("Tune armed on swapped gun"));
 if(At(5.26f))Check(!Q.Hold.Pressing&&F.Ammo<P.Magazine()&&P.CaseFind==Stock,TEXT("Firing cancels channel"));
 if(At(5.53f))Aim(1);
 if(At(6.23f)){Check(Q.Hold.Pressing,TEXT("New channel before hit"));F.TakeHit(4);}
 if(At(6.52f))Check(!Q.Hold.Pressing&&P.CaseFind==Stock,TEXT("Taking damage cancels"));
 if(At(6.87f)){
  F.ReturnHome();
  Check(!F.Ready&&!Earlier.IsValid()&&Q.Stand.IsValid()&&P.CaseFind==Stock&&Q.Place.Equals(OldSite,1.),TEXT("Title recreates the same stock and site"));
  Still();Aim(0);
 }
 // A new sector resets SinceHit. Separate the 650 ms protection interval
 // and 160 ms neutral preview from the following fresh LT edge.
 if(At(7.43f))Check(!Q.Hold.Armed&&!Q.Hold.Pressing,TEXT("Retry protects interaction during spawn"));
 if(At(7.78f))Check(Q.Hold.Armed&&Q.Guard,TEXT("Neutral after retry"));
 if(At(7.99f))Check(Q.Hold.Pressing,TEXT("Ready after retry"));
 Key(8.03f,EKeys::Gamepad_FaceButton_Right);
 if(At(8.21f))Check(F.Slide>0&&!Q.Hold.Pressing&&P.CaseFind==Stock,TEXT("Dash cancels"));
 if(At(8.61f))Aim(0);
 if(At(9.52f)){Check(Q.Hold.Pressing,TEXT("Controller confirmation"));Snap(TEXT("GalleryTaking"));}
 if(At(10.06f)){
  Check(P.Owned.Contains(Stock)&&P.CaseFind==GalleryCase::Claimed&&!Q.Stand.IsValid()&&!Q.DropLine.IsEmpty(),TEXT("One permanent find"));
  Snap(TEXT("GalleryReceipt"));
 }
 if(At(10.43f)){
  F.Sector();Still();
  Check(!Q.Stand.IsValid()&&!P.PrepareCase(false),TEXT("Retry cannot duplicate"));
  P.Level=200;P.Wave=3;P.CacheWave=0;P.Equip(0);
  auto& R=P.Rolls[0];R.Quality=9;R.Primary=3;R.Secondary=2;R.FirstValue=R.SecondValue=26;
  F.Sector();Still();Check(Q.Stand.IsValid(),TEXT("Second cabinet"));
  F.Ammo=Ammo=2;Metal=P.Alloy;XP=P.GunXP[0];Aim(1);
 }
 if(At(11.29f)){
  Check(Q.Selection==1&&Q.Hold.Armed&&Q.Card.After.XP-XP==240&&Q.Card.After.Alloy-Metal==12,TEXT("Exact capped payout preview"));Snap(TEXT("GalleryTune"));
 }
 if(At(12.44f)){
  Check(!Q.Stand.IsValid()&&P.GunXP[0]==XP+240&&P.Alloy==Metal+12&&F.Ammo==Ammo&&P.Owned.Contains(Stock),
    TEXT("No magazine refill or inventory loss"));
  Snap(TEXT("GalleryTuneReceipt"));
 }
 if(At(13.1f))Stop(!Gallery||Views==6);
}
#endif
