#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "TheatrePlan.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"

// Tests use an isolated save, simulated controller events and scripted stand
// points. Damage thresholds are fixtures. No inventory writes reach a player.
void FluxOperaTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Player;TWeakObjectPtr<UFluxSave> Profile;
  int Step=0,Views=0,Tested=0,Ward=0,Before=0,Requests=0,Goal=0,Visits=0,Kill=0;
  int Act=0,Cuts=0,Start=0,Beat=0,Early=0;
  int Elite=0,Normal=0,Champ=0,Pin=0,Focus=0,Guards=0,Open=0;
  bool Done=false,Left=false,Fallen=false;
  FKey Press;
  float Since=0,Release=0,Trigger=0,Aim=0;
  Playbill::FPass Last;
  TArray<int32> Offers;
 };
 static FRun R;
 if(Previous<=0||R.Player.Get()!=&F){R=FRun{};R.Player=&F;R.Profile=F.P.Get();}
 const float T=F.Clock;
 if(R.Done||T<.085f)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& L=F.Opera;
 auto Fail=[&](const TCHAR* Cause){
  F.TrialFail=R.Done=true;
  UE_LOG(LogTemp,Error,TEXT("OperaPlay FAIL %s step=%d time=%.3f ward=%d area=%d sent=%d down=%d round=%d shots=%d yaw=%.2f"),
    Cause,R.Step,T,R.Ward,L.House,L.Sent,L.Downed,L.Knots,L.Pass.Stage,F.GetControlRotation().Yaw);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool Good,const TCHAR* What){
  if(Good){++R.Tested;UE_LOG(LogTemp,Display,TEXT("OperaPlay OK %d %s"),R.Tested,What);}
  else Fail(What);
  return Good;
 };
 const float D=T-R.Since;
 if(!PC||!F.Test||!F.TrialMode||!F.P||R.Profile.Get()!=F.P.Get()||F.TrialFail||F.Practice||F.Proof.Active||F.Story||T>168||D>16||
   !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxOperaPlay"))){
  Fail(TEXT("isolated trial or timeout"));return;
 }
 auto& P=*F.P;
 const auto* Site=TheatrePlan::Read(F.GetWorld());
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto View=[&](const FString& Name){
  if(!Capture)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Fail(TEXT("capture spacing"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Opera"))+Name+TEXT(".png")),false,false);
  ++R.Views;
 };
 auto Go=[&](int Step){R.Step=Step;R.Since=T;};
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Input=[&](FKey Key,bool Down){PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Key,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));};
 if(R.Press.IsValid()&&T>=R.Release){Input(R.Press,false);R.Press=FKey();}
 auto Tap=[&](FKey Key,float Duration=.071f){
  if(R.Press.IsValid())Input(R.Press,false);
  R.Press=Key;R.Release=T+Duration;Input(Key,true);
 };
 auto Axis=[&](FKey Key,float Value){PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Key,Value,T-Previous,1,FPlatformTime::Cycles64()));};
 Axis(EKeys::Gamepad_RightTriggerAxis,T<R.Trigger?1.f:0.f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,T<R.Aim?1.f:0.f);
 auto Stand=[&](FVector Base,FVector Look){
  F.SetActorLocation(Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  F.GetCharacterMovement()->StopMovementImmediately();
  PC->SetControlRotation((Look-Base).Rotation());
 };
 const FKey OK=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right;
 const FKey Menu=EKeys::Gamepad_Special_Right,Mode=EKeys::Gamepad_FaceButton_Left;
 const FKey Map=EKeys::Gamepad_DPad_Right,Exit=EKeys::Gamepad_FaceButton_Top;
 if(!F.Dead&&R.Step!=33)F.Evade=10;
 auto Safe=[&](){
  return P.Wave==5&&!P.TrekLane&&!P.TrekHall&&P.TrekPaid==1&&P.LastRewardedBossWave==R.Normal&&
     P.EliteRewardWave==R.Elite&&P.BossKills==R.Champ&&P.CacheMask==R.Pin;
 };
 if(R.Step==0){
  P.JourneyId=1;P.Wave=5;P.Level=16;P.Kills=100;P.CampaignSeed=F.Seed=757;P.Owned={0,1};P.Equipped=0;
  P.PeakAt=P.CacheWave=P.TrekLane=P.TrekHall=P.TrekSeals=0;P.TrekPaid=1;
  P.OperaSeason=0;P.OperaBest.Reset();P.OperaWins.Reset();Playbill::Release(P);
  F.Ready=true;F.Sector();R.Normal=P.LastRewardedBossWave;R.Elite=P.EliteRewardWave;
  R.Champ=P.BossKills;R.Pin=P.CacheMask;Go(1);
 }else if(R.Step==1&&D>.35f){
  if(!Check(Safe()&&F.Trek.Choosing(F)&&!Site&&!L.Active(),TEXT("original unsigned keep")))return;
  Tap(Menu);Go(2);
 }else if(R.Step==2&&D>.29f){
  if(!Check(F.Trek.Routes.Open&&F.Trek.Routes.Focus.Neutral,TEXT("route atlas")))return;
  // Departures has its own input trial. This driver starts at its transition.
  L.Browse(F,*PC);Go(3);
 }else if(R.Step==3&&D>.28f){
  if(!Check(L.Neutral&&L.Board&&!F.Trek.Routes.Open&&!L.Active(),TEXT("theatre playbill")))return;
  if(R.Left){
   if(!Check(L.Show==1&&P.OperaPicks==R.Offers&&P.OperaAct==5&&!L.Risk,TEXT("saved offers and route selected")))return;
   View(TEXT("Revisit"));Tap(OK);Go(7);
  }else{
   View(TEXT("Desk"));Tap(Mode);Go(4);
  }
 }else if(R.Step==4&&D>.24f){
  if(!Check(!L.Risk&&L.Show==0&&L.Notice>0&&!P.OperaAct,TEXT("Veteran requires a win")))return;
  Tap(Map);Go(5);
 }else if(R.Step==5&&D>.33f){
  if(!Check(L.Show==1&&!P.OperaAct,TEXT("browse without purchase")))return;
  View(TEXT("Second"));Tap(OK,.53f);Go(7);
 }else if(R.Step==7&&D>.79f){
  if(!Check(Site&&L.Active()&&L.Signed(F)&&!F.BossPending&&!F.Trek.Pending&&!F.Trek.Room&&!F.Left&&
    L.Pass.Show==1&&Site->Variant==1&&P.OperaSeason==1&&Safe(),TEXT("correct map and contract, held A cannot repeat")))return;
  if(R.Left){
   if(!Check(Site&&F.Bots.IsEmpty()&&L.Pass.Stage==4&&L.House==3&&R.Last.Matches(P),
     TEXT("saved chest requires no refight")))return;
   Go(54);
  }else{
   R.Offers=P.OperaPicks;
   if(!Check(F.Bots.Num()==4&&F.Bots[0].Chorus.IsValid()&&F.Bots[1].Chorus.IsValid(),
      TEXT("Coralline and Bellfin both present")))return;
   View(TEXT("Jetty"));Tap(Map);Go(8);
  }
 }else if(R.Step==8&&D>.24f){
  if(!Check(F.Menu&&F.Chart&&!L.Choosing,TEXT("in mission map")))return;
  View(TEXT("Floor"));Tap(EKeys::Gamepad_RightShoulder);Go(9);
 }else if(R.Step==9&&D>.25f){
  if(!Check(L.Pin==0&&L.Path.Legs.Num()>=2,TEXT("pearl pin follows floor")))return;
  View(TEXT("Pearl"));Tap(Back);Go(10);
 }else if(R.Step==10&&D>.24f){
  if(!Check(!F.Menu&&!F.Chart&&!F.Clear,TEXT("map unpause")))return;
  Go(12);
 }else if(R.Step==73&&D>.34f){
  if(!Check(!L.Active()&&!Site&&F.Trek.Choosing(F)&&Safe()&&R.Last.Matches(P),TEXT("button return to keep with chest")))return;
  R.Left=true;Go(1);return;
 }else if(R.Step==80&&D>6.03f){
  if(!Check(!F.Clear&&F.Trek.Choosing(F)&&!L.Active()&&!Site&&Safe(),TEXT("end screen returns to unsigned keep")))return;
  L.Browse(F,*PC);Go(81);return;
 }else if(R.Step==81&&D>.32f){
  Tap(Mode);Go(82);return;
 }else if(R.Step==82&&D>.26f){
  if(!Check(L.Board&&L.Risk&&P.OperaSeason==1&&!P.OperaAct&&R.Fallen&&R.Left&&R.Open==3&&
    R.Requests==3&&R.Kill==3&&R.Cuts>0,TEXT("Veteran available after clear, no auto-sign")))return;
  View(TEXT("Veteran"));Go(83);return;
 }else if(R.Step==83&&D>.35f){
  R.Done=true;
  UE_LOG(LogTemp,Display,TEXT("OperaPlay complete PASS guards=%d gates=%d chimes=%d phases=%d cuts=%d shots=%d checks=%d"),
   R.Guards,R.Open,R.Requests,R.Kill,R.Cuts,R.Views,R.Tested);
  FPlatformMisc::RequestExit(false);return;
 }
 if(!Site||R.Done||R.Step<12||R.Step>=73)return;
 const int Room=L.House;
 auto Ring=[&](int Index)->FVector{
  if(Room==1&&Index<2)return Site->Prelude[Index];
  if(Room==2&&!Index)return Site->Prelude[2];
  return Site->Goal[Room];
 };
 if(R.Step==12&&D>.26f){
  if(!Check(L.Pass.Stage==R.Act&&Room==R.Act&&!L.Passing&&!F.HasBoss&&L.Sent>0,TEXT("land in next act")))return;
  if(R.Act==2&&!R.Fallen){
   F.HP=0;Go(33);return;
  }
  if(Room==1){View(TEXT("Wardrobe"));Go(17);return;}
  if(Room==2){View(TEXT("Loft"));Go(17);return;}
  Stand(Site->Secret[0],Site->Goal[0]);Go(13);
 }else if(R.Step==13&&D>.33f){
  if(!Check(P.OperaFound==1&&L.Pin==-1,TEXT("pearl collected, route restored")))return;
  Go(14);
 }else if(R.Step==14&&D>.37f){
  for(int I=F.Bots.Num()-1;I>=0;--I){
   if(!Check(!F.Bots[I].Boss()&&F.Bots[I].VaultGuard>=0,TEXT("ward guard tag")))return;
   F.Damage(I,1.e6f,true);++R.Guards;
  }
  if(L.Sent<Playbill::Size(Room,L.Pass.Hard)){Go(14);return;}
  Go(15);
 }else if(R.Step==15&&D>.31f){
  if(!Check(L.Downed==L.Sent&&!F.Bots.Num(),TEXT("complete all waves")))return;
  if(Room==0){
   if(!Check(!L.Passing&&L.Knots==0&&L.Ready,TEXT("gunfire is required to open first gate")))return;
   Go(17);
  }else Go(26);
 }else if(R.Step==17&&D>.3f){
  if(!Check(R.Goal==L.Knots&&Room==R.Act&&!F.Clear,TEXT("current lock")))return;
  const auto Point=Ring(R.Goal);
  if(Room==1)Stand(Point,Point+FVector(850,30,-100));
  else{
   // Stand off on a tested line to the lens. Keep the long gallery view
   // for the first hit, then approach the final lens on its landing.
   auto Here=Room==2&&!R.Goal?Site->Landing[2]:Point+FVector(-382,0,0);
   if(Room==2&&R.Goal>0)Here=Point+FVector(371,0,0);
   Stand(Here,Point);
  }
  Go(18);
 }else if(R.Step==18&&D>.4f){
  if(!Check(L.Knots==R.Goal,TEXT("stepping on a plate or sightline is not enough")))return;
  if(Room==1){
   R.Aim=T+1.34f;Go(19);
  }else{
   PC->SetControlRotation((Ring(R.Goal)+FVector(0,0,150)-F.Eye->GetComponentLocation()).Rotation());
   Go(21);
  }
 }else if(R.Step==19&&D>.53f){
  if(!Check(L.Knots==R.Goal&&L.Hold>0&&L.Hold<.85f,TEXT("sustained aim on mirror")))return;
  if(!R.Goal)View(TEXT("Charge"));
  Go(20);
 }else if(R.Step==20&&D>1){
  if(!Check(L.Knots==R.Goal+1&&!F.Clear&&F.DashCD<=0,TEXT("mirror and dash restoration")))return;
  if(++R.Goal==3)Go(14);else Go(17);
 }else if(R.Step==21&&D>.25f){
  PC->SetControlRotation((Ring(R.Goal)+FVector(0,0,150)-F.Eye->GetComponentLocation()).Rotation());
  View(FString::Printf(TEXT("Chime%d"),R.Requests));
  R.Before=F.Ammo;R.Trigger=T+.052f;++R.Requests;
  Axis(EKeys::Gamepad_RightTriggerAxis,1.f);Go(22);
 }else if(R.Step==22&&D>.42f){
  if(!Check(F.Ammo<R.Before&&L.Knots==R.Goal+1,TEXT("one trigger hit one mark")))return;
  if(Room==0)Go(26);
  else if(++R.Goal==2)Go(14);else Go(17);
 }else if(R.Step==26&&D>1.8f){
  if(!Check(L.Passing&&L.Pass.Stage==Room+1&&TheatrePlan::Open(F.GetWorld(),Room)&&
   F.Bolts.IsEmpty()&&F.Zones.IsEmpty()&&F.Bots.IsEmpty()&&Safe(),TEXT("gate opens, hazards recycled, checkpoint banked")))return;
  View(FString::Printf(TEXT("Gate%d"),Room));
  ++R.Open;++R.Act;R.Goal=0;
  const auto Next=Site->Landing[R.Act];
  Stand(Next,R.Act==3?Site->Boss:Site->Goal[R.Act]);
  Go(R.Act==3?35:12);
 }else if(R.Step==33&&D>3.34f){
  if(!Check(!F.Dead&&F.HP>0&&L.Active()&&L.House==2&&L.Pass.Stage==2&&P.OperaFound==1&&
    P.OperaPicks==R.Offers&&L.Knots==0&&L.Sent>0&&Safe(),TEXT("death resumes act, saved pearls and exact offers")))return;
  R.Fallen=true;View(TEXT("Return"));Go(12);
 }else if(R.Step==35&&D>.68f){
  if(!Check(L.House==3&&F.HasBoss&&F.Bots.Num()==1&&F.Bots[0].Type==35&&!L.Ready,TEXT("finale limits roster to boss")))return;
  const auto& B=F.Bots[0];
  if(!Check(B.CrownFight&&B.CrownFight->Cantor&&B.CrownFight->Regalia&&B.CrownRig&&B.CrownRig->Part[1]&&!B.Core,
    TEXT("Choirmother full animated shell")))return;
  Stand(Site->Boss+FVector(1330,0,0),Site->Boss+FVector(0,0,74));Go(36);
 }else if(R.Step==36&&D>.41f){
  View(TEXT("Shell"));Go(37);
 }else if(R.Step==37&&D>.18f){
  if(!F.Bots.Num()){Fail(TEXT("no boss"));return;}
  const auto& Beat=F.Bots[0].CrownFight->Beat;
  if(!Beat.Lit()||Beat.U()<.25f)return;
  if(!Check(L.Task(F)==TEXT("Break gold batons"),TEXT("prompt follows the baton window")))return;
  View(TEXT("Warning"));Go(38);
 }else if(R.Step==38&&D>.099f){
  auto& B=F.Bots[0];
  auto& C=B.CrownFight->Beat;
  const int Mask=C.Lit();
  if(!Check(Mask!=0,TEXT("interrupt window")))return;
  for(int J:{1,2}){
   if(!(Mask&J))continue;
   if(!Check(SummitCombat::Cut(F,B,J)&&!SummitCombat::Cut(F,B,J),TEXT("break each baton once")))return;
   ++R.Cuts;
  }
  if(!Check(C.CutOpen&&C.Play==SummitDuel::EPlay::Open,TEXT("heart exposed")))return;
  Go(39);
 }else if(R.Step==39&&D>.22f){
  if(!Check(L.Task(F)==TEXT("Shoot the heart"),TEXT("prompt follows the exposed heart")))return;
  View(TEXT("Heart"));Go(40);
 }else if(R.Step==40&&D>.62f){
  int Boss=-1;
  for(int I=0;I<F.Bots.Num();++I)if(F.Bots[I].Boss())Boss=I;
  if(Boss<0||++R.Kill>3){Fail(TEXT("phase transition"));return;}
  F.Damage(Boss,1.e9f,true);Go(41);
 }else if(R.Step==41&&D>.84f){
  if(R.Kill<3){
   bool Joined=false;
   for(int I=F.Bots.Num()-1;I>=0;--I)if(!F.Bots[I].Boss()){
    Joined|=F.Bots[I].Chorus.IsValid();F.Damage(I,1.e6f,true);
   }
   if(!Check(F.Bots.Num()==1&&F.Bots[0].Boss()&&F.Bots[0].CrownPhase==R.Kill&&
     (R.Kill!=1||Joined),TEXT("boss threshold and supporting chorus")))return;
   View(FString::Printf(TEXT("Verse%d"),R.Kill));Go(40);
  }else{
   if(!Check(!F.Bots.Num()&&!F.Clear&&L.Pass.Stage==4&&P.OperaFound==1&&!Playbill::Permit(P)&&Safe(),
    TEXT("saved chest before payment, exploration still open")))return;
   R.Last=L.Pass;
   Stand(Site->Boss,Site->Chest);Go(44);
  }
 }
 if(R.Step==44&&D>1.85f){
  View(TEXT("Encore"));
  Stand(Site->Secret[3],Site->Chest);Go(45);
 }else if(R.Step==45&&D>.31f){
  if(!Check(P.OperaFound==9&&R.Last.Matches(P),TEXT("treasure after boss before departure")))return;
  Tap(Map);Go(46);
 }else if(R.Step==46&&D>.22f){
  if(!Check(F.Chart&&F.Menu&&!L.Choosing,TEXT("map can return from finale")))return;
  Tap(Exit);Go(73);
 }else if(R.Step==54&&D>.37f){
  Stand(Site->Secret[2],Site->Goal[2]);Go(55);
 }else if(R.Step==55&&D>.36f){
  if(!Check(P.OperaFound==13&&R.Last.Matches(P),TEXT("understage pearl after resume")))return;
  View(TEXT("Below"));Stand(Site->Secret[1],Site->Goal[1]);Go(56);
 }else if(R.Step==56&&D>.38f){
  if(!Check(P.OperaFound==15&&R.Last.Matches(P)&&!L.Choosing,TEXT("four pearls with one saved pass")))return;
  Stand(Site->Chest,Site->Boss);Go(57);
 }else if(R.Step==57&&D>.49f){
  if(!Check(!F.Menu&&!L.Choosing,TEXT("walking across chest cannot take it")))return;
  R.Aim=T+1.22f;Go(58);
 }else if(R.Step==58&&D>1.63f){
  if(!Check(F.Chart&&F.Menu&&L.Choosing&&L.Neutral&&!L.Confirm&&P.OperaPicks==R.Offers,TEXT("holding aim opens choice, no purchase")))return;
  View(TEXT("Offers"));Tap(Map);Go(59);
 }else if(R.Step==59&&D>.28f){
  if(!Check(L.Pick==1&&L.Choosing&&!L.Confirm,TEXT("D-pad moves focus")))return;
  View(TEXT("Choice"));Tap(OK,.77f);Go(60);
 }else if(R.Step==60&&D>.89f){
  if(!Check(L.Confirm&&L.Choosing&&R.Last.Matches(P)&&!Playbill::Permit(P),TEXT("held A cannot commit twice")))return;
  View(TEXT("Review"));Tap(Back);Go(61);
 }else if(R.Step==61&&D>.29f){
  if(!Check(!L.Confirm&&L.Choosing&&L.Neutral&&!P.OperaWins[1],TEXT("first back returns to choice, no charge")))return;
  Tap(Back);Go(62);
 }else if(R.Step==62&&D>.3f){
  if(!Check(!L.Choosing&&!F.Menu&&!F.Chart&&R.Last.Matches(P),TEXT("second back leaves prize untouched")))return;
  R.Aim=T+1.15f;Go(63);
 }else if(R.Step==63&&D>1.57f){
  if(!Check(L.Choosing&&L.Neutral&&L.Pick==1&&!L.Confirm,TEXT("can reopen after release")))return;
  R.Focus=R.Offers[L.Pick];R.Before=P.GunXP[R.Focus];
  Tap(EKeys::Enter);Go(64);
 }else if(R.Step==64&&D>.31f){
  if(!Check(L.Choosing&&L.Confirm&&L.Neutral&&R.Last.Matches(P),TEXT("keyboard confirmation fence")))return;
  Tap(OK,.55f);Go(65);
 }else if(R.Step==65&&D>.75f){
  Playbill::FPrize Again;
  if(!Check(F.Clear&&!L.Choosing&&L.Collected&&!L.Travel&&!F.Menu&&P.OperaWins[1]==1&&
    P.Owned.Contains(R.Focus)&&P.GunXP[R.Focus]==R.Before+L.Paid.XP&&L.Paid.Id==R.Focus&&
    L.Paid.Rank>=2&&L.Paid.Prints==1&&P.OperaProof[L.Paid.Model]==1&&Playbill::Permit(P)&&
    !FOperaTravel::Pay(P,R.Last,1,Again)&&Safe(),TEXT("gear, inscription and score paid once")))return;
  View(TEXT("Paid"));Go(80);
 }
}
#endif
