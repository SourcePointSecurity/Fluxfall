#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "SummitPlan.h"
#include "SummitSite.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// A controlled rehearsal of team mechanics. The player is placed at stations
// and boss hits are injected so targeting, deployment, gates and payout can
// be tested independently of recoil, adversary tuning and player damage.
void FluxTandemTrial(AField& F,float Previous)
{
 struct FRehearsal{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Save;
  int Checks=0,Shots=0,Target=-1,Gain=0;
  bool Done=false;
 };
 static FRehearsal R;
 if(Previous<=0||R.Owner.Get()!=&F){R=FRehearsal{};R.Owner=&F;R.Save=F.P.Get();}
 if(R.Done)return;
 const float T=F.Clock;
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 const bool Original=FParse::Param(FCommandLine::Get(),TEXT("ClassicCourt"));
 int32 Z=-1;FParse::Value(FCommandLine::Get(),TEXT("TandemZone="),Z);
 auto Stop=[&](bool OK){
  R.Done=true;
  if(!OK||F.TrialFail){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("TandemTrial complete FAIL time=%.2f zone=%d checks=%d views=%d"),T,Z,R.Checks,R.Shots);
  }else{
   UE_LOG(LogTemp,Display,TEXT("TandemTrial complete PASS zone=%d classic=%d checks=%d views=%d"),Z,int(Original),R.Checks,R.Shots);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.TrialFail||F.Proof.Active||F.Practice||!F.P||F.Story||
   R.Save.Get()!=F.P.Get()||T>39||!TandemRun::Valid(Z)||!FParse::Param(FCommandLine::Get(),TEXT("FluxTandem"))||
   !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){Stop(false);return;}
 auto& P=*F.P;
 auto& S=F.Summit;
 auto& Pair=S.Pair;
 auto& State=Pair.Run;
 auto At=[&](float Time){return Previous<Time&&T>=Time;};
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Time,FKey Action){
  if(At(Time)||At(Time+.08f))PC->InputKey(FInputKeyEventArgs(nullptr,Pad,
   Action,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Name){
  ++R.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("TandemTrial FAIL %s t=%.2f phase=%d links=%d gold=%d step=%d target=%d mode=%d wave=%d"),
    Name,T,State.Phase,State.Links,State.Gold,int(State.Task()),P.PeakGun,P.PeakRisk,P.Wave);
  }else UE_LOG(LogTemp,Display,TEXT("TandemTrial OK %s"),Name);
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Capture)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("capture overlap"));return;}
  const FString Photo=FString::Printf(TEXT("Tandem%s%d%s.png"),Original?TEXT("Ref"):TEXT(""),Z,Name);
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Photo,false,false);
  ++R.Shots;
 };
 auto Stand=[&](FVector Ground,FVector Aim){
  const FVector Spot=Ground+FVector(0,0,98);
  F.SetActorLocation(Spot,false,nullptr,ETeleportType::TeleportPhysics);
  F.GetCharacterMovement()->StopMovementImmediately();
  PC->SetControlRotation((Aim-Spot-FVector(0,0,67)).Rotation());
 };
 const int Sector=13+12*Z;
 if(At(.09f)){
  P.JourneyId=1;P.Wave=Sector;P.Level=86;P.Equipped=0;P.Owned={0,1};
  P.PeakWins.Reset();P.PeakStars.Reset();P.PeakCrest=0;
  F.Ready=true;F.Sector();
 }
 F.Spawn=90;F.Evade=60;
 Key(.34f,EKeys::Gamepad_FaceButton_Left);
 Key(.60f,EKeys::Gamepad_LeftThumbstick);
 Key(.82f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(1.03f)){
  Check(S.Open&&Pair.Review&&!S.Active()&&!P.PeakAt&&!P.Tandem.Sector&&F.Trek.Choosing(F),TEXT("locked team stays unsigned"));
  if(!P.PeakWins.IsValidIndex(Z)){Stop(false);return;}
  Snap(TEXT("Locked"));P.PeakWins[Z]=3;
 }
 Key(1.17f,EKeys::Gamepad_FaceButton_Right);
 Key(1.42f,EKeys::Gamepad_DPad_Up);
 Key(1.66f,EKeys::Gamepad_DPad_Up);
 Key(1.90f,EKeys::Gamepad_LeftThumbstick);
 if(At(2.11f)){
  Check(S.Open&&Pair.Review&&S.Row==Z&&S.Risk==2&&TandemRun::Ready(P,Z,2,S.Pick),TEXT("review after cancelling back to the same activity"));
  R.Target=S.Pick;Snap(TEXT("Board"));
 }
 Key(2.30f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(2.63f)){
  Check(Pair.Active()&&Pair.Ready&&Pair.ReadyCourts()&&S.Active()&&TandemRun::Enlisted(P)&&
    P.PeakGun==R.Target&&P.PeakRisk==2&&F.HasBoss&&F.BossType==33+Z,TEXT("partners started before retry"));
  F.HP=0;
 }
 if(At(2.92f)){
  Check(F.Dead&&!S.Paid&&!TandemRun::Clears(P,Z)&&TandemRun::Enlisted(P),TEXT("death leaves the contract"));
  F.Wait=.04f;
 }
 if(At(3.33f)){
  Check(!F.Dead&&Pair.Active()&&Pair.Ready&&Pair.ReadyCourts()&&P.PeakGun==R.Target&&!State.Links&&
   !TandemRun::Clears(P,Z),TEXT("rebind all components after retry"));
  if(!Pair.Active()||!Pair.Ready){Stop(false);return;}
  Stand(FVector(0,0,0),Pair.Positions[0]);
 }
 if(At(3.7f))Snap(TEXT("Flight"));
 bool Aiming=false;
 for(int I=0;I<3;++I){
  const float Base=3.90f+I*9.f,Elapsed=T-Base;
  if(Elapsed<0||Elapsed>=9.f)continue;
  if(!Pair.Active()){Stop(false);return;}
  const FVector Site=SummitPlan::Seal(Z,State.Goal());
  const FVector Center=SummitPlan::Center(Z);
  if(At(Base+.15f)){
   if(F.Bots.IsEmpty()||!F.Bots[0].Boss()){Stop(false);return;}
   F.Damage(0,1.e7f,true);
   Check(State.Blocked&&State.Links==I&&!F.Bots.IsEmpty()&&F.Bots[0].HP>0,TEXT("unlinked burst cannot skip a stage"));
  }
  if(At(Base+2.94f)){
   const FVector A=SummitPlan::Seal(Z,State.Partner(I%2,I));
   Stand(A+(Center-A).GetSafeNormal2D()*748.,Pair.Positions[I%2]);
  }
  if(At(Base+3.30f)){
   Check(Pair.ReadyCourts()&&State.Phase==I&&
    FVector::Dist(Pair.Positions[0],Pair.Positions[1])>3000.,TEXT("ally paths reach distinct relays"));
   Snap(I==0?TEXT("Finch"):I==1?TEXT("Cradle"):TEXT("Latch"));
  }
  if(At(Base+3.48f))Stand(Pair.Goal(),Z==2?Pair.Positions[State.Lead()]:Center+FVector(0,0,168));
  if(Elapsed>=3.5f&&Elapsed<7.2f){
   if(Z==0&&State.Links==I)Aiming=true;
   if(Z==1&&State.Charged&&State.Links==I&&Elapsed>=4.61f)Stand(Site,Center+FVector(0,0,168));
   if(Z==2&&State.Links==I)PC->SetControlRotation((Pair.Positions[State.Lead()]-F.GetActorLocation()-FVector(0,0,64)).Rotation());
  }
  if(At(Base+4.14f)&&I==0)Snap(TEXT("Link"));
  if(At(Base+7.24f)){
   Check(State.Links==I+1&&State.Gold==I+1&&S.Seals.Count()==I+1,
    TEXT("correct order opens one damage window"));
   const auto* Set=SummitPlan::Find(F.GetWorld());
   if(!Set){Stop(false);return;}
   Stand(Center+FVector(-1780,315,0),Set->Hub+FVector(0,0,890));
  }
  if(At(Base+7.97f))Snap(I==0?TEXT("Court1"):I==1?TEXT("Court2"):TEXT("Court3"));
  if(At(Base+8.50f)){
   if(!F.Bots.Num()){Stop(false);return;}
   F.Damage(0,1.e7f,true);
  }
 }
 PC->InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_LeftTriggerAxis,Aiming?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
 if(At(30.75f)){
  Check(S.Defeated&&!S.Paid&&!F.Clear&&State.Won()&&F.Left>0&&!TandemRun::Clears(P,Z),TEXT("finish all hostiles before any team credit"));
  F.Left=0;
 }
 if(At(31.15f)){
  Check(F.Clear&&S.Paid&&P.Wave==Sector&&P.Owned.Contains(R.Target)&&P.Rarity(R.Target)==11&&!P.PeakAt&&
    !P.Tandem.Sector&&TandemRun::Clears(P,Z)==1&&TandemRun::Best(P,Z)==12&&SummitRules::Wins(P,Z)==4,
    TEXT("perfect Apex guarantees Aurora in one transaction"));
  R.Gain=P.Alloy;S.Finish(F);
  Check(P.Alloy==R.Gain&&TandemRun::Clears(P,Z)==1,TEXT("final pose has no second award"));
  Snap(TEXT("Award"));
 }
 if(At(31.54f))F.Wait=.04f;
 if(At(32.03f)){
  Check(F.Trek.Choosing(F)&&!S.Active()&&!Pair.Active()&&!Pair.Ready&&P.Wave==Sector&&!P.TrekHall,
   TEXT("returns to unsigned route and releases actors"));
  Stop(!Capture||R.Shots==11);
 }
}
#endif
