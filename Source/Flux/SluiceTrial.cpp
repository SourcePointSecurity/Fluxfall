#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Cistern.h"
#include "PolarGallery.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void FluxSluiceTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Done;
 static int Views;
 static TWeakObjectPtr<AActor> Earlier;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Done=false;Views=0;Earlier.Reset();}
 if(Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Done=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Sluice complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("Sluice complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>20.f||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxSluice"))||
    (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& P=*F.P;auto& Q=F.Sluice;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("Sluice OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Sluice FAILED %s t=%.2f sector=%d dead=%d chart=%d layer=%d pin=%d near=%d turn=%.2f paid=%d"),
     Label,T,P.Wave,int(F.Dead),int(F.Chart),Q.Layer,Q.Pin,Q.Near,Q.Turn.Progress,P.SluiceState);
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
  F.Bots.Reset();F.Squad.Reset();F.HP=P.MaxHP();F.Evade=60;F.Swap=0;F.SinceHit=3;F.Menu=F.Chart=false;
 };
 auto Place=[&](int I){
  if(!Q.Rig[I].IsValid()){Check(false,TEXT("Valve exists"));return;}
  const auto Pos=Q.Stand[I]+FVector(0,0,98);
  F.GetCharacterMovement()->StopMovementImmediately();
  F.SetActorLocation(Pos,false,nullptr,ETeleportType::TeleportPhysics);
  PC->SetControlRotation((Q.Target[I]-Pos-FVector(0,0,68)).Rotation());
  F.ToastTime=0;
 };
 auto Launch=[&](int Layout){
  P.CacheWave=0;P.Wave=PolarGallery::Sector(F.Seed,Layout);F.Sector();Still();
  Check(Q.District==Layout-128&&Q.Wave==P.Wave,TEXT("Cistern selected by campaign deck"));
  for(int I=0;I<3;++I){
   const auto* Part=Q.Wheel[I].Get();
   Check(Q.Rig[I].IsValid()&&Q.Lamp[I].IsValid()&&Part&&Part->GetNumSections()>0&&
     !Part->IsCollisionEnabled()&&Part->GetRelativeLocation().Equals(FVector(22,0,106),.05),
     TEXT("Three loaded wheels, local pivots and lamp masks"));
  }
 };
 auto Axis=[&](FKey K,bool On){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,On?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 };
 const bool LT=(T>1.78f&&T<3.33f)||(T>3.53f&&T<4.95f)||(T>6.92f&&T<8.37f)||
  (T>8.61f&&T<10.07f)||(T>10.43f&&T<11.85f)||(T>14.f&&T<15.38f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,LT);
 Axis(EKeys::Gamepad_RightTriggerAxis,T>7.25f&&T<7.39f);
 if(At(.14f)){
  // On the 350-card deck these are ordinary visits in order (114, 231, 311).
  // A Summit now occupies seed 757's first inlet, so the next turn would rewind.
  F.Ready=true;P.CampaignSeed=F.Seed=758;P.Level=110;P.Equip(0);P.EquipSpell(0,5);
  P.GunXP[0]=0;P.Alloy=0;
  Launch(128);Earlier=Q.Rig[0];
 }
 Key(.35f,EKeys::Gamepad_DPad_Right);Key(.54f,EKeys::Gamepad_DPad_Up);
 if(At(.71f)){
  Check(F.Chart&&!Q.Layer&&Q.Pin==0&&F.Guideway.Goal==FBreadcrumbs::EGoal::Valve&&F.Guideway.Path.Legs.Num()>1,
    TEXT("Default lower and inlet route"));
  Snap(TEXT("SluiceLower"));
 }
 Key(.86f,EKeys::Gamepad_RightThumbstick);Key(1.07f,EKeys::N);
 if(At(1.25f)){
  Check(F.Chart&&Q.Layer==Canal::Upper&&!F.HeroPage&&!Q.Selected(F,Q.Stand[0])&&Q.Selected(F,Q.Stand[2]),
    TEXT("Pad plus keyboard upstairs without entering Crew"));
  Snap(TEXT("SluiceUpper"));
 }
 Key(1.38f,EKeys::M);
 if(At(1.53f))Place(0);
 Key(2.17f,EKeys::M);Key(2.53f,EKeys::Gamepad_FaceButton_Right);
 if(At(3.2f))Check(!F.Menu&&Q.Near==0&&!Q.Turn.Armed&&!Q.Turn.Progress&&!P.SluiceState,
   TEXT("Map interrupts and held aim cannot resume"));
 if(At(4.18f)){
  Check(Q.Turn.Progress>.32&&Q.Turn.Progress<1.1,TEXT("Deliberate hold after release"));
  Snap(TEXT("SluiceIntake"));
 }
 if(At(5.05f)){
  Check(P.SluiceWave==P.Wave&&P.SluiceState==1&&!P.ValveOffer(0).Valid(),TEXT("Turn inlet once"));
  F.Sector();Still();
  Check(!Earlier.IsValid()&&P.SluiceState==1&&Q.District==0,TEXT("New actors on retry, progress kept"));
 }
 Key(5.25f,EKeys::M);Key(5.43f,EKeys::U);Key(5.61f,EKeys::Gamepad_DPad_Up);
 if(At(5.81f)){
  Check(Q.Pin==2&&F.Guideway.Goal==FBreadcrumbs::EGoal::Valve&&F.Guideway.Path.Legs.Num()>1&&
    F.Guideway.Destination.Z>500,TEXT("Stack-aware upper route"));
  Snap(TEXT("SluiceAscent"));
 }
 Key(6.f,EKeys::M);
 if(At(6.19f))Place(1);
 if(At(6.60f)){
  Check(Q.Near==1&&Q.Offer.Gain==180&&Q.Offer.Alloy==12,TEXT("Weapon preview"));
  Snap(TEXT("SluiceGilded"));
 }
 if(At(8.17f)){
  Check(P.SluiceState==1&&!P.GunXP[0]&&!Q.Turn.Progress&&!Q.Turn.Armed,TEXT("Fire blocks payment until neutral"));
 }
 if(At(8.46f)){F.Reload=0;F.Fire=0;F.SinceHit=3;Place(1);}
 if(At(9.02f)){P.Equip(1);F.Equip();}
 if(At(10.f))Check(P.SluiceState==1&&!P.GunXP[0]&&!P.GunXP[1],TEXT("Held swap invalidates quote"));
 if(At(10.18f)){P.Equip(0);F.Equip();F.Swap=0;F.Reload=0;Place(1);}
 if(At(11.91f)){
  Check(P.GunXP[0]==180&&P.Alloy==12&&P.SluiceState==2&&!P.ValveOffer(2).Valid(),TEXT("Lower reward seals both"));
  F.Sector();Still();Check(P.SluiceState==2&&!P.ValveOffer(0).Valid(),TEXT("No retry farm"));
 }
 if(At(12.22f)){
  int Card=133;for(;Card<138;++Card)if(PolarGallery::Sector(F.Seed,Card)>P.Wave)break;
  if(Card>=138){Stop(false);return;}
  Launch(Card);Place(0);
 }
 if(At(12.49f)||At(13.78f))
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::RightMouseButton,At(12.49f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 if(At(13.85f)){
  Check(P.SluiceState==Canal::Primed,TEXT("Mouse valve hold"));
  Place(2);
 }
 if(At(14.62f)){
  Check(Q.Near==2&&Q.Offer.Id==5&&Q.Offer.Gain==80&&Q.Offer.Pages==4,TEXT("Moon Gate preview on upper floor"));
  Snap(TEXT("SluicePearl"));
 }
 if(At(15.55f)){
  Check(P.SluiceState==3&&P.TomeGrade(5)==3&&P.TomeRank(5)==4&&P.CatalystOwned(5,4)&&
    P.SpellMK(5)==2&&!P.ValveOffer(1).Valid(),TEXT("One legendary spell upgrade and no second choice"));
 }
 Key(15.69f,EKeys::M);
 if(At(15.92f)){
  Check(F.Chart&&Q.Layer==Canal::Auto&&!Q.Ground(F)&&Q.Selected(F,Q.Stand[2])&&!Q.Selected(F,Q.Stand[1]),
   TEXT("Auto follows deck height and filters the cellar"));
  Snap(TEXT("SluiceClock"));
 }
 Key(16.13f,EKeys::M);
 if(At(16.38f)){
  P.CacheWave=0;P.Wave=PolarGallery::Sector(F.Seed,100);F.Sector();Still();
  Check(Q.District<0&&!Q.Rig[0].IsValid()&&Q.Ground(F)&&!FluxCistern(F.GetWorld()),TEXT("Old districts restore one map"));
  Stop(!F.TrialFail&&(!Gallery||Views==7));
 }
}
#endif
