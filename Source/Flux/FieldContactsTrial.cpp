#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "FieldContacts.h"
#include "WildsignalRig.h"
#include "IronfoldRig.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "UnrealClient.h"

namespace FluxWeakspot { bool Check(AField&,FHostile&,int); }

// Observe actual AI decisions in the same set of streets. Only the starting
// position, contact type and resilience are fixtures. A regular gun is used
// for the critical interrupt. Cleanup deliberately goes through Damage too.
void FluxSpeciesTrial(AField& F,float Before)
{
 using namespace FluxLife;
 struct FRun {
  int Kind=1,Checks=0,Frame=0,Turns=0,Views=0,Landed=0,Attacks=0,Swings=0;
  int Critical=0,Knockouts=0,Shots=0,PreviousPattern=0,Attempts=0,Hits=0;
  int Binds=0,Launched=0,Folds=0,Opening=0,Closing=0;
  float Close=0,High=0,Low=9999,Health=0,Last=0,Clock=0,Kick=0;
  float PreviousFold=0,PeakFold=0;
  FVector LastWing=FVector::ZeroVector,Stand=FVector::ZeroVector;
  float Sidestep=0;
  bool Ready=false,Done=false,Reload=false,Lead=false,Middle=false,Wind=false,Firing=false;
  bool Marked=false,FrameCheck=false,Found=false,Split=false,Used=false;
 };
 static FRun R;
 if(Before<=0)R={};
 if(R.Done)return;
 const auto Args=FCommandLine::Get();
 const bool Film=FReel::Filming();
 const bool Shots=FParse::Param(Args,TEXT("FluxShots"))&&!Film;
 const bool Quiet=FParse::Param(Args,TEXT("FluxQuietContacts"));
 auto& P=*F.P;
 auto& G=F.EnemyMotion;
 auto End=[&](bool OK,const TCHAR* Why){
  R.Done=true;F.TrialFail|=!OK;
  if(!OK){
   const auto* B=F.Bots.Num()?&F.Bots[0]:nullptr;
   UE_LOG(LogTemp,Error,TEXT("Species FAIL %s type=%d count=%d pattern=%d elapsed=%.2f distance=%.1f hp=%.1f wind=%.3f fold=%.3f shots=%d crit=%d stun=%.3f move=%d slot=%d"),
    Why,R.Kind,F.Bots.Num(),B?B->Pattern:-1,R.Clock,B?FVector::Dist2D(B->Pos,F.GetActorLocation()):0.,B?B->HP:0.f,
    B?B->Wind:0.f,B?B->Maneuver.Fold:0.f,R.Shots,R.Critical,B?B->Stun:0.f,B?int(B->Maneuver.Move):0,B?B->Type:0);
  }
  UE_LOG(LogTemp,Display,TEXT("Species complete %s kinds=%d attacks=%d interrupts=%d deaths=%d flights=%d unfolds=%d folds=%d bounds=%d darts=%d marks=%d hits=%d checks=%d views=%d shots=%d quiet=%d"),
   OK?TEXT("PASS"):TEXT("FAIL"),R.Binds,R.Attacks,R.Critical,R.Knockouts,R.Launched,R.Opening,R.Closing,G.Bounds,G.Darts,G.Bombs,R.Hits,R.Checks,R.Views,R.Shots,int(Quiet));
  FPlatformMisc::RequestExit(false);
 };
 auto Test=[&](bool Yes,const TCHAR* Msg){++R.Checks;if(!Yes)End(false,Msg);return Yes;};
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!Test(F.Test&&F.TrialMode&&PC&&F.Eye&&!F.Automation&&!F.Dead&&!F.TrialFail&&!F.Practice&&!F.SaveFail&&!P.SaveRevision()&&
    FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("FluxSiege"))&&F.Clock<114.f,TEXT("isolated trial")))return;
 F.Ready=true;F.Menu=false;F.Wait=.45f;
 if(F.Clock<.29f)return;
 if(Shots&&FScreenshotRequest::IsScreenshotRequested())return;
 if(!R.Ready){
  R.Ready=true;P.Wave=3;F.Seed=P.CampaignSeed=757;F.Sector();F.Wait=.45f;
  for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
  F.Opening.Active=false;F.Left=100;F.Spawn=999;F.HasBoss=F.BossPending=false;F.Anomaly=0;
  F.Shield=F.Evade=F.ToastTime=F.Bind=F.Fire=F.Reload=F.Swap=0;F.HP=P.MaxHP();F.SinceHit=6;
  F.GetCharacterMovement()->StopMovementImmediately();F.GetCharacterMovement()->DisableMovement();
  F.Tune[6]=Quiet?0.f:1.f;F.Aim=1;
  F.Eye->SetFieldOfView(74);R.Stand=F.GetActorLocation();
  if(!Test(G.Active&&P.Equipped==0,TEXT("setup")))return;
 }
 const float Dt=FMath::Clamp(F.Clock-Before,.001f,.05f);
 auto View=[&](const TCHAR* Id){
  ++R.Views;
  if(Shots)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
     FString::Printf(TEXT("Species_%02d_%s.png"),R.Kind,Id),false,false);
 };
 if(R.Reload){
  R.Close-=Dt;
  if(R.Close<=0){
   ++R.Kind;R.Clock=0;R.Frame=0;R.PreviousPattern=R.Attempts=0;
   R.Lead=R.Middle=R.Wind=R.Firing=R.Reload=R.Marked=R.Found=R.Split=R.Used=false;
   R.High=R.PreviousFold=R.PeakFold=R.Last=0;R.Low=9999;R.Kick=0;
  }
  return;
 }
 if(R.Kind>5){
  if(!Test(R.Binds==5&&R.Knockouts==5&&R.Critical==5&&R.Attacks==10&&R.Launched==2&&R.Opening>=2&&R.Closing>=2&&
    G.Bounds>=2&&G.Darts>=5&&G.Bombs>=3&&R.Hits>0,TEXT("coverage")))return;
  End(true,TEXT("verified"));return;
 }
 const auto K=static_cast<EKind>(R.Kind);
 if(R.Frame==0){
  if(!Test(F.Bots.IsEmpty(),TEXT("empty lane")))return;
  F.Squad.Reset();F.Packs.Reset();F.Orders.Reset(F);
  if(Film){R.Sidestep=0;F.SetActorLocation(R.Stand);}
  F.SinceHit=5;F.HP=P.MaxHP();F.Ammo=P.Magazine();F.Kick=F.Fire=0;
  G.Pending=R.Kind;
  F.AddBot(1);
  if(!Test(G.Pending==0&&F.Bots.Num()==1&&F.Bots[0].Maneuver.Kind==K,TEXT("live bind")))return;
  ++R.Binds;
  auto& B=F.Bots[0];auto& U=B.Maneuver;
  if(!Test(U.Enabled&&B.Flying()==Winged(K)&&bool(B.Walker)==Machine(K)&&bool(B.Wildlife)!=Machine(K),TEXT("classification")))return;
  const double Range=R.Kind==1?817.:R.Kind==2?810.:R.Kind==3?1090.:R.Kind==4?1030.:935.;
  B.Prev=B.Pos=F.Nav.OnFloor(F.GetActorLocation()+FVector(Range,-84,0));
  B.Turn=(F.GetActorLocation()-B.Pos).Rotation().Yaw;
  B.Scale=R.Kind==1?1.12f:R.Kind==3?.98f:1.08f;
  B.Actor->SetActorScale3D(FVector(B.Scale));
  B.HP=B.Max=100000.f;B.Attack=Machine(K)?1.91f:1.27f;
  U.Elapsed=0;U.Grace=0;U.Rear=false;
  FluxLife::Flight(F,B,0,0);
  if(FParse::Param(Args,TEXT("FluxWeakspot"))){
   if(!FluxWeakspot::Check(F,B,R.Kind)){R.Done=true;return;}
   if(IsValid(B.Actor))B.Actor->Destroy();
   F.Bots.Reset();
   if(++R.Kind>5)R.Done=true;
   return;
  }
  R.LastWing=B.Wildlife?Wildsignal::Wing(B,false):B.At(70);
  R.Health=B.HP;
 }
 R.Clock+=Dt;++R.Frame;R.Kick-=Dt;
 F.Age+=Dt;F.SinceHit+=Dt;
 if(F.HP<P.MaxHP())++R.Hits;
 F.HP=P.MaxHP();
 // The enclosing trial holds the sector update. Release its protection
 // during enemy contact so lunges can actually damage the player.
 F.Wait=0;
 F.UpdateEnemies(Dt);
 F.Wait=.45f;
 if(!Test(R.Clock<19&&F.Bots.Num()==1,TEXT("readiness and attack timing")))return;
 auto& B=F.Bots[0];const auto& U=B.Maneuver;
 if(!Test(B.Actor&&B.Maneuver.Kind==K&&B.Actor->GetActorLocation().Equals(B.At(85),.5)&&
    F.Nav.Walkable(B.Pos)&&!B.Actor->GetActorTransform().ContainsNaN(),TEXT("model owns world origin")))return;
 if(!Test(!B.Wildlife||Wildsignal::Inspect(B),TEXT("rig sockets")))return;
 const auto Focus=FluxLife::Lens(B);const auto Socket=FluxLife::Muzzle(B);
 if(!Test(!Focus.ContainsNaN()&&!Socket.ContainsNaN()&&(Socket-Focus).Size()<B.Scale*194&&
  FVector::Dist2D(Focus,B.Pos)<=B.Scale*179&&Focus.Z>B.Pos.Z,TEXT("live sights")))return;
 if(!Test(Wildhunt::Aim(B).Equals(Focus,.1)&&Wildhunt::Muzzle(B).Equals(Socket,.1)&&
           Wildhunt::Body(B).Equals(FluxLife::Body(B),.1)&&Wildhunt::SampleCount(B)==FluxLife::Samples(B),TEXT("projectile sockets")))return;
 for(int I=0;I<Wildhunt::SampleCount(B);++I){
  const auto S=Wildhunt::Sample(B,I);
  if(!Test(S.Radius>0&&S.Radius<85&&S.Critical==(I==3)&&!S.Center.ContainsNaN()&&(I!=3||S.Center.Equals(Focus,.1)),TEXT("hit samples")))return;
 }
 // A player strafes the committed lunge in the close-up. Track the
 // attacker during the step so neither the rig nor the camera intersects.
 if(Film&&(R.Kind==2||R.Kind==5)&&R.Clock<5.3f&&
    (R.Sidestep>0||U.Busy()||(B.Wind>0&&B.Wind<B.WindMax*.43f))){
  R.Sidestep=FMath::Min(.62f,R.Sidestep+Dt);
  const auto Stop=R.Stand+FVector(-106,354,0)*FMath::SmoothStep(0.f,.62f,R.Sidestep);
  const auto Ground=F.Nav.OnFloor(Stop);
  if(F.Nav.Walkable(Ground))F.SetActorLocation(Ground+(R.Stand-F.Nav.OnFloor(R.Stand)),true);
 }
 const auto Aim=F.Eye->GetComponentLocation();
 const auto Center=FMath::Lerp(FluxLife::Body(B),Focus,.46);
 PC->SetControlRotation((Center-Aim).Rotation());
 if(B.Wildlife&&Winged(K)){
  R.Low=FMath::Min(R.Low,B.Lift);R.High=FMath::Max(R.High,B.Lift);
  if(!R.Found&&R.High-R.Low>35){
   ++R.Launched;R.Found=true;
  }
 }
 if(Machine(K)){
  if(!Test(U.Fold>=0&&U.Fold<=1&&FMath::Abs(U.Fold-R.PreviousFold)<=Dt*1.27f+.01f,TEXT("continuous deployment")))return;
  if(!R.Used&&U.Fold>=.97f){R.Used=true;++R.Opening;}
  if(R.Used&&!R.Found&&U.Fold<.49f){R.Found=true;++R.Closing;}
  R.PeakFold=FMath::Max(R.PeakFold,U.Fold);R.PreviousFold=U.Fold;
 }
 if(!R.Lead&&R.Clock>.24f){R.Lead=true;View(TEXT("Travel"));}
 else if(Machine(K)&&!R.Split&&U.Fold>.47f&&U.Fold<.91f){R.Split=true;View(TEXT("Split"));}
 else if(!R.Wind&&B.Wind>0&&B.Wind<B.WindMax*.37f){R.Wind=true;View(TEXT("Tell"));}
 else if(!R.Firing&&((U.Busy()&&U.Run>U.Timer*.4f)||U.Shot>.87f)){R.Firing=true;View(TEXT("Fire"));}
 if(Film){
  // One unbroken view of travel, warning and first attack. The gold cue
  // jumps to the actual release rather than the start of the windup.
  const float Fov=FMath::Clamp(float(FVector::Dist(Aim,Center))*.052f+(Machine(K)?4.f:-7.f),43.f,85.f)+
    13.f*FMath::SmoothStep(0.f,.42f,R.Sidestep);
  F.Eye->SetFieldOfView(FMath::FInterpTo(F.Eye->FieldOfView,Fov,Dt,6.5f));
  FReel::Capture(F,FReel::Foe(R.Kind-1),R.Clock-.19f,88,18,B.Pattern>=1);
 }
 if(B.Pattern!=R.PreviousPattern){
  if(!Test(B.Pattern==R.PreviousPattern+1&&B.Pattern<=2,TEXT("two attacks then counter")))return;
  ++R.Attacks;R.PreviousPattern=B.Pattern;
 }
 if(B.Pattern==2&&B.Wind>0&&R.Kick<=0&&R.Attempts<5){
  // Use the actual sight direction, pellet spread and target selector.
  PC->SetControlRotation((Focus-Aim).Rotation());
  F.Aim=1;F.Fire=0;F.Kick=0;F.Shoot();
  ++R.Shots;++R.Attempts;R.Kick=.112f;
  if(B.Stun>0&&B.Wind<=0&&B.HP<R.Health){
   ++R.Critical;R.Marked=true;R.Last=R.Clock;View(TEXT("Counter"));
  }
 }
 if(R.Marked&&R.Clock-R.Last>.28f){
  if(!Test(R.Lead&&R.Wind&&R.Firing&&(!Winged(K)||R.Found)&&(!Machine(K)||(R.Found&&R.Split&&R.Used)),TEXT("travel attack and recovery views")))return;
  F.Damage(0,B.Max*4,true);
  if(!Test(F.Bots.IsEmpty()&&F.Wrecks.Num()>0,TEXT("scatter and cleanup")))return;
  ++R.Knockouts;R.Reload=true;R.Close=.74f;View(TEXT("Break"));
 }
}
#endif
