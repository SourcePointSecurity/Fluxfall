#include "ArsenalBook.h"
#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

// Controller proof against three real range targets, including live receiver parts.
// Idle time left between swaps prevents carryover from a held trigger or rapid tap.
void FluxHighwaterTrial(AField& F,float Before)
{
 struct FProof
 {
  TWeakObjectPtr<AField> Owner;
  int Family=0,Checks=0,Views=0,Stock=0;
  bool FlankHit=false,Given=false,Loaded=false,Stroke=false,Triggered=false,Exchanged=false,Snapped=false,Closed=false;
  float Start=0.f;
 };
 static FProof S;
 if(S.Owner.Get()!=&F||Before<=0){S=FProof{};S.Owner=&F;}
 if(S.Closed)return;
 const float Time=F.Clock;
 const int Model=Highwater::Gannet+S.Family;
 const int Id=Highwater::First+Highwater::Variants*S.Family;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto Assert=[&](bool OK,const TCHAR* Label){
  ++S.Checks;
  if(OK||F.TrialFail)return;
  F.TrialFail=true;
  UE_LOG(LogTemp,Error,TEXT("Highwater failure %s model=%d at=%.3f shots=%d contacts=%d techniques=%d passes=%d ammo=%d"),
     Label,Model,Time-S.Start,F.Afterstorm.Shots,F.Afterstorm.Contacts,F.Afterstorm.Tech,F.Afterstorm.Passes,F.Ammo);
 };
 auto Finish=[&](){
  S.Closed=true;
  UE_LOG(LogTemp,Display,TEXT("Highwater complete %s checks=%d models=%d views=%d"),
      F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Checks,S.Family,S.Views);
  FPlatformMisc::RequestExit(false);
 };
 Assert(F.Test&&F.TrialMode&&PC&&F.P&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&Time<40,
    TEXT("disposable controller trial"));
 if(F.TrialFail){Finish();return;}
 if(Time<.24f)return;
 if(!F.Proof.Active){
  F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
  F.Proof.Setup.Lane=2;F.Proof.Setup.Distance=1;F.Proof.Restart(F);
  Assert(F.Proof.Active&&F.Proof.Loan&&F.P!=F.Story&&F.P->GunCount()==Arsenal::End,TEXT("loaner profile"));
  if(F.TrialFail){Finish();return;}
  F.P->StyleBits=4095;F.P->PrismMask=255;F.P->PrismRepair();
 }
 if(S.Family>=Highwater::Models){
  if(FScreenshotRequest::IsScreenshotRequested())return;
  F.P->Equip(0);F.Equip();
  Assert(!F.AfterstormView.Active()&&!F.Afterstorm.Anchor.IsValid()&&!F.Afterstorm.Tide.Primed&&
      S.Views==16&&!F.P->SaveRevision(),TEXT("released hardware, all views, isolated saves"));
  Finish();return;
 }
 auto& P=*F.P;
 auto& Rig=F.AfterstormView;
 auto& Attack=F.Afterstorm;
 if(!S.Given){
  P.Skins[Id]=0;
  if(S.Family==1||S.Family==3)Assert(P.PrismFit(Id,Prism::Pair(S.Family,S.Family+4)),TEXT("optical mounts"));
  Assert(P.Equip(Id),TEXT("equippable"));
  F.Proof.Setup.Lane=Model==Highwater::Snowline?2:3;
  F.Proof.Setup.Distance=Model==Highwater::Thresher?0:1;
  F.Proof.Restart(F);
  F.Equip();F.FillMag();F.Swap=F.Aim=F.Reload=F.Fire=F.Cast=F.Kick=F.Rebound=0;
  F.BlockTrigger=false;F.ToastTime=0;F.Cursor=P.Owned.IndexOfByKey(Id);
  PC->SetControlRotation(FRotator::ZeroRotator);
  S.Given=true;S.Start=Time;S.Stock=F.Ammo;
  S.FlankHit=S.Stroke=S.Triggered=S.Exchanged=S.Snapped=S.Loaded=false;
  Assert(Rig.Active()&&Rig.Model==Model&&Rig.Drive.IsValid()&&!Attack.Tide.Primed&&
      !Attack.Anchor.IsValid()&&Attack.Gun==Id&&F.Bots.Num()==3,TEXT("receiver binding"));
  if(F.TrialFail){Finish();return;}
 }
 const float U=Time-S.Start;
 auto Due=[&](float T){return Before-S.Start<T&&U>=T;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Axis=[&](FKey Key,bool Held){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Held?1.f:0.f,Time-Before,1,FPlatformTime::Cycles64()));
 };
 auto Tap=[&](FKey Key,float At){
  if(Due(At)||Due(At+.09f))
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Due(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Snap=[&](const TCHAR* Phase){
  ++S.Views;
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  Assert(!FScreenshotRequest::IsScreenshotRequested(),TEXT("independent frames"));
  const auto File=FString::Printf(TEXT("Highwater%s%s.png"),P.Gun(Id).Name,Phase);
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
 };
 Axis(EKeys::Gamepad_LeftTriggerAxis,U>.48f&&U<2.87f);
 Axis(EKeys::Gamepad_RightTriggerAxis,U>1.64f&&U<2.71f);
 Tap(EKeys::Gamepad_LeftThumbstick,1.01f);Tap(EKeys::Gamepad_FaceButton_Left,3.08f);
 if(Due(.34f)){
  Assert(Rig.Lamps[0].IsValid()&&F.Hands.DebugState(F).Valid,TEXT("emitter and grip"));
  for(int I=0;I<6;++I){
   auto* Piece=F.VectorParts[I].Get();
   Assert(Piece->GetNumSections()>0&&Piece->GetAttachParent()==F.Weapon.Get(),TEXT("mechanism section"));
  }
  Snap(TEXT("Ready"));
 }
 if(Due(1.46f)){
  Assert(F.Aim>.98f&&F.Optic.Ring.High&&F.Sights.Ready(),TEXT("zoom detent"));
  if(Model==Highwater::Snowline)Assert(Attack.Tide.Primed,TEXT("focus before discharge"));
  Snap(TEXT("Sight"));
 }
 if(U>1.57f&&U<3.04f){
  S.FlankHit|=F.Bots.Num()==3&&(F.Bots[0].Flash>0||F.Bots[2].Flash>0);
  auto State=F.Hands.DebugState(F);
  if(State.TriggerYaw<-1&&FMath::Abs(F.VectorParts[3]->GetRelativeRotation().Pitch-1.2*State.TriggerYaw)<.08)
   S.Triggered=true;
  if(Rig.Drive.IsValid()&&Rig.Drive->GetRelativeLocation().X<-.071)S.Stroke=true;
  if(!S.Snapped&&Attack.Tech>0){Snap(TEXT("Release"));S.Snapped=true;}
 }
 if(Due(2.95f)){
  Assert(Attack.Shots>0&&F.Ammo==S.Stock-Attack.Shots&&Attack.Tech>0&&Attack.Contacts>0,
    TEXT("live technique and ammunition"));
  if(Model==Highwater::Snowline)Assert(Attack.Passes>=2,TEXT("piercing lance"));
  if(Model==Highwater::Gannet||Model==Highwater::Killick)
   Assert(S.FlankHit,TEXT("secondary damage"));
 }
 if(F.Reload>0){
  const float R=1.f-F.Reload/P.ReloadTime();
  if(R>.421f&&!S.Exchanged){S.Exchanged=true;Snap(TEXT("Reload"));}
  if(R>.66f&&!S.Loaded){
   Assert(F.Hands.DebugState(F).ContactError<.01,TEXT("magazine seating"));
   S.Loaded=true;
  }
 }else if(U>3.43f){
  Assert(S.Exchanged&&S.Loaded&&S.Stroke&&S.Triggered&&S.Snapped&&F.Ammo==P.Magazine(),TEXT("animated firing and reload"));
  UE_LOG(LogTemp,Display,TEXT("Highwater range %s shots=%d contacts=%d techniques=%d passes=%d"),
     P.Gun(Id).Name,Attack.Shots,Attack.Contacts,Attack.Tech,Attack.Passes);
  S.Given=false;++S.Family;
 }
}
#endif
