#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Campaign.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// Controller selection, a complete scored keep and a voluntary step down.
// Small injected contacts isolate each scoring rule from enemy AI damage.
// The ordinary district clear, time, transition, save and reward paths run.
void FluxVigilTrial(AField& F,float Previous)
{
 struct FLog{
  TWeakObjectPtr<AField> Actor;
  TWeakObjectPtr<UFluxSave> Profile;
  int Checks=0,Views=0,Roles=0,XP=0;
  bool Done=false;
 };
 static FLog R;
 if(Previous<=0||R.Actor.Get()!=&F){R=FLog{};R.Actor=&F;R.Profile=F.P.Get();}
 if(R.Done)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool Ok){
  R.Done=true;
  if(!Ok||F.TrialFail){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Vigil complete FAIL t=%.2f checks=%d views=%d"),T,R.Checks,R.Views);
  }else{
   UE_LOG(LogTemp,Display,TEXT("Vigil complete PASS checks=%d views=%d roles=%d"),R.Checks,R.Views,R.Roles);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Proof.Active||F.Practice||F.TrialFail||F.Story||!F.P||
   R.Profile.Get()!=F.P.Get()||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||T>19.f){
  Stop(false);return;
 }
 auto& P=*F.P;
 auto& V=F.Vigil;
 auto& Run=P.VigilRecord;
 auto At=[&](float S){return Previous<S&&T>=S;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.071f))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool Ok,const TCHAR* Reason){
  ++R.Checks;
  if(!Ok){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Vigil FAIL %s t=%.2f room=%d hall=%d threat=%d score=%d signed=%d"),
    Reason,T,P.Wave,Run.Hall,Run.Threat,V.Points,P.TrekLane);
  }else{
   UE_LOG(LogTemp,Display,TEXT("Vigil OK %s"),Reason);
  }
  return Ok;
 };
 auto Snap=[&](FString Name){
  if(!Gallery)return;
  if(!Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("capture separation")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
  ++R.Views;
 };
 auto Clear=[&](){
  F.Left=0;
  for(int I=0;I<42&&F.Bots.Num();++I)F.Damage(0,1000000.f,true);
 };
 if(At(.09f)){
  P.JourneyId=1;P.Wave=1;P.CacheWave=0;P.Level=15;P.Owned={0,1};P.Equipped=0;
  P.CampaignSeed=F.Seed=757;Run=FVigilRecord{};
  F.Ready=true;F.Sector();
 }
 F.Evade=26;F.Spawn=99;
 if(At(.30f)){
  Check(F.Trek.Choosing(F)&&!V.Active&&!V.Open,TEXT("ordinary junction"));
  Snap(TEXT("VigilJunction"));
 }
 Key(.47f,EKeys::Gamepad_LeftThumbstick);
 Key(.68f,EKeys::Gamepad_DPad_Left);
 Key(.87f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(1.08f)){
  Check(V.Open&&V.Threat==2&&!P.TrekLane&&!Run.Hall,TEXT("first keep cannot select Overcurrent"));
  Snap(TEXT("VigilLocked"));
 }
 Key(1.23f,EKeys::Gamepad_DPad_Left);
 Key(1.41f,EKeys::Gamepad_DPad_Down);
 if(At(1.61f)){
  Check(V.Open&&V.Threat==1&&V.Aid==1,TEXT("Watch and shield recovery"));
  Snap(TEXT("VigilOffer"));
 }
 Key(1.77f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(2.01f)){
  Check(!V.Open&&!V.Active&&V.SelectedTier()==1&&!P.TrekLane&&!Run.Hall&&!P.CrestThrough,TEXT("scored preview before signing"));
  Snap(TEXT("VigilSelected"));
 }
 Key(2.14f,EKeys::Gamepad_DPad_Right);
 Key(2.32f,EKeys::Gamepad_FaceButton_Bottom);
 for(int Room=0;Room<4;++Room){
  const float S=2.56f+Room*2.75f;
  if(At(S)){
   if(!Check(V.Active&&!F.Dead&&!F.Clear&&V.Step==Room&&V.Threat==1&&V.Aid==1&&P.Wave==Room+1&&P.TrekLane==2&&
    P.TrekGun==0&&V.Points==Room*200&&F.Bots.Num()==1,TEXT("keep checkpoint with exact banked score")))return;
   auto& B=F.Bots[0];
   if(Room==3){
    Check(!V.Captain&&B.Boss()&&P.TrekSeals==7,TEXT("warden awaits all three seals"));
   }else{
    if(!Check(V.Captain&&ZenithRun::Valid(B.Captain)&&B.Captain==V.Role&&B.Type==ZenithRun::Type(V.Role)&&
       B.Harness.IsValid()&&!V.Plate.Cracked,TEXT("new captain mounted")))return;
    R.Roles|=1<<B.Captain;
    B.Stun=5;
    B.Pos=F.Nav.OnFloor(F.GetActorLocation()+FVector(724,0,0));
    B.Prev=B.Pos;B.Turn=180.f;F.Anim(B,1.f/60.f,0);
    PC->SetControlRotation((B.At(100)-F.GetActorLocation()-FVector(0,0,59)).Rotation());
   }
  }
  if(At(S+.24f)&&Room<3){
   Snap(FString::Printf(TEXT("VigilCaptain%d"),V.Role));
   if(V.Role==2)F.Trek.Spell(F);
   else F.Damage(0,1.f,V.Role==1);
  }
  if(At(S+.45f)&&Room<3){
   Check(V.Interrupted&&V.Plate.Cracked&&V.Plate.Remain>0,TEXT("guard disabled and exposure active"));
   if(Room==0)Snap(TEXT("VigilExposed"));
  }
  for(int J=0;J<4;++J)if(At(S+.62f+.16f*J)){
   if(!F.Bots.Num()){Stop(false);return;}
   const int Rule=F.Trek.Objective(P);
   if(Rule==Driftbound::Arcana)F.Trek.Spell(F);
   else{
    auto& B=F.Bots[0];
    const auto Hold=B.Pos;
    B.Pos=F.GetActorLocation()+FVector(Rule==Driftbound::Distance?1800:680,0,0);
    float Amount=1.f;
    F.Trek.Contact(F,B,Amount,true);
    B.Pos=Hold;
   }
  }
  if(At(S+1.31f)){
   Check(V.Interrupted&&(Room==3?F.Trek.Progress.OpenUntil>F.Age:
     F.Trek.Progress.Score>=Driftbound::Need(F.Trek.Objective(P))),TEXT("counter and normal contract goals"));
   R.XP=P.GunXP[0];
   Clear();
  }
  if(At(S+1.63f)&&Room<3){
   Check(!F.BossPending&&F.Bots.Num()>0,TEXT("district still rolls its own champion"));
   Clear();
  }
  if(At(S+1.91f)){
   Check(F.Clear&&P.Wave==Room+2&&V.Points==(Room+1)*200,TEXT("one room scored"));
   const int Before=P.Alloy;
   V.Finish(F,0);
   Check(Before==P.Alloy,TEXT("no second payment"));
   if(Room<3)Check(Run.Cleared==((1<<(Room+1))-1)&&Run.Counters==Run.Cleared,TEXT("all scores persist together"));
   else{
    Check(Run.Wins==1&&Run.Best==800&&!Run.Hall&&R.Roles==7&&P.TrekPaid==1&&
     P.GunXP[0]>=R.XP+500+ZenithRun::XP(800),TEXT("chosen weapon keeps both payments"));
    Snap(TEXT("VigilAward"));
   }
  }
  if(At(S+2.21f))F.Wait=.04f;
 }
 Key(13.81f,EKeys::C);
 Key(14.00f,EKeys::Left);
 if(At(14.22f)){
  Check(V.Open&&V.Threat==2&&Run.Wins==1,TEXT("one win unlocks Overcurrent early"));
  Snap(TEXT("VigilRecord"));
 }
 Key(14.38f,EKeys::Enter);
 Key(14.64f,EKeys::Enter);
 if(At(14.95f)){
  Check(V.Active&&V.Threat==2&&Run.Aid==0&&P.TrekHall==2,TEXT("keyboard route"));
  F.HP=0;
 }
 if(At(15.19f))Check(F.Dead&&Run.Lost==1&&Run.Wins==1,TEXT("fall never duplicates an award"));
 Key(15.32f,EKeys::Gamepad_LeftThumbstick);
 if(At(15.61f)){
  Check(!V.Active&&!F.Dead&&!Run.Hall&&Run.Wins==1&&P.TrekHall==2&&P.Wave==5&&P.TrekLane==1,
    TEXT("step down at same signed checkpoint"));
  Stop(!F.TrialFail);return;
 }
 if(F.TrialFail)Stop(false);
}
#endif
