#include "ZephyrCards.h"
#include "BreakshoreRules.h"
#include "CausewayRules.h"
#include "CisternCards.h"
#include "Field.h"
#include "Campaign.h"
#if !UE_BUILD_SHIPPING
#include "SkyCards.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void FluxSurveyTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Done;
 static int Views,Sector,Before;
 static FVector OldSite;
 static float ReloadFraction;
 static TWeakObjectPtr<AActor> Earlier;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Done=false;Views=Sector=Before=0;Earlier.Reset();}
 if(Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Soundings complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Soundings complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>20.f||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxSoundings"))||
    (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& P=*F.P;auto& Q=F.Soundings;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Soundings OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Soundings FAILED %s t=%.2f sector=%d dead=%d chart=%d page=%d choices=%d area=%d mask=%d paid=%d"),
     Label,T,P.Wave,int(F.Dead),int(F.Chart),int(Q.Panel),Q.Cursor,Q.Count,P.SurveyMask,P.SurveyPaid);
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
  F.Bots.Reset();F.Squad.Reset();F.HP=P.MaxHP();F.Evade=60;
 };
 auto Approach=[&](int I,int Gap){
  if(!Q.Rig[I].IsValid()){Check(false,TEXT("Instrument actor loaded"));return;}
  const FVector Pos=Q.Site[I]-Q.Site[I].GetSafeNormal2D()*Gap+FVector(0,0,98);
  F.GetCharacterMovement()->StopMovementImmediately();
  F.SetActorLocation(Pos,false,nullptr,ETeleportType::TeleportPhysics);
  PC->SetControlRotation((Q.Site[I]+FVector(0,0,70)-Pos-FVector(0,0,68)).Rotation());
 };
 if(At(.14f)){
  P.CampaignSeed=F.Seed=757;P.Level=100;P.Equip(0);P.CacheWave=0;
  // Deal the complete active deck. The first 80 cards of some campaigns
  // no longer contain a polar survey between two non-summit sectors.
  for(Sector=11;Sector<=Breakshore::Count;Sector++)
   if(const int Card=Breakshore::Card(uint32(F.Seed)+7919u*uint32(Sector),Sector);Card>=Whitecap::First&&Card<Railhead::First&&
      FluxRun::SummitSlot(F.Seed,Sector)==INDEX_NONE&&FluxRun::SummitSlot(F.Seed,Sector+1)==INDEX_NONE)break;
  if(Sector>Breakshore::Count){Check(false,TEXT("Eligible polar survey in campaign deck"));Stop(false);return;}
  P.Wave=Sector;auto& R=P.Rolls[0];R.Quality=4;R.Primary=1;R.Secondary=3;R.FirstValue=15;R.SecondValue=8;
  F.Sector();Still();OldSite=Q.Site[0];Earlier=Q.Rig[0];
  Check(Q.Count==3&&!Q.Track&&!P.SurveyMask&&!P.SurveyPaid,TEXT("Three optional stations on a fresh polar district"));
  for(int I=0;I<Q.Count;I++){
   const auto* Mesh=Q.Rig[I].IsValid()?Cast<UProceduralMeshComponent>(Q.Rig[I]->GetRootComponent()):nullptr;
   auto* Scope=Q.Head[I].Get();
   Check(Scope&&Q.Lens[I].IsValid()&&Scope->GetNumSections()>0&&Scope->GetAttachParent()==Mesh&&
    Scope->GetRelativeLocation().Equals(FVector(0,0,73),.01)&&!Scope->IsCollisionEnabled(),TEXT("Moving theodolite mounted on bearing"));
   Check(Mesh&&Mesh->GetNumSections()>0&&Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&Q.Lamp[I].IsValid(),TEXT("Survey model loaded with signal and no collision"));
  }
 }
 Key(.44f,EKeys::Gamepad_DPad_Right);
 Key(.70f,EKeys::Gamepad_LeftShoulder);
 if(At(.91f)){
  Check(F.Chart&&Q.Track&&!Q.Panel&&!F.Foundry.Panel&&!F.TrailHunt.Details&&F.Heal<=0,TEXT("Chart LB tracks without healing"));
  Snap(TEXT("SoundingsMap"));
 }
 Key(1.11f,EKeys::Gamepad_FaceButton_Right);
 if(At(1.31f))Approach(0,214);
 if(At(1.65f)){
  Check(!F.Chart&&Q.LineOfSight&&Q.Next==0,TEXT("Unobstructed approach highlights station"));
  Snap(TEXT("SoundingsSite"));
 }
 const bool Move=T>=1.78f&&T<2.57f&&FVector::Dist2D(F.GetActorLocation(),Q.Site[0])>125;
 PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftY,Move?.59f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 if(At(2.42f)){
  Check(Q.Hold.Nearby==0&&Q.Hold.Elapsed>.1&&Q.Head[0].IsValid()&&FMath::Abs(Q.Bearing[0])>5.,TEXT("Survey sweep turns while the scan grows"));
  Snap(TEXT("SoundingsTurn"));
 }
 if(At(2.45f))Check(FVector::Dist2D(F.GetActorLocation(),OldSite)<165,TEXT("Physical approach through controller axis"));
 if(At(3.27f))Check(P.SurveyMask==1&&!P.SurveyPaid&&Q.Next!=0,TEXT("Scanned once and updated bearing"));
 Key(3.4f,EKeys::Gamepad_DPad_Right);Key(3.62f,EKeys::Gamepad_LeftShoulder);Key(3.86f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(4.02f))Check(Q.Panel&&Q.Confirm&&Q.Pending.Face()==1&&!P.SurveyPaid,TEXT("Single scan preview and no early payment"));
 Key(4.12f,EKeys::Gamepad_FaceButton_Right);
 if(At(4.28f))Check(Q.Panel&&!Q.Confirm&&!P.SurveyPaid,TEXT("Back cancels pending spend"));
 Key(4.36f,EKeys::Gamepad_FaceButton_Right);Key(4.57f,EKeys::Gamepad_FaceButton_Right);
 if(At(4.82f)){Check(!F.Menu&&!F.Chart&&!Q.Panel,TEXT("Map and panel close cleanly"));F.HP=0;}
 if(At(5.1f))Check(F.Dead&&F.Wait>0&&!P.SurveyPaid,TEXT("Death does not spend partial survey"));
 if(At(7.86f)){
  Check(!F.Dead&&P.Wave==Sector&&Q.Count==3&&!Earlier.IsValid()&&Q.Site[0].Equals(OldSite,.01)&&
   P.SurveyMask==1&&Q.Next!=0,TEXT("Retry preserves exact sites and credit, destroys old instruments"));
  Still();Approach(1,120);
 }
 if(At(8.99f)){Check(P.SurveyMask==3,TEXT("Two visits persist"));Approach(2,120);}
 if(At(10.15f))Check(P.SurveyMask==7&&Q.Next<0&&!P.SurveyPaid,TEXT("All three scans complete"));
 Key(10.27f,EKeys::M);Key(10.49f,EKeys::Q);
 if(At(10.69f)){
  Check(F.Chart&&Q.Panel&&Q.Cursor==0&&P.Equipped==0&&P.SurveyOffer(0).Gain()==1,TEXT("Keyboard Q on chart opens capped calibration without cycling guns"));
  Snap(TEXT("SoundingsCalibration"));
  F.Reload=.63f*P.ReloadTime();ReloadFraction=F.Reload/P.ReloadTime();F.Ammo=11;
 }
 Key(10.98f,EKeys::Enter);
 if(At(11.15f))Check(Q.Confirm&&Q.Pending.Face()==3&&Q.Pending.After()==16,TEXT("Partial gain clearly confirmed"));
 Key(11.27f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(11.51f)){
  Check(P.SurveyPaid==1&&P.Roll(0).FirstValue==16&&P.Roll(0).SecondValue==8&&F.Ammo==11&&
    FMath::IsNearlyEqual(F.Reload/P.ReloadTime(),ReloadFraction),TEXT("Single affix paid once, partial magazine and reload fraction retained"));
  Snap(TEXT("SoundingsBanked"));
 }
 Key(11.69f,EKeys::Gamepad_FaceButton_Bottom);
 Key(11.91f,EKeys::Escape);Key(12.14f,EKeys::Escape);
 if(At(12.37f)){
  Check(!F.Menu&&!Q.Panel&&P.SurveyPaid==1&&P.Roll(0).FirstValue==16,TEXT("Receipt consumes repeated accept"));
  F.Sector();Still();
  Check(!Q.Count&&!P.SurveyScan(Sector,1,false),TEXT("Paid sectors cannot be farmed by re-entry"));
 }
 if(At(12.86f)){
  ++P.Wave;P.CacheWave=0;F.Sector();Still();Approach(0,95);Before=P.Alloy;
 }
 if(At(14.2f)){
  Check(P.SurveyLog().Open(P.Wave)&&P.SurveyMask==1,TEXT("Fresh sector offers its own survey"));
  F.Left=0;F.BossPending=false;
 }
 if(At(14.61f)){
  Check(F.Clear&&F.Wait>0&&P.SurveyPaid==4&&P.SurveyWave==Sector+1&&P.Wave==Sector+2&&P.Alloy>=Before+26,TEXT("Unclaimed survey banked with sector victory"));
  Stop(!Gallery||Views==5);
 }
}
#endif
