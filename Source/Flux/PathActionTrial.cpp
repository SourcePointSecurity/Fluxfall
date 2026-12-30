#include "PathActions.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "OperatorFollow.h"
#include "PathTree.h"
#include "FluxWeakspot.h"
#include "Hero.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace PathActionQA
{
using namespace SlipPaths;
struct FRun
{
 int Checks=0,Views=0,Casts=0,Stops=0,Hits=0,Hero=0,Menus=0,Retry=0,Redirects=0;
 bool Done=false,Stage=false;
 FVector Start=FVector::ZeroVector,Along=FVector::ForwardVector,Side=FVector::RightVector;
 void End(AField& F,bool Success){
  Done=true;
  F.TrialFail|=!Success;
  UE_LOG(LogTemp,Display,TEXT("PathActions complete %s heroes=%d stopped=%d hits=%d redirects=%d retry=%d views=%d menu=%d checks=%d"),
    F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Casts,Stops,Hits,Redirects,Retry,Views,Menus,Checks);
  FPlatformMisc::RequestExit(false);
 }
 bool Expect(AField& F,bool OK,const TCHAR* Msg){
  ++Checks;
  if(!OK&&!Done){
   UE_LOG(LogTemp,Error,TEXT("PathActions FAIL %s hero=%d clock=%.3f node=%d pick=%d phase=%d name=%s contacts=%d blocks=%d bolts=%d shell=%d live=%d"),
    Msg,Hero,F.Clock,F.Paths.Node,F.P?FOperatorPaths::Read(*F.P,F.P->Hero):0,int(F.Paths.Window.Phase),*F.Paths.Result,
    F.Paths.Action.Hits,F.Paths.Action.Blocks,F.Bolts.Num(),int(F.Paths.HadShell),F.Bots.Num());
   End(F,false);
  }
  return OK;
 }
 void View(AField& F,const TCHAR* Name){
  ++Views;
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("PathActions_"))+Name+TEXT(".png")),false,false);
 }
 void ClearShots(AField& F){
  for(auto& V:F.Bolts)F.Recycle(V.Orb);
  F.Bolts.Reset();
 }
 void Place(AField& F){
  const auto Center=Start+Along*759.;
  static constexpr double X[]={0.,60.,-68.,164.};
  static constexpr double Y[]={0.,151.,-150.,223.};
  for(int J=0;J<F.Bots.Num();++J){
   auto& B=F.Bots[J];
   B.Pos=B.Prev=F.Nav.OnFloor(Center+Along*X[J]+Side*Y[J]);
   B.HP=B.Max=120000;B.Scale=1;B.Lift=0;
   B.StitchProtected=B.Cloaked=false;B.Variant=0;
   B.Stun=B.Burn=B.Marked=B.PushCD=B.Wind=B.Dash=0;
   B.Actor->SetActorLocation(B.At(85));B.Actor->SetActorHiddenInGame(false);
  }
 }
 bool Lane(AField& F){
  for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
  F.Bots.Reset();F.Squad.Reset();F.Opening.Active=false;
  F.Left=100;F.Spawn=999;F.HasBoss=F.BossPending=false;
  ClearShots(F);
  Start=F.GetActorLocation();
  auto Open=[&](){
   for(int K=1;K<=10;++K)for(double Y:{0.,-204.,247.}){
    const auto P=Start+Along*(K*97.)+Side*Y;
    if(!F.Nav.Walkable(P)||FMath::Abs(F.Nav.OnFloor(P).Z-F.Nav.OnFloor(Start).Z)>70.||
       !Nightglass::Projectile::Reach(F,F.Eye->GetComponentLocation(),P))return false;
   }
   return true;
  };
  for(int J=0;J<32;++J){
   Along=FRotator(0,J*11.25,0).Vector();Side=FVector::UpVector^Along;
   if(Open())break;
   if(J==31)return false;
  }
  for(int J=0;J<4;++J)F.AddBot(1);
  if(F.Bots.Num()!=4)return false;
  Place(F);
  return true;
 }
 void Arm(AField& F,int H,int Code){
  F.P->HeroPaths[H]=Code;
  F.Paths.Begin(F);
  const auto Gate=F.Paths.Window.GoalNow();
  for(int J=0;J<NeedCount(H,Code);++J)F.Paths.Signal(F,Gate);
 }
 bool Decoy(AField& F,FPathAction& A){
  // The lure only affects eligible, new, ranged tells and only at a
  // safe angular separation. It never retargets a machine or boss.
  if(A.Hero==4)F.SetActorLocation(Start+Along*748.,false,nullptr,ETeleportType::TeleportPhysics);
  const auto Position=F.GetActorLocation();
  auto& B=F.Bots[0];
  const auto Original=B.Pos;
  const int WasType=B.Type;
  B.Type=1;
  B.Pos=(Position+A.At)*.5+Side*409.-FVector(0,0,116);
  B.Lock=Position;
  B.OrderWind=true;
  A.Distract(F,B);
  if(!Expect(F,A.Remaining==2&&B.Lock==Position,TEXT("protected tell")))return false;
  B.OrderWind=false;
  const auto Prior=B.Maneuver.Kind;
  B.Maneuver.Kind=FluxLife::EKind::Dart;
  A.Distract(F,B);
  if(!Expect(F,A.Remaining==2&&B.Lock==Position,TEXT("no redirected custom attack")))return false;
  B.Maneuver.Kind=Prior;
  for(int J=0;J<3;++J){
   B.Lock=Position;A.Distract(F,B);
   if(!Expect(F,B.Lock.Equals(J==2?Position:A.At,.001),TEXT("exactly two new tells change")))return false;
  }
  B.Type=WasType;B.Pos=Original;
  F.SetActorLocation(Start,false,nullptr,ETeleportType::TeleportPhysics);
  Redirects+=A.Blocks;
  return true;
 }
 bool Try(AField& F,APlayerController& PC){
  const int H=Hero;
  auto* Move=F.GetCharacterMovement();
  F.SetActorLocation(Start,false,nullptr,ETeleportType::TeleportPhysics);
  Move->ClearAccumulatedForces();Move->StopMovementImmediately();
  F.P->Hero=H;F.HeroCD=11;F.HP=F.P->MaxHP()*.5f;F.Shield=0;F.Aim=.85f;
  F.Magic.Mana=20;F.Magic.MaxMana=120;
  F.Bind=0;F.PowerTime=0;
  F.Firefly.Score.Count=H==Crew::Orris?3:0;
  F.Constellation.Kit.Hero=H==Crew::Beryl?H:INDEX_NONE;
  F.Constellation.Charges=H==Crew::Beryl?2:0;
  ClearShots(F);Place(F);
  const auto Center=FluxWeakspot::Center(F.Bots[0],108);
  F.Mobility.Anchor=F.GravityWell=Center;
  F.Sol.Anchor=Center-FVector(0,0,92);
  const auto Aim=H==1||H==3||H==Crew::Rill?F.Nav.OnFloor(Start+Along*(H==1?215.:748.)):Center;
  PC.SetControlRotation((Aim-F.Eye->GetComponentLocation()).Rotation());
  if(H==Crew::Kest)Move->Velocity=Along*520.+FVector(0,0,-43);
  if(H==Crew::Suri)F.Bots[3].Marked=3;
  const int Capacity=H==6?1:H==Crew::Briar?5:H==Crew::Echo?4:H==Crew::Kora?5:H==Crew::Vale?6:0;
  if(Capacity){
   for(int J=0;J<Capacity+4;++J){
    auto& V=F.Bolts.AddDefaulted_GetRef();
    V.Pos=H==6?Start+Along*404.:H==Crew::Vale||H==Crew::Briar?Center:Start+Along*207.;
    V.Velocity=-Along*1030.;V.Life=3;V.BossStrike=J==0;V.Thunder=J==1;V.StitchProtected=J==2;
   }
  }
  const float HP=F.HP;
  Arm(F,H,Alternate+1);
  if(H==Crew::Cairn){F.Paths.Site=Center;F.Paths.HadShell=true;}
  if(!Expect(F,F.Paths.Window.Phase==EPhase::Armed,TEXT("opening armed")))return false;
  const auto Front=PC.GetControlRotation();
  if(H==0||H==Crew::Ferris||H==Crew::Suri){
   PC.SetControlRotation((-Along).Rotation());
   if(!Expect(F,F.Paths.Release(F)&&F.Paths.Window.Phase==EPhase::Armed&&F.Paths.Action.Hero==INDEX_NONE,
      TEXT("blocked release retains the window")))return false;
   ++Retry;PC.SetControlRotation(Front);
  }
  auto& A=F.Paths.Action;
  F.P->HeroPaths[H]=1;
  if(!Expect(F,F.Paths.Release(F)&&A.Hero==H&&F.Paths.Window.Phase==EPhase::Off&&!F.Paths.Release(F)&&
       F.HeroCD==11&&A.Playing(H,F.Age)&&F.Paths.Result==Second[H].Name,TEXT("one release uses the original snapshot")))return false;
  if((H==4||H==Crew::Rill)&&!Decoy(F,A))return false;
  if(H==Crew::Tern){
   Move->ClearAccumulatedForces();Move->SetMovementMode(MOVE_Falling);Move->Velocity.Z=-501;
  }
  if(H==2||H==Crew::Lyra){
   const float Gain=H==2?1.18f:1.22f;
   int Exposed=0;
   for(const auto& B:F.Bots){
    const bool Marked=B.Marked>0;
    if(!Expect(F,A.Exposure(F,B,H)==(Marked?Gain:1.f)&&A.Exposure(F,B,(H+1)%Heroes)==1.f,
      TEXT("only marked live targets gain exposure")))return false;
    Exposed+=int(Marked);
   }
   if(!Expect(F,Exposed==(H==2?2:3),TEXT("bounded exposure count")))return false;
  }
  for(float Delta:{.11f,.32f,.58f,.95f,1.51f,2.17f,3.07f,4.25f}){
   F.Age=A.Started+Delta;
   F.Paths.Step(F);
  }
  if(!Expect(F,!A.Playing(H,F.Age)&&A.Exposure(F,F.Bots[0],H)==1.f&&A.Hits<=8&&A.Blocks<=6,TEXT("effect expiry and caps")))return false;
  if(Capacity){
   int Protected=0;
   for(auto& B:F.Bolts)Protected+=int(B.Thunder||B.StitchProtected||B.BossStrike);
   if(!Expect(F,A.Blocks==Capacity&&F.Bolts.Num()==4&&Protected==3,TEXT("block cap and protected projectiles")))return false;
   Stops+=A.Blocks;
   ClearShots(F);
  }
  bool Worked=false;
  switch(H){
   case 0:Worked=A.Hits==1&&A.Charged&&F.Bots[0].HP<120000;break;
   case 1:Worked=A.Pulses==4&&FMath::Abs(F.HP-HP-.16f*F.P->MaxHP())<.05f;break;
   case 2:Worked=A.Hits==2&&F.Bots[0].Stun>0;break;
   case 3:Worked=A.Hits>0&&F.Bots[0].Burn>0;break;
   case 4:Worked=A.Blocks==2;break;
   case 5:Worked=A.Hits>=2;break;
   case 6:Worked=A.Hits==1;break;
   case 7:Worked=A.Hits>0&&F.Bots[0].Stun>0;break;
   case Crew::Tern:Worked=Move->Velocity.Z==-140.;break;
   case Crew::Briar:case Crew::Vale:Worked=!A.Remaining;break;
   case Crew::Lyra:Worked=A.Hits==3&&F.Bots[0].Marked>=3;break;
   case Crew::Beryl:Worked=A.Hits==1&&A.Charged&&F.Constellation.Charges==1;break;
   case Crew::Echo:case Crew::Kora:Worked=F.Shield>0&&A.Blocks==Capacity;break;
   case Crew::Ferris:Worked=A.Hits==4&&F.Bots[3].PushCD>0;break;
   case Crew::Juno:Worked=A.StartedReturn&&A.Hits>=2&&A.Returned.Num()>0;break;
   case Crew::Cairn:Worked=A.Hits==4&&F.Bots[0].Stun>0;break;
   case Crew::Rill:Worked=A.Hits>0&&A.Blocks==2;break;
   case Crew::Orris:Worked=A.Pulses==3&&F.Shield>0&&F.Magic.Mana==40;break;
   case Crew::Suri:Worked=A.Hits==3&&A.Seen[1].Get()==F.Bots[3].Actor;break;
   case Crew::Kest:Worked=A.Hits==4&&Move->Velocity.Size2D()==0&&Move->Velocity.Z==-43;break;
   default:Worked=OperatorRules::Valid(H)&&A.OperatorAlternate&&A.Pulses==1&&A.Hits>0&&A.Hits<=OperatorFollow::Cap(OperatorFollow::Spec(H,true).Shape);break;
  }
  if(!Expect(F,Worked,TEXT("operator-specific mechanic")))return false;
  UE_LOG(LogTemp,Display,TEXT("PathActions %02d %s / %s hits=%d stopped=%d pulses=%d"),H,Crew::Name(H),Second[H].Name,A.Hits,A.Blocks,A.Pulses);
  Hits+=A.Hits;
  ++Casts;
  F.Constellation.Kit.Hero=INDEX_NONE;F.Constellation.Charges=0;
  F.Paths.Cancel();
  return Expect(F,F.Paths.Action.Hero==INDEX_NONE&&!F.Paths.Action.Hits&&!F.Paths.Action.Seen.Num(),TEXT("no state leaks across operators"));
 }
};
}

// Entry is deliberately nested under -FluxTrial -FluxPaths. Offscreen only.
// The normal path replay still tests actual shooting, dashboard and wardens.
// This one adds the new menu, then exercises each real action in a safe lane.
void FluxPathActionTrial(AField& F,float Previous)
{
 using namespace SlipPaths;
 static PathActionQA::FRun R;
 if(Previous<=0)R={};
 if(R.Done)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto Test=[&](bool OK,const TCHAR* What){return R.Expect(F,OK,What);};
 if(!Test(PC&&F.Test&&F.TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&
   FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&!F.Practice&&!F.Proof.Active&&F.Clock<19.f&&!F.TrialFail,
   TEXT("isolated offscreen controller trial")))return;
 auto Tap=[&](float T){return Previous<T&&F.Clock>=T;};
 auto Button=[&](float T,FKey K){
  if(Tap(T)||Tap(T+.065f))
   PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Tap(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 if(Tap(.09f)){
  F.Ready=true;F.P=NewObject<UFluxSave>();F.P->CampaignSeed=F.Seed=757;
  F.P->Level=18;F.P->Shards=9;FOperatorPaths::Repair(*F.P);F.Sector();F.Spawn=999;
  for(auto& B:F.Bots){B.Stun=99;B.HP=B.Max=120000;}
 }
 if(F.Clock<.14f)return;
 auto& P=*F.P;
 auto& Board=F.Paths;
 const auto Press=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right;
 const auto Down=EKeys::Gamepad_DPad_Down,Right=EKeys::Gamepad_DPad_Right,Advice=EKeys::Gamepad_FaceButton_Top;
 Button(.27f,EKeys::Gamepad_DPad_Left);Button(.47f,EKeys::P);Button(.67f,Press);
 Button(.87f,Down);Button(1.07f,Right);Button(1.25f,Press);
 if(Tap(1.40f)){
  if(!Test(Board.Active&&Board.Node==7&&P.HeroPaths[0]==Alternate+1&&P.Shards==9,TEXT("controller selects second action")))return;
  R.View(F,TEXT("Needle"));++R.Menus;
 }
 Button(1.53f,Advice);
 if(Tap(1.66f)){
  if(!Test(Board.Suggestion==0&&P.HeroPaths[0]==Alternate+1,TEXT("suggestion is read only")))return;
  R.View(F,TEXT("Compare"));++R.Menus;
 }
 Button(1.76f,Right);Button(1.97f,Back);
 if(Tap(2.12f)){
  if(!Test(Board.Active&&Board.Suggestion==INDEX_NONE&&P.HeroPaths[0]==Alternate+1,TEXT("cancel preserves equipped action")))return;
  ++R.Menus;
 }
 Button(2.22f,Advice);Button(2.41f,Right);Button(2.60f,Press);
 if(Tap(2.75f)){
  if(!Test(Board.Active&&Board.Node==7&&P.HeroPaths[0]==Suggest(0,1,18)&&P.Shards==9,TEXT("confirm whole unlocked suggestion")))return;
  ++R.Menus;R.View(F,TEXT("Equipped"));
 }
 Button(2.88f,EKeys::R);
 if(Tap(3.05f)){
  const int Current=Suggest(0,1,18);
  if(!Test(Board.Active&&P.HeroPaths[0]==(Current&~Alternate),TEXT("reset only action")))return;
  auto& Click=F.Pointer;
  const auto Zone=Tree::PickBox(7);
  Click.Locate(Zone.Center(),Zone.Middle(),1280,720,true,false,false,false);
  Board.Input(F,*PC,false,false);
  Click.Pressed=false;
  if(!Test(P.HeroPaths[0]==Current,TEXT("mouse equips highlighted alternate")))return;
  R.Menus+=2;
 }
 if(Tap(3.23f)){
  // Preview a second hero with the same controls and an early-level lock.
  P.Hero=Crew::Juno;P.Level=8;
  P.HeroPaths[P.Hero]=Suggest(P.Hero,1,P.Level);Board.Node=7;Board.Notice.Reset();
  R.View(F,TEXT("Juno"));
 }
 if(Tap(3.46f)){
  P.Hero=Crew::Suri;P.Level=18;P.HeroPaths[P.Hero]=Suggest(P.Hero,1,P.Level);Board.Node=3;
  R.View(F,TEXT("Suri"));
 }
 if(F.Clock<3.75f)return;
 if(!R.Stage){
  R.Stage=true;P.Hero=0;Board.Cancel();
  P.Wave=3;F.Sector();F.Ready=true;F.Menu=false;F.HeroPage=false;F.Wait=1.f;
  if(!Test(R.Menus==6&&R.Lane(F),TEXT("visible open lane")))return;
  F.GetCharacterMovement()->StopMovementImmediately();
  F.GetCharacterMovement()->DisableMovement();
 }
 // Freeze normal sector scheduling while advancing the actual action
 // clock through short, long and turn-crossing time steps.
 F.Wait=1.f;
 {
  TGuardValue<float> Now(F.Wait,0.f);
  if(!R.Try(F,*PC))return;
 }
 if(++R.Hero==Heroes){
  if(!Test(R.Hits>=26&&R.Casts==Heroes&&R.Stops==21&&R.Redirects==4&&R.Retry==3&&R.Views==5&&
     !F.SaveFail&&!P.SaveRevision()&&P.Shards==9,TEXT("coverage and profile isolation")))return;
  R.End(F,true);
 }
}
#endif

