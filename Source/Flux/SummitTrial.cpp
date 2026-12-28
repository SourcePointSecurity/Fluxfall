#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "SummitPlan.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// -FluxTrial -FluxSummitKit -RenderOffscreen -NoGamepad [-FluxShots]
// The trial supplies only a disposable Expedition profile. Navigation uses
// controller input events and production handlers. The boss's own trial owns
// its attack timing. We resolve its final hit after the route has been tested.
void FluxSummitKit(AField& F,float Previous)
{
 struct FPlayback{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Save;
  int Checks=0,Shots=0,Gun=-1,Elite=0,Claim=0;
  bool Done=false;
 };
 static FPlayback R;
 if(Previous<=0||R.Owner.Get()!=&F){R=FPlayback{};R.Owner=&F;R.Save=F.P.Get();}
 if(R.Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  R.Done=true;
  if(!OK||F.TrialFail){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("SummitKit complete FAIL time=%.2f checks=%d views=%d"),T,R.Checks,R.Shots);
  }else{
   UE_LOG(LogTemp,Display,TEXT("SummitKit complete PASS checks=%d views=%d"),R.Checks,R.Shots);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.TrialFail||F.Proof.Active||F.Practice||!F.P||F.Story||R.Save.Get()!=F.P.Get()||
   T>16||!FParse::Param(FCommandLine::Get(),TEXT("FluxSummitKit"))||
   !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(false);return;}
 auto& P=*F.P;
 auto& S=F.Summit;
 auto At=[&](float Time){return Previous<Time&&T>=Time;};
 auto Key=[&](float Time,FKey Action){
  if(At(Time)||At(Time+.085f))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   Action,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Name){
  ++R.Checks;
  if(OK){UE_LOG(LogTemp,Display,TEXT("SummitKit OK %s"),Name);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("SummitKit FAIL %s time=%.2f wave=%d zone=%d risk=%d seals=%d"),Name,T,P.Wave,P.PeakZone,P.PeakRisk,S.Seals.Mask);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture isolation"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++R.Shots;
 };
 auto Stand=[&](int I){
  const FVector Spot=SummitPlan::Seal(0,I)+FVector(0,0,98);
  F.SetActorLocation(Spot,false,nullptr,ETeleportType::TeleportPhysics);
  F.GetCharacterMovement()->StopMovementImmediately();
  PC->SetControlRotation((SummitPlan::Center(0)-Spot).Rotation());
 };
 if(At(.09f)){
  P.JourneyId=1;P.Wave=1;P.Level=1;P.Equipped=0;P.Owned={0,1};
  P.PeakWins.Reset();P.PeakStars.Reset();P.PeakCrest=0;
  F.Ready=true;F.Sector();
 }
 F.Evade=30;F.Spawn=90;
 Key(.38f,EKeys::Gamepad_FaceButton_Left);
 Key(.63f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(.86f)){
  Check(S.Open&&F.Trek.Choosing(F)&&F.Age==0&&!P.PeakAt&&!P.TrekHall,TEXT("locked preview preserves unsigned keep"));
  Snap(TEXT("PeakPreview"));
 }
 Key(1.02f,EKeys::Gamepad_FaceButton_Right);
 if(At(1.28f)){
  Check(!S.Open&&F.Trek.Choosing(F)&&F.Ready,TEXT("back to junction"));
  P.Wave=13;P.CacheWave=0;P.Level=24;F.Sector();
 }
 Key(1.57f,EKeys::R);
 if(At(1.84f)){
  Check(S.Open&&S.Row==0&&S.Risk==0&&SummitRules::Available(P,0,S.Pick),TEXT("first chapter opens Salt Cathedral"));
  R.Gun=S.Pick;Snap(TEXT("PeakTarget"));
 }
 Key(2.04f,EKeys::Gamepad_RightShoulder);
 Key(2.04f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(2.21f)){
  Check(S.Open&&!P.PeakAt&&S.Pick!=R.Gun,TEXT("target movement beats simultaneous confirm"));
  R.Gun=S.Pick;
 }
 Key(2.32f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(2.59f)){
  Check(!S.Open&&S.Active()&&P.PeakGun==R.Gun&&FSummit::Zone(F)==0&&F.HasBoss&&F.BossType==33&&!F.BossPending&&
   F.Bots.Num()&&F.Bots[0].Boss()&&SummitPlan::Venue(F.GetWorld())==0,TEXT("pinned ticket and boss on dedicated map"));
 }
 if(At(2.73f))F.HP=0;
 if(At(3.f)){
  Check(F.Dead&&!SummitRules::Wins(P,0)&&P.PeakAt==13,TEXT("defeat never pays"));F.Wait=.04f;
 }
 if(At(3.32f))Check(!F.Dead&&S.Active()&&P.PeakGun==R.Gun&&!S.Seals.Mask,TEXT("same target on retry"));
 if(At(3.44f))F.HP=0;
 Key(3.74f,EKeys::Escape);
 if(At(3.96f))Check(F.Trek.Choosing(F)&&!S.Active()&&!P.PeakAt&&P.Wave==13,TEXT("leave during defeat"));
 Key(4.11f,EKeys::R);
 Key(4.42f,EKeys::Enter);
 if(At(4.69f)){
  Check(S.Active()&&S.Order.Zone==0&&P.PeakAt==13,TEXT("keyboard deployment"));
  R.Gun=P.PeakGun;R.Claim=P.LastRewardedBossWave;R.Elite=P.EliteRewardWave;
  Stand(0);
 }
 if(At(4.96f))Check(S.Seals.Site==0&&S.Seals.Time>0&&!S.Seals.Mask,TEXT("seal only partial"));
 Key(5.10f,EKeys::Gamepad_DPad_Right);
 if(At(5.37f)){
  Check(F.Menu&&F.Chart&&!S.Seals.Mask,TEXT("chart and seal indicators"));
  Snap(TEXT("PeakMap"));
 }
 Key(5.63f,EKeys::Gamepad_FaceButton_Right);
 if(At(6.41f)){
  Check(!F.Menu&&S.Seals.Mask==1&&SummitPlan::Read(F.GetWorld(),0)==2,TEXT("resume and bank"));
  Stand(1);
 }
 if(At(7.64f)){
  Check(S.Seals.Mask==3&&SummitPlan::Read(F.GetWorld(),1)==2,TEXT("second seal lit"));
  Stand(2);
 }
 if(At(8.92f)){
  Check(S.Seals.Mask==7&&SummitPlan::Read(F.GetWorld(),2)==2,TEXT("extra Polaris step earned on win"));
  Snap(TEXT("PeakSeals"));
 }


 if(At(9.30f)){
  for(int I=F.Bots.Num()-1;I>=0;--I){
   F.Bots[I].HP=10;
   F.Damage(I,100000.f,true);
  }
 }
 if(At(9.53f)){
  Check(S.Defeated&&!S.Paid&&!F.Clear&&F.Left>0&&!SummitRules::Wins(P,0),TEXT("boss kill alone does not settle"));
  F.Left=0;
 }
 if(At(9.85f)){
  Check(F.Clear&&S.Paid&&P.Wave==13&&!P.PeakAt&&P.Owned.Contains(R.Gun)&&P.Rarity(R.Gun)>=4&&
   SummitRules::Wins(P,0)==1&&SummitRules::Stars(P,0)==2,TEXT("guaranteed weapon and two steps"));
  const int Before=P.Alloy;
  S.Finish(F);
  Check(P.Alloy==Before&&P.EliteRewardWave==R.Elite&&P.LastRewardedBossWave==R.Claim&&
   SummitRules::Wins(P,0)==1&&!P.TrekPaid,TEXT("no second receipt or regular warden credit"));
  Snap(TEXT("PeakPrize"));
 }
 if(At(10.13f))F.Wait=.04f;
 if(At(10.38f))Check(!S.Active()&&F.Trek.Choosing(F)&&P.Wave==13,TEXT("next junction remains playable"));
 Key(10.54f,EKeys::Gamepad_FaceButton_Left);
 Key(10.83f,EKeys::Gamepad_FaceButton_Left);
 Key(11.08f,EKeys::Gamepad_DPad_Up);
 if(At(11.33f))Check(S.Open&&S.Risk==1&&P.PeakCrest==1&&SummitRules::CanEnter(P,S.Row,S.Risk,S.Pick),TEXT("crest and second threat"));
 Key(11.57f,EKeys::Gamepad_FaceButton_Right);
 if(At(11.87f)){
  P.Wave=37;P.CacheWave=0;P.Level=92;
  if(!P.PeakWins.IsValidIndex(2)||!P.PeakStars.IsValidIndex(2)){Stop(false);return;}
  P.PeakWins[2]=3;P.PeakStars[2]=5;
  F.Sector();
 }
 Key(12.08f,EKeys::R);
 Key(12.34f,EKeys::Down);
 if(At(12.65f)){
  Check(S.Open&&S.Row==2&&S.Risk==2&&SummitRules::Offer(P,2,2,S.Pick,0).Floor==9,TEXT("Apex Polaris preview"));
  Snap(TEXT("PeakApex"));
 }
 Key(12.86f,EKeys::Escape);
 Key(13.18f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(13.5f)){
  Check(!S.Open&&!S.Active()&&Driftbound::Signed(P)&&F.Trek.Room==37&&P.PeakCrest==1,TEXT("return to ordinary route"));
  Stop(!Gallery||R.Shots==6);
 }
}
#endif
