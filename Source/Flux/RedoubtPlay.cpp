#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "WatchPlan.h"
#include "Redoubt.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Camera/CameraComponent.h"

// A closed temporary session exercises the whole entry and payout path.
// Stand points, shortened combat and intermediate checkpoints are fixtures.
// All navigation, purchases, ranged counters and final settlement use game code.
void FluxRedoubtPlay(AField& F,float Previous)
{
 struct FCase{
  TWeakObjectPtr<AField> Field;
  TWeakObjectPtr<UFluxSave> Save;
  TWeakObjectPtr<AActor> First;
  int Through=0,Issued=0,Commanders=0;
  int Step=0,Checks=0,Site=0,Focus=-1,Before=-1,Views=0,Goal=0,Boss=-1,Banked=0,Elite=0,Kills=0,Campaign=0;
  int Cash=0,StartRank=0,Ammo=0,Pay=0,ExpectedXP=0;
  bool Done=false,Again=false,Failed=false,Study=false,Commander=false;
  FKey Held;
  float Since=0,Release=0,LT=0,RT=0,Seen=0;
  RedoubtBank::FPass Prior;
 };
 static FCase R;
 if(Previous<=0||R.Field.Get()!=&F){R=FCase{};R.Field=&F;R.Save=F.P.Get();}
 const float T=F.Clock;
 if(R.Done||T<.15f)return;
 auto& D=F.Redoubt;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto Stop=[&](const TCHAR* Note){
  R.Done=true;
  if(Note){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("RedoubtPlay FAIL %s step=%d site=%d time=%.3f active=%d wave=%d board=%d shop=%d core=%d sent=%d down=%d fired=%d frozen=%d decoy=%d"),
    Note,R.Step,R.Site,T,int(D.Active()),D.Ticket.Wave,int(D.Board),int(D.Shop),D.Core,D.Issued,D.Downed,D.Fired,D.Frozen,D.Diverted);
  }else{
   UE_LOG(LogTemp,Display,TEXT("RedoubtPlay complete PASS site=%d commander=%d checks=%d views=%d"),R.Site,R.Goal,R.Checks,R.Views);
  }
  FPlatformMisc::RequestExit(false);
 };
 const float Time=T-R.Since;
 if(!PC||!F.P||F.P.Get()!=R.Save.Get()||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||F.TrialFail||T>(R.Site==2?520.f:147.f)||Time>47||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))){
  Stop(TEXT("isolated run or timeout"));return;
 }
 auto& P=*F.P;
 auto Check=[&](bool OK,const TCHAR* Note){
  if(OK){++R.Checks;UE_LOG(LogTemp,Display,TEXT("RedoubtPlay OK %d %s"),R.Checks,Note);}
  else Stop(Note);
  return OK;
 };
 auto Shot=[&](const TCHAR* Name){
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  if(FScreenshotRequest::IsScreenshotRequested()){Stop(TEXT("frame spacing"));return;}
  FString File=FString::Printf(TEXT("Redoubt%d%s.png"),R.Site,Name);
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
  ++R.Views;
 };
 auto Advance=[&](int Next){R.Step=Next;R.Since=T;};
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Input=[&](FKey Key,bool Down){PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Key,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));};
 if(R.Held.IsValid()&&T>=R.Release){Input(R.Held,false);R.Held=FKey();}
 auto Tap=[&](FKey Key,float Duration=.065f){
  if(R.Held.IsValid())Input(R.Held,false);
  R.Held=Key;R.Release=T+Duration;Input(Key,true);
 };
 auto Axis=[&](FKey Key,float Value){PC->InputKey(FInputKeyEventArgs(nullptr,Pad,Key,Value,T-Previous,1,FPlatformTime::Cycles64()));};
 Axis(EKeys::Gamepad_LeftTriggerAxis,T<R.LT?1.f:0.f);
 Axis(EKeys::Gamepad_RightTriggerAxis,T<R.RT?1.f:0.f);
 const auto OK=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right;
 const auto Run=EKeys::Gamepad_FaceButton_Left,Alt=EKeys::Gamepad_FaceButton_Top;
 const auto Right=EKeys::Gamepad_DPad_Right,Left=EKeys::Gamepad_DPad_Left;
 const auto* S=WatchPlan::Read(F.GetWorld());
 auto Safe=[&](){return P.Wave==5&&!P.TrekLane&&!P.TrekHall&&P.TrekPaid==1&&
    P.EliteRewardWave==R.Elite&&P.BossKills==R.Kills&&P.LastRewardedBossWave==R.Campaign;};
 auto Look=[&](FVector At){
  PC->SetControlRotation((At-F.Eye->GetComponentLocation()).Rotation());
 };
 auto Wipe=[&](){
  for(int J=0;J<25&&F.Bots.Num();++J){
   int Idx=F.Bots.Num()-1;
   F.Damage(Idx,F.Bots[Idx].Max*3.f,true);
  }
 };
 // Eliminate incidental damage outside the deliberate failure checks.
 if(!F.Dead)F.Evade=1.8f;
 if(R.Step==0){
  FParse::Value(FCommandLine::Get(),TEXT("Watch="),R.Site);
  if(!Check(RedoubtBank::Location(R.Site),TEXT("site range")))return;
  R.Goal=6+6*R.Site;P.JourneyId=1;P.Wave=5;P.Level=23;P.Kills=92;P.CampaignSeed=F.Seed=757;
  P.Owned={0,1};P.Equipped=0;
  P.PeakAt=P.CacheWave=P.TrekLane=P.TrekHall=P.TrekSeals=0;P.TrekPaid=1;
  P.RedoubtSerial=0;P.RedoubtThrough=0;P.RedoubtRun.Reset();P.RedoubtMedals.Reset();
  F.Ready=true;F.Sector();R.Elite=P.EliteRewardWave;R.Kills=P.BossKills;R.Campaign=P.LastRewardedBossWave;
  Advance(1);
 }else if(R.Step==1&&Time>.38f){
  if(!Check(Safe()&&F.Trek.Choosing(F)&&!S&&!D.Active(),TEXT("unsigned Expedition keep")))return;
  Tap(EKeys::Gamepad_Special_Right);Advance(2);
 }else if(R.Step==2&&Time>.31f){
  if(!Check(F.Trek.Routes.Open&&F.Trek.Routes.Focus.Neutral,TEXT("route atlas")))return;
  R.LT=T+.17f;Advance(3);
 }else if(R.Step==3&&Time>.48f){
  if(!Check(F.Trek.Routes.Hub.Nav.Open&&F.Trek.Routes.Hub.Nav.Neutral,TEXT("departures trigger")))return;
  if(!R.Again)Shot(TEXT("Departures"));
  Tap(R.Again?EKeys::T:EKeys::Gamepad_LeftThumbstick,.22f);Advance(4);
 }else if(R.Step==4&&Time>.46f){
  if(!Check(D.Board&&D.Neutral&&!D.Active()&&Safe()&&!F.Trek.Routes.Open,TEXT("L3 or T opens only the board")))return;
  if(R.Again){
   if(!Check(D.Ticket.Matches(P)&&D.Ticket.Rank[R.Site]==1&&D.Ticket.Scrap==6&&D.Focus==R.Focus,TEXT("same purchase and focus on resume")))return;
   Shot(TEXT("Resume"));Tap(OK);Advance(14);return;
  }
  if(R.Site)Tap(R.Site==1?Right:Left);
  Advance(5);
 }else if(R.Step==5&&Time>.22f){
  if(!Check(D.Area==R.Site&&D.Length==6&&!RedoubtBank::Held(P),TEXT("site and fresh short plan")))return;
  if(R.Site)Tap(Alt);
  Advance(6);
 }else if(R.Step==6&&Time>.24f){
  R.Focus=D.Focus;
  Tap(EKeys::Gamepad_RightShoulder);Advance(7);
 }else if(R.Step==7&&Time>.32f){
  if(!Check(D.Focus==RedoubtBank::Next(P,R.Focus,1)&&D.Length==(R.Site?18:6),TEXT("targeting and length")))return;
  R.Focus=D.Focus;
  Shot(TEXT("Pick"));Tap(OK,.30f);Advance(8);
 }else if(R.Step==8&&Time>.53f){
  if(!Check(D.Discard&&D.Board&&!RedoubtBank::Held(P),TEXT("held accept cannot sign twice")))return;
  Shot(TEXT("Review"));Tap(Back);Advance(9);
 }else if(R.Step==9&&Time>.28f){
  if(!Check(!D.Discard&&D.Focus==R.Focus&&D.Board,TEXT("back preserves focus")))return;
  Tap(EKeys::Enter);Advance(10);
 }else if(R.Step==10&&Time>.26f){
  if(!Check(D.Discard&&D.Neutral,TEXT("confirm is armed")))return;
  Tap(OK,.36f);Advance(11);
 }else if(R.Step==11&&Time>.70f){
  if(!Check(S&&S->Id==R.Site&&D.Ticket.Matches(P)&&D.Shop&&F.Menu&&D.Active()&&D.Neutral&&
      D.Ticket.Scrap==36&&D.Core==100&&D.ArtReady()&&F.Bots.IsEmpty(),TEXT("live hardware, empty site and budget")))return;
  for(const auto& L:S->Spawn)if(!Check(F.Nav.Connected(L),TEXT("spawn connected")))return;
  if(R.Site)Tap(R.Site==1?Right:EKeys::Gamepad_DPad_Down);
  Advance(12);
 }else if(R.Step==12&&Time>.25f){
  if(R.Site==2&&D.Pick==1)Tap(Right);
  Advance(13);
 }else if(R.Step==13&&Time>.25f){
  if(!Check(D.Pick==R.Site,TEXT("select defense")))return;
  Shot(TEXT("Fortify"));Tap(OK,.38f);Advance(15);
 }else if(R.Step==15&&Time>.72f){
  if(!Check(D.Shop&&D.Neutral&&D.Ticket.Rank[R.Site]==1&&D.Ticket.Scrap==6&&D.Ticket.Matches(P),TEXT("one paid upgrade")))return;
  Shot(TEXT("Built"));R.Again=true;Tap(Back);Advance(1);
 }else if(R.Step==14&&Time>.4f){
  if(!Check(S&&D.Shop&&D.Neutral&&D.Ticket.Matches(P)&&D.ArtReady(),TEXT("hardware restored from checkpoint")))return;
  R.Prior=D.Ticket;Tap(Run,.15f);Advance(16);
 }else if(R.Step==16&&Time>.7f){
  if(!Check(S&&!F.Menu&&!F.Chart&&D.Active()&&!D.Shop&&D.Issued==0,TEXT("start with a warning window")))return;
  Shot(TEXT("Ready"));Tap(Right);Advance(17);
 }else if(R.Step==17&&Time>.31f){
  if(!Check(F.Menu&&F.Chart&&!D.Issued,TEXT("map freezes the countdown")))return;
  Shot(TEXT("Map"));Tap(Back);Advance(18);
 }else if(R.Step==18&&Time>.56f){
  if(!Check(!F.Menu&&!F.Chart&&D.Active()&&D.Ticket.Matches(P),TEXT("return to defense")))return;
  Advance(19);
 }else if(R.Step==19&&D.Issued&&F.Bots.Num()){
  auto& Lead=F.Bots[0];
  if(!Check(S&&Lead.Breach.Heading()&&Lead.Breach.Door>=0,TEXT("first raider marching")))return;
  // Put one live charge in each station's arc. Foes spawn at the
  // actual distant gate, then use their normal movement and blocker code.
  const FVector Toward=R.Site==0?FVector(1,0,0):R.Site==1?FVector(0,1,0):FVector(0,-1,0);
  Lead.Pos=S->Center+Toward*2170.;Lead.Prev=Lead.Pos;Lead.HP=Lead.Max=4000;
  R.First=Lead.Actor;
  Look(Lead.At(100));Advance(20);
 }else if(R.Step==20&&Time>.22f){
  auto* First=F.Bots.FindByPredicate([&](const FHostile& B){return B.Actor==R.First.Get();});
  if(First)Look(First->At(110));
  const bool Triggered=R.Site==0?D.Fired>0:R.Site==1?D.Frozen>0:D.Diverted>0;
  if(!Triggered&&Time<11)return;
  if(!Check(Triggered&&First,TEXT("turret, snare or decoy works against live AI")))return;
  Shot(TEXT("Counter"));Advance(42);
 }else if(R.Step==42&&Time>.13f&&!FScreenshotRequest::IsScreenshotRequested()){
  if(!Check(F.HP>0&&!F.Dead&&D.Active(),TEXT("counter resolved before defeat")))return;
  F.HP=0;Advance(21);
 }else if(R.Step==21&&Time>.33f){
  if(!Check(F.Dead&&D.Defeat&&D.Active()&&R.Prior.Matches(P)&&Safe(),TEXT("death banks no scrap")))return;
  Shot(TEXT("Fall"));Advance(22);
 }else if(R.Step==22&&Time>3.1f){
  if(!Check(!F.Dead&&D.Core==100&&D.Shop&&F.Menu&&D.Ticket.Matches(P)&&R.Prior.Matches(P)&&D.ArtReady()&&
      D.Ticket.Scrap==6&&!D.Issued,TEXT("full wave checkpoint and machine recovery")))return;
  Tap(EKeys::R);Advance(23);
 }else if(R.Step==23&&D.Issued>0&&F.Bots.Num()){
  if(!Check(S&&!D.Shop&&Safe(),TEXT("repeat using keyboard")))return;
  auto& Lead=F.Bots[0];Lead.Pos=Lead.Prev=S->Center+FVector(0,395,0);Lead.HP=Lead.Max=9999;
  // The counter fired before the retry. Isolate the first impact now.
  if(!Check(D.DelayPostsForImpactTrial(F),TEXT("defenses recovering for the controlled impact")))return;
  Lead.Breach.Active=.36f;Lead.Breach.Locked=Lead.HP;
  Lead.Breach.Decoy=false;Lead.Breach.Recovery=0;
  Lead.WindMax=RedoubtWave::Channel(Lead.Breach.Role);Lead.Wind=Lead.WindMax-.36f;
  R.First=Lead.Actor;Look(Lead.At(105));Advance(24);
 }else if(R.Step==24){
  auto* First=F.Bots.FindByPredicate([&](const FHostile& B){return B.Actor==R.First.Get();});
  if(!First){Stop(TEXT("live target unexpectedly absent"));return;}
  Look(First->At(105));
  if(!R.Study&&Time>.25f){
   if(!Check(D.Threat>0,TEXT("charged attack reported")))return;
   Shot(TEXT("Line"));R.Study=true;
  }
  if(!D.Smashed&&Time<10)return;
  if(!Check(D.Smashed>0&&D.Core>0&&D.Core<100&&R.Prior.Matches(P),TEXT("projectile impact affects only live core")))return;
  Shot(TEXT("Hit"));R.Ammo=F.Ammo;R.RT=T+.25f;Advance(25);
 }else if(R.Step==25&&Time>.56f){
  if(!Check(F.Ammo<R.Ammo,TEXT("right trigger spends rounds mid-defense")))return;
  Advance(26);
 }else if(R.Step==26){
  Wipe();
  if(D.Issued<D.Plan.Total||!F.Bots.IsEmpty())return;
  Advance(27);
 }else if(R.Step==27&&F.Clear){
  if(!Check(D.Cashed&&!D.Closing&&D.Receipt.Wave==1&&D.Receipt.Scrap==12&&D.Receipt.Id<0&&!R.Prior.Matches(P)&&Safe(),
       TEXT("first wave banked once, damaged payout")))return;
  Shot(TEXT("Held"));Advance(28);
 }else if(R.Step==28&&D.Shop&&D.Neutral&&Time>2.32f){
  if(!Check(D.Ticket.Wave==2&&D.Core<100&&D.Ticket.Scrap==18&&D.Receipt.Wave==1,TEXT("damage and wallet persisted")))return;
  R.Cash=D.Core;Tap(Left);Advance(29);
 }else if(R.Step==29&&Time>.26f){
  if(!Check(D.Pick==3,TEXT("reverse wrap to repair")))return;
  Shot(TEXT("Repair"));Tap(OK);Advance(30);
 }else if(R.Step==30&&Time>.37f){
  if(!Check(D.Ticket.Matches(P)&&D.Ticket.Wave==2&&D.Ticket.Scrap==6&&D.Core==FMath::Min(100,R.Cash+25),
     TEXT("one paid repair with clamped core")))return;
  // At Brass Citadel run every scheduled wave through the shop. Accelerate
  // damage only, preserving spawns, transition delays, rewards and inputs.
  if(R.Site==2){R.Through=1;Advance(43);return;}
  // Short fixtures cover an early exit and a six-wave finish.
  // The ledger still has to accept each preceding checkpoint.
  auto Live=RedoubtBank::Read(P);
  while(Live.Wave<R.Goal){
   RedoubtBank::FPrize Out;
   if(!Check(Live.Wave>0&&RedoubtBank::Bank(P,Live,Live.Core,false,Out)&&!Out.Final,
      TEXT("intermediate checkpoint")))return;
   Live=RedoubtBank::Read(P);
  }
  R.Prior=Live;
  const auto Quote=RedoubtBank::Preview(P,Live);
  if(!Check(Quote.Id>=0&&Quote.Wave==R.Goal&&((R.Goal==12)||Quote.Id==R.Focus),TEXT("named reward")))return;
  R.Pay=Quote.Id;R.Banked=RedoubtBank::Wins(P,R.Site);
  D.Briefing=true;F.Sector();Advance(31);
 }else if(R.Step==43&&Time>.25f&&D.Shop&&D.Neutral){
  const auto Current=RedoubtBank::Read(P);
  if(!Check(S&&D.Active()&&D.Ticket.Matches(P)&&Current.Wave==R.Through+1&&
     D.Ticket.Rank[2]==1&&D.ArtReady()&&Safe(),TEXT("continuous watch restored the next exact wave")))return;
  R.Prior=Current;
  if(Current.Wave==R.Goal){
   const auto Quote=RedoubtBank::Preview(P,Current);
   if(!Check(R.Through==17&&R.Commanders==2&&Quote.Id==R.Focus&&Quote.Wave==18,
       TEXT("intact long contract after two paid commanders")))return;
   R.Pay=Quote.Id;R.Banked=RedoubtBank::Wins(P,R.Site);Advance(31);return;
  }
  Tap(Run);Advance(44);
 }else if(R.Step==44&&Time>.3f){
  if(!Check(!D.Shop&&!F.Clear&&D.Active()&&D.Plan.Wave==R.Prior.Wave&&D.Plan.Total>0&&
     R.Prior.Matches(P),TEXT("controller starts the scheduled wave")))return;
  R.Commander=false;Advance(45);
 }else if(R.Step==45){
  for(const auto& Enemy:F.Bots)if(Enemy.Breach.Role==RedoubtWave::Commander)R.Commander=true;
  Wipe();
  if(D.Issued<D.Plan.Total||F.Bots.Num())return;
  if(!Check(D.Issued==D.Plan.Total&&R.Commander==D.Plan.Warden()&&R.Prior.Matches(P),
      TEXT("wave issued its full plan before payout")))return;
  R.Issued+=D.Issued;Advance(46);
 }else if(R.Step==46&&F.Clear){
  const auto Next=RedoubtBank::Read(P);
  RedoubtBank::FPrize Replay;
  if(!Check(D.Cashed&&!D.Closing&&D.Receipt.Wave==R.Prior.Wave&&!D.Receipt.Final&&
     Next.Wave==R.Prior.Wave+1&&Next.Scrap==R.Prior.Scrap+D.Receipt.Scrap&&
     Next.Core==D.Receipt.Core&&!R.Prior.Matches(P)&&
     !RedoubtBank::Bank(P,R.Prior,100,true,Replay)&&Safe(),TEXT("wave receipt persisted, replay rejected")))return;
  if(!Check(R.Commander?(D.Receipt.Id>=0&&P.Owned.Contains(D.Receipt.Id)):D.Receipt.Id<0,
      TEXT("only commander waves receive contract gear")))return;
  R.Commanders+=int(R.Commander);R.Through=R.Prior.Wave;
  UE_LOG(LogTemp,Display,TEXT("RedoubtPlay continuous wave=%d issued=%d commanders=%d"),R.Through,R.Issued,R.Commanders);
  Advance(43);
 }else if(R.Step==31&&Time>.46f){
  if(!Check(S&&D.Shop&&D.Ticket.Wave==R.Goal&&D.Plan.Warden()&&D.ArtReady()&&Safe(),TEXT("commander briefing")))return;
  Shot(TEXT("Briefing"));Tap(Run);Advance(32);
 }else if(R.Step==32){
  const int J=F.Bots.IndexOfByPredicate([](const FHostile& B){return B.Boss();});
  if(J<0){Wipe();return;}
  auto& B=F.Bots[J];R.Boss=B.Type;
  if(!Check(D.Issued>D.Plan.Guard&&B.Type==D.Plan.Pick(D.Plan.Guard).Actor&&B.Breach.Role==RedoubtWave::Commander&&
      B.Actor&&S,TEXT("actual commander entered the expected lane")))return;
  const FVector Away=(S->Center-B.Pos).GetSafeNormal2D();
  F.SetActorLocation(B.Pos+Away*1150+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  F.GetCharacterMovement()->StopMovementImmediately();
  Look(B.At(115));Advance(33);
 }else if(R.Step==33&&Time>.38f){
  Shot(TEXT("Commander"));R.RT=T+.26f;Advance(34);
 }else if(R.Step==34&&Time>.61f){
  Wipe();
  if(D.Issued<D.Plan.Total||F.Bots.Num())return;
  R.Before=P.GunXP[R.Pay];
  R.ExpectedXP=RedoubtBank::Preview(P,R.Prior).XP;
  Advance(35);
 }else if(R.Step==35&&F.Clear&&Time>.51f){
  RedoubtBank::FPrize Again;
  if(!Check(Safe()&&D.Cashed&&D.Receipt.Id==R.Pay&&D.Receipt.Wave==R.Goal&&P.Owned.Contains(R.Pay)&&
    D.Receipt.XP==R.ExpectedXP&&P.GunXP[R.Pay]==R.Before+R.ExpectedXP&&RedoubtBank::Wins(P,R.Site)==1+R.Banked&&
    D.Receipt.Final==(R.Goal!=12)&&!RedoubtBank::Bank(P,R.Prior,100,true,Again),TEXT("exact payout, no replay, untouched campaign")))return;
  Shot(TEXT("Bank"));Advance(R.Goal==12?36:40);
 }else if(R.Step==36&&Time>4.3f){
  if(!Check(D.Shop&&D.Ticket.Wave==13&&RedoubtBank::CanEnd(D.Ticket)&&!D.Discard,TEXT("choice after second commander")))return;
  Tap(Alt);Advance(37);
 }else if(R.Step==37&&Time>.28f){
  if(!Check(D.Discard&&D.Shop&&D.Ticket.Matches(P),TEXT("cash-out confirmation")))return;
  Shot(TEXT("Early"));Tap(Back);Advance(38);
 }else if(R.Step==38&&Time>.28f){
  if(!Check(!D.Discard&&D.Shop&&D.Ticket.Matches(P),TEXT("cash-out can be canceled")))return;
  Tap(EKeys::F);Advance(39);
 }else if(R.Step==39&&Time>.28f){
  Tap(OK);Advance(40);
 }else if(R.Step==40&&F.Trek.Choosing(F)&&Time>.54f){
  if(!Check(!S&&!D.Active()&&!D.Stand&&!RedoubtBank::Held(P)&&Safe()&&P.Owned.Contains(R.Pay)&&
    RedoubtBank::LongWins(P,R.Site)==int(R.Goal==18),TEXT("back at same unsigned keep with gear")))return;
  if(R.Site==2){
   if(!Check(R.Through==17&&R.Commanders==2&&R.Goal==18&&R.Issued>0,
       TEXT("complete eighteen-wave contract returned to junction")))return;
   UE_LOG(LogTemp,Display,TEXT("RedoubtPlay continuous PASS waves=18 commanders=3"));
  }
  Shot(TEXT("Home"));Advance(41);
 }else if(R.Step==41&&Time>.44f&&!FScreenshotRequest::IsScreenshotRequested()){
  Stop(nullptr);
 }
}
#endif
