#include "Field.h"

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Controlled gallery. Stock aim and weapon input, synthetic isolated targets.
// Neither the decoy's lock nor the score cursor is set by the test.
void FluxFireflyTrial(AField& F,float Previous)
{
 struct FSession {int Checks=0,Views=0;bool Finished=false;float Before=0;};
 static FSession S;
 if(S.Finished)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto T=F.Clock;
 auto& CastState=F.Firefly;
 auto End=[&](bool OK){
  S.Finished=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Firefly complete FAIL t=%.2f checks=%d"),T,S.Checks);}
  else {UE_LOG(LogTemp,Display,TEXT("Firefly complete PASS checks=%d views=%d"),S.Checks,S.Views);}
  FPlatformMisc::RequestExit(false);
 };
 if(!PC||!F.P||F.TrialFail||!F.Test||!F.TrialMode||F.Automation||F.Story||F.Proof.Active||F.Practice||
    F.Dead||T>12.f||!FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxFirefly")))
 {End(false);return;}
 auto At=[&](float Time){return Previous<Time&&T>=Time;};
 auto Check=[&](bool Good,const TCHAR* Label){
  ++S.Checks;
  if(!Good){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Firefly FAIL %s at %.3f active=%d age=%.2f diverted=%d stride=%.1f notes=%d hits=%d"),
    Label,T,int(CastState.Active()),CastState.Elapsed,CastState.Diverted,CastState.Stride,CastState.Notes(),CastState.Hits);
  }
 };
 auto Snap=[&](const TCHAR* Label){
  ++S.Views;
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Firefly"))+Label+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Press=[&](float Time){
  if(At(Time)||At(Time+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_DPad_Down,
    At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Arena=[&](int Hero,int Style){
  auto& P=*F.P;
  F.Ready=true;P.Hero=Hero;P.Level=7;P.Shards=9;P.CampaignSeed=F.Seed=757;
  P.HeroRanks.Init(0,Crew::RankSlots);P.HeroChoices.Init(0,Crew::ChoiceSlots);P.HeroPaths.Init(0,Crew::Count);
  P.HeroChoices[Hero*Crew::Rows+2]=Style;
  P.HeroPaths[Hero]=1;
  P.Equipped=0;P.Wave=1;
  F.Sector();F.Spawn=999;
  if(Hero==Crew::Rill)F.AddBot(1);
  if(F.Bots.Num()!=(Hero==Crew::Rill?2:1)){End(false);return;}
  for(int I=0;I<F.Bots.Num();++I)
  {
   auto& B=F.Bots[I];B.Stun=B.Attack=88;
   B.Pos=B.Prev=F.Nav.OnFloor(I?FVector(910,365,0):FVector(990,0,0));
   B.HP=B.Max=25000;F.Anim(B,.016f,0);
  }
 };
 if(At(.10f))Arena(Crew::Rill,2);
 if(S.Finished)return;
 if(T>.18f&&T<2.8f&&F.Bots.Num()!=2){End(false);return;}
 Press(.46f);Press(.76f);
 if(At(1.f)){
  Check(CastState.Active()&&CastState.Stride>350&&CastState.Rig.IsValid(),TEXT("deployment and early double tap"));
  Check(CastState.Kit.Mode==2&&F.HeroCD>20,TEXT("Hearthbound snapshot"));
  Snap(TEXT("Fox"));
 }
 if(At(1.57f)){
  if(F.Bots.Num()!=2){End(false);return;}
  F.Bots[1].Stun=0;F.Bots[1].Attack=0;
 }
 if(At(1.87f)){
  Check(CastState.Diverted==1&&F.Bots[1].Wind>0&&F.Bots[1].Lock.X>600,TEXT("live gunner changed its windup"));
  S.Before=F.Bots[0].HP;Snap(TEXT("Decoy"));
 }
 Press(2.05f);
 if(At(2.25f)){
  Check(!CastState.Active()&&!CastState.Rig&&CastState.Hits>=1&&F.Bots[0].HP<S.Before,TEXT("manual recall damage"));
  Check(CastState.Granted>0&&F.Shield>0&&F.PowerTime==0,TEXT("support returned"));
  Check(F.Paths.Window.Phase==SlipPaths::EPhase::Armed,TEXT("diversion arms Cinder trail through recall"));
  S.Before=F.Bots[0].HP;
  Snap(TEXT("Shelter"));
 }
 Press(2.42f);
 if(At(2.66f)){
  Check(F.Paths.Window.Phase==SlipPaths::EPhase::Off&&F.Bots[0].HP<S.Before&&F.Bots[0].Burn>0,TEXT("Cinder trail hits and ignites a target on return"));
 }
 if(At(2.85f)){
  Arena(Crew::Orris,0);
  if(S.Finished)return;
  Check(!CastState.Active()&&!CastState.Rig&&!CastState.Diverted,TEXT("travel cleanup"));
 }
 if(T>2.95f&&F.Bots.Num()!=1){End(false);return;}
 Press(3.22f);
 if(At(3.58f)){
  Check(CastState.Active()&&CastState.Kit.Hero==Crew::Orris&&CastState.Rig.IsValid(),TEXT("Orris and Peal"));
  Check(!CastState.Window()&&CastState.Notes()==0,TEXT("anticipation"));
  Snap(TEXT("Prepare"));
 }
 if(T>=6.40f&&T<8.52f){
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftTriggerAxis,T<8.22f?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 }
 if(At(7.29f)){
  Check(F.Aim>.88f&&CastState.Active()&&CastState.Rig.IsValid(),TEXT("Peal remains active while aiming"));
  Snap(TEXT("Scoped"));
 }
 if(T>=3.66f&&T<9.5f){
  const float Beat=FMath::Fmod(T-3.22f,1.4f);
  const float Fire=T<8.7f&&Beat>.61f&&Beat<.80f?1.f:0.f;
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightTriggerAxis,Fire,T-Previous,1,FPlatformTime::Cycles64()));
 }
 if(At(3.80f)){
  Check(CastState.Window(),TEXT("visible crit band"));Snap(TEXT("Strike"));
 }
 if(At(4.38f))Check(F.Ammo<F.P->Magazine()&&CastState.Notes()==1,TEXT("one note per volley"));
 if(At(5.67f)){
  Check(F.Paths.Window.Phase==SlipPaths::EPhase::Armed,TEXT("two notes arm Overtone"));
  S.Before=F.Bots[0].HP;
 }
 Press(5.81f);
 if(At(6.1f)){
  Check(F.Paths.Window.Phase==SlipPaths::EPhase::Off&&CastState.Active()&&F.Bots[0].HP<S.Before,TEXT("Overtone preserves Peal"));
  Snap(TEXT("Duet"));
 }
 if(At(9.38f)){
  Check(CastState.Notes()==4&&CastState.Active()&&!CastState.Window(),TEXT("four notes plus delayed-hit grace"));
  S.Before=F.Bots[0].HP;Snap(TEXT("Aim"));
 }
 if(At(9.86f)){
  Check(!CastState.Active()&&CastState.Hits==1&&!CastState.Rig&&F.Bots[0].HP<S.Before,TEXT("visible finale from charged state"));
  Snap(TEXT("Finale"));
 }
 if(At(10.34f))End(S.Checks>=17&&S.Views==9);
}
#endif
