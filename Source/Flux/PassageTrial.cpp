#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "PassagePlan.h"
#include "Finish.h"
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
void FluxPassageTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Player;TWeakObjectPtr<UFluxSave> Profile;
  int Step=0,Views=0,Tested=0,Ward=0,Before=0,Requests=0,Goal=0,Visits=0,Kill=0;
  int Act=0,Cuts=0,Solos=0,Start=0,Beat=0,Early=0;
  int Elite=0,Normal=0,Champ=0,Pin=0,Focus=0,Guards=0,Open=0;
  bool Done=false,Left=false,Fallen=false;
  FKey Press;
  float Since=0,Release=0,Trigger=0,Aim=0;
  PassageBook::FTicket Last;
  int32 Area=0,Bag=0,Gun=-1,Mask=0,Shots=0;
 };
 static FRun R;
 if(Previous<=0||R.Player.Get()!=&F){R=FRun{};R.Player=&F;R.Profile=F.P.Get();}
 const float T=F.Clock;
 if(R.Done||T<.085f)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& L=F.Passage;
 auto Fail=[&](const TCHAR* Cause){
  F.TrialFail=R.Done=true;
  UE_LOG(LogTemp,Error,TEXT("PassagePlay FAIL %s step=%d time=%.3f ward=%d area=%d sent=%d down=%d round=%d room=%d shots=%d cuts=%d guards=%d yaw=%.2f"),
    Cause,R.Step,T,R.Ward,L.Area,L.Sent,L.Dropped,L.Done,L.Ticket.Room,R.Shots,R.Cuts,R.Guards,F.GetControlRotation().Yaw);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool Good,const TCHAR* What){
  if(Good){++R.Tested;UE_LOG(LogTemp,Display,TEXT("PassagePlay OK %d %s"),R.Tested,What);}
  else Fail(What);
  return Good;
 };
 const float D=T-R.Since;
 if(!PC||!F.Test||!F.TrialMode||!F.P||R.Profile.Get()!=F.P.Get()||F.TrialFail||F.Practice||F.Proof.Active||F.Story||T>168||D>16||
   !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxPassagePlay"))){
  Fail(TEXT("isolated trial or timeout"));return;
 }
 auto& P=*F.P;
 const auto* Site=PassagePlan::Read(F.GetWorld());
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto View=[&](const FString& Name){
  if(!Capture)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Fail(TEXT("capture spacing"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString::Printf(TEXT("Traverse%d"),R.Area)+Name+TEXT(".png")),false,false);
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
  P.PassageWins.Reset();P.PassageGold.Reset();P.PassageSerial=P.PassageChain=P.PassageTour=0;PassageBook::Release(P);
  FParse::Value(FCommandLine::Get(),TEXT("PassagePick="),R.Area);
  if(!PassageBook::Place(R.Area)){Fail(TEXT("invalid destination"));return;}
  F.Ready=true;F.Sector();R.Normal=P.LastRewardedBossWave;R.Elite=P.EliteRewardWave;
  R.Champ=P.BossKills;R.Pin=P.CacheMask;Go(1);
 }else if(R.Step==1&&D>.35f){
  if(!Check(Safe()&&F.Trek.Choosing(F)&&!Site&&!L.Active(),TEXT("original unsigned keep")))return;
  Tap(Menu);Go(2);
 }else if(R.Step==2&&D>.29f){
  if(!Check(F.Trek.Routes.Open&&F.Trek.Routes.Focus.Neutral,TEXT("route atlas")))return;
  R.Aim=T+.18f;Go(3);
 }else if(R.Step==3&&D>.51f){
  if(!Check(F.Trek.Routes.Hub.Nav.Open&&F.Trek.Routes.Hub.Nav.Neutral,TEXT("left trigger to Departures")))return;
  Tap(Mode,.25f);Go(4);
 }else if(R.Step==4&&D>.56f){
  if(!Check(L.Board&&L.Neutral&&!L.Active()&&!F.Trek.Routes.Open,TEXT("Passages release fence")))return;
  if(R.Left){
   if(!Check(L.Area==R.Area&&L.Gun==R.Gun&&L.Focus==R.Focus&&R.Last.Current(P),TEXT("same order on resume")))return;
   View(TEXT("Resume"));Tap(OK);Go(12);return;
  }
  if(R.Area==1)Tap(Map);
  if(R.Area==2)Tap(EKeys::Gamepad_DPad_Left);
  Go(5);
 }else if(R.Step==5&&D>.28f){
  if(!Check(L.Area==R.Area&&PassageBook::Place(L.Area)&&L.Cut==PassageBook::Next(P,R.Area)&&!PassageBook::Held(P),
      TEXT("left and right select without signing")))return;
  View(TEXT("Board"));R.Focus=L.Focus;R.Bag=PassageBook::Bag(P);
  Tap(EKeys::Gamepad_DPad_Down);Go(6);
 }else if(R.Step==6&&D>.22f){
  if(!Check(L.Focus==PassageBook::Seek(R.Bag,R.Focus,1)&&!PassageBook::Known(R.Bag,L.Focus),
     TEXT("next missing set part")))return;
  R.Focus=L.Focus;Tap(EKeys::Gamepad_RightShoulder);Go(7);
 }else if(R.Step==7&&D>.29f){
  if(!Check(L.Gun==1&&P.Equipped==0&&PassageBook::Bag(P)==R.Bag&&!PassageBook::Held(P),TEXT("focus gun without equipping")))return;
  R.Gun=L.Gun;View(TEXT("Focus"));Tap(OK,.52f);Go(12);
 }else if(R.Step==12&&D>.81f){
  if(!Check(Site&&L.Active()&&L.Signed(F)&&!F.BossPending&&!F.Trek.Pending&&!F.Trek.Room&&!F.Left&&
    L.Area==R.Area&&Site->Id==L.Cut&&P.PassageSerial==1&&L.Gun==R.Gun&&L.Ticket.Target==R.Focus&&Safe(),
    TEXT("correct route and contract, held A cannot repeat")))return;
  if(R.Left){
   if(!Check(F.Bots.IsEmpty()&&L.Ticket.Room==3&&R.Last.Current(P)&&L.Heroic(),TEXT("saved chest requires no second fight")))return;
   Go(50);
  }else{
   if(!Check(F.Bots.Num()==4&&!L.Done&&!L.Heroic()&&L.Ticket.Room==1,TEXT("first squad ready")))return;
   View(TEXT("Arrival"));Tap(Map);Go(13);
  }
 }else if(R.Step==13&&D>.31f){
  if(!Check(F.Chart&&F.Menu&&!L.Choosing,TEXT("passage map")))return;
  Tap(EKeys::Gamepad_LeftShoulder);Go(14);
 }else if(R.Step==14&&D>.29f){
  if(!Check(L.Pin&&Site&&L.Path.Legs.Num()>=2&&L.Objective.Equals(Site->Secret,1.),TEXT("secret route on map")))return;
  View(TEXT("Secret"));Tap(Back);Go(15);
 }else if(R.Step==15&&D>.26f){
  if(!Check(Site&&!F.Chart&&!F.Menu&&L.Pin,TEXT("return from map")))return;
  Stand(Site->Secret,Site->Gate);Go(16);
 }else if(R.Step==16&&D>.33f){
  if(!Check(!L.Heroic()&&L.Pin&&L.Hold==0,TEXT("secret requires aim")))return;
  R.Aim=T+1.25f;Go(17);
 }else if(R.Step==17&&D>.58f){
  if(!Check(L.Hold>0&&!L.Heroic(),TEXT("charging the secret")))return;
  View(TEXT("Charge"));Go(18);
 }else if(R.Step==18&&D>1.13f){
  if(!Check(Site&&L.Heroic()&&!L.Pin&&L.Ticket.Room==1&&!PassageBook::Gold(P,R.Area),
     TEXT("heroic modifier before gate, no early prize")))return;
  Stand(Site->Arrive,Site->Switch[0]);Go(20);
 }else if(R.Step==70&&D>.36f){
  if(!Check(!L.Active()&&!Site&&F.Trek.Choosing(F)&&Safe()&&R.Last.Current(P),TEXT("leave with saved chest")))return;
  R.Left=true;Go(1);return;
 }else if(R.Step==80&&D>6.28f){
  if(!Check(!F.Clear&&F.Trek.Choosing(F)&&!L.Active()&&!Site,TEXT("original unsigned keep restored")))return;
  if(!Check(Safe(),TEXT("keep and reward flags preserved")))return;
  if(!Check(R.Shots==(R.Area==1?3:1),TEXT("route-specific trigger count")))return;
  if(!Check(R.Kill==3&&R.Cuts==2&&R.Guards==13,TEXT("three phases, double interrupt and thirteen guards")))return;
  if(!Check(R.Left&&R.Fallen,TEXT("resumed after both exit and defeat")))return;
  if(!Check(Enamel::Owned(&P,SkyRuns::Coats+R.Area),TEXT("Heroic finish owned after return")))return;
  R.Done=true;
  UE_LOG(LogTemp,Display,TEXT("PassagePlay complete PASS area=%d shots=%d phases=%d relays=%d guards=%d cuts=%d checks=%d"),
   R.Area,R.Views,R.Kill,R.Shots,R.Guards,R.Cuts,R.Tested);
  FPlatformMisc::RequestExit(false);return;
 }
 if(!Site||R.Done||R.Step<20||R.Step>=70)return;
 auto Clear=[&](){
  for(int I=F.Bots.Num()-1;I>=0;--I){
   if(F.Bots[I].Boss())continue;
   if(!Check(F.Bots[I].VaultGuard>=0,TEXT("guard spawn slot")))return;
   F.Damage(I,1.e7f,true);
   if(L.Ticket.Room==1)++R.Guards;
  }
 };
 auto At=[&](int Slot){
  const int Id=PassageBook::Switch(L.Cut,Slot);
  return Id>=0?Site->Switch[Id]:Site->Gate;
 };
 if(R.Step==20&&D>.36f){
  if(!Check(!L.Done&&L.Heroic()&&L.Sent==4&&!L.TriggerCount,TEXT("secret alone cannot advance")))return;
  Clear();Go(21);
 }else if(R.Step==21&&D>.37f){
  if(!Check(R.Goal==L.Done&&L.Ticket.Room==1&&!L.Passing&&L.Sent==(R.Goal==0?4:R.Goal==1?8:13),
       TEXT("correct relay, declared squad")))return;
  const FVector Target=At(R.Goal);
  if(R.Goal==0||R.Area==1){
   const auto Here=R.Goal?Target+FVector(-390,0,0):Site->Arrive;
   Stand(Here,Target);Go(22);
  }else{
   Stand(Target,Site->Gate);Go(24);
  }
 }else if(R.Step==22&&D>.42f){
  const auto Goal=At(R.Goal)+FVector(0,0,150);
  PC->SetControlRotation((Goal-F.Eye->GetComponentLocation()).Rotation());
  Go(23);
 }else if(R.Step==23&&D>.25f){
  PC->SetControlRotation((At(R.Goal)+FVector(0,0,150)-F.Eye->GetComponentLocation()).Rotation());
  View(FString::Printf(TEXT("Relay%d"),R.Goal));
  R.Before=F.Ammo;R.Trigger=T+.052f;++R.Shots;Axis(EKeys::Gamepad_RightTriggerAxis,1.f);Go(25);
 }else if(R.Step==24&&D>.39f){
  if(!Check(L.Done==R.Goal&&L.Hold==0,TEXT("standing still cannot claim relay")))return;
  View(FString::Printf(TEXT("Relay%d"),R.Goal));
  if(R.Goal==2)R.Aim=T+1.43f;
  else if(R.Area==2){
   F.Magic.Mana=F.Magic.MaxMana;
   F.Magic.Cooldown[1]=0;P.EquipSpell(1,1);Tap(EKeys::Two);
  }else Tap(Back);
  Go(25);
 }else if(R.Step==25&&D>((R.Goal==2&&R.Area!=1)?1.84f:.56f)){
  if(!Check(L.Done==R.Goal+1&&L.TriggerCount==R.Shots&&!F.Clear,TEXT("one action per lock")))return;
  if(!R.Goal||R.Area==1){
   if(!Check(F.Ammo<R.Before,TEXT("real trigger consumed ammunition")))return;
  }else if(!Check(L.Stops==1,TEXT("dash or cast shortcut plus hold alternative")))return;
  ++R.Goal;
  if(R.Goal==3)Go(27);
  else Go(26);
 }else if(R.Step==26&&D>1.52f){
  if(!Check(!L.Passing&&!F.Bots.IsEmpty(),TEXT("next squad entered after relay")))return;
  Clear();Go(21);
 }else if(R.Step==27&&D>.44f){
  if(!Check(L.Passing&&L.Ticket.Room==2&&L.Heroic()&&F.Bots.IsEmpty()&&L.Dropped==13&&
     L.Mask==7&&L.Ticket.TimeMs>0&&R.Guards==13&&Safe(),TEXT("gate, all guards and sealed checkpoint")))return;
  R.Last=L.Ticket;Stand(Site->Gate+(Site->Gate-Site->Landing)*1.5,Site->Gate);Go(28);
 }else if(R.Step==28&&D>.42f&&PassagePlan::Open(F.GetWorld())){
  View(TEXT("Gate"));Go(29);
 }else if(R.Step==29&&D>.23f){
  Stand(Site->Landing,Site->Boss);Go(30);
 }else if(R.Step==30&&D>.53f){
  if(!Check(!L.Passing&&R.Last.Current(P)&&F.HasBoss&&F.Bots.Num()==1,TEXT("gate leads to one boss")))return;
  F.HP=0;Go(33);
 }else if(R.Step==33&&D>3.31f){
  if(!Check(!F.Dead&&F.HP>0&&L.Heroic()&&L.Active()&&L.Ticket.Room==2&&L.Ticket.Down==1&&
    L.Ticket.TimeMs==R.Last.TimeMs&&!R.Last.Current(P)&&L.Ticket.Target==R.Focus&&
    L.Ticket.Gun==R.Gun&&F.HasBoss&&Safe(),TEXT("death keeps order, time and difficulty")))return;
  R.Fallen=true;View(TEXT("Retry"));Go(35);
 }
 if(R.Step==35&&D>.27f){
  if(!Check(F.HasBoss&&F.Bots.Num()==1&&F.Bots[0].Type==33+R.Area&&!L.Ready,TEXT("regional boss")))return;
  const auto& B=F.Bots[0];
  if(!Check(B.CrownFight&&B.CrownFight->Passage&&B.CrownFight->Atlas&&B.CrownRig&&B.CrownRig->Part[1]&&
    B.CrownRig->Part[2]&&B.CrownRig->Part[3]&&!B.Core,TEXT("animated body and break points")))return;
  const auto Offset=(Site->Landing-Site->Boss).GetSafeNormal2D()*1280.;
  Stand(Site->Boss+Offset,Site->Boss+FVector(0,0,94));Go(36);
 }else if(R.Step==36&&D>.31f){
  View(TEXT("Shell"));Go(37);
 }else if(R.Step==37&&D>.15f){
  if(!F.Bots.Num()){Fail(TEXT("no boss"));return;}
  const auto& Beat=F.Bots[0].CrownFight->Beat;
  if(!Beat.Lit()||Beat.U()<.26f||Beat.U()>.75f)return;
  // All three opening phrases start with solos. Exercise the real paired attack as well.
  if(Beat.Lit()!=3){
   if(!(R.Solos&Beat.Lit())){
    if(!Check(L.Task(F)==TEXT("Break the gold joint"),TEXT("one live joint on a solo")))return;
    R.Solos|=Beat.Lit();R.Since=T;
   }
   return;
  }
  if(!Check(R.Solos==3&&L.Task(F)==TEXT("Break both gold joints"),TEXT("both solos before the paired warning")))return;
  View(FString::Printf(TEXT("Warning%d"),R.Cuts));Go(38);
 }else if(R.Step==38&&D>.095f){
  auto& B=F.Bots[0];
  auto& C=B.CrownFight->Beat;
  const int Mask=C.Lit();
  if(!Check(Mask!=0,TEXT("interrupt window")))return;
  for(int J:{1,2}){
   if(!(Mask&J))continue;
   if(!Check(SummitCombat::Cut(F,B,J)&&!SummitCombat::Cut(F,B,J),TEXT("interrupt each open joint once")))return;
   ++R.Cuts;
   if(R.Cuts==1&&!Check(C.Lit()==2&&L.Task(F)==TEXT("Break the gold joint"),TEXT("one joint remains after the first cut")))return;
  }
  if(!Check(C.CutOpen&&C.Play==SummitDuel::EPlay::Open,TEXT("core exposed")))return;
  Go(39);
 }else if(R.Step==39&&D>.19f){
  if(!Check(L.Task(F)==TEXT("Shoot the core"),TEXT("both cuts expose the core prompt")))return;
  View(TEXT("Core"));Go(40);
 }else if(R.Step==40&&D>.7f){
  int Boss=-1;
  for(int I=0;I<F.Bots.Num();++I)if(F.Bots[I].Boss())Boss=I;
  if(Boss<0||++R.Kill>3){Fail(TEXT("phase transition"));return;}
  F.Damage(Boss,1.e9f,true);Go(41);
 }else if(R.Step==41&&D>.93f){
  Clear();
  if(R.Kill<3){
   if(!Check(F.Bots.Num()==1&&F.Bots[0].Boss()&&F.Bots[0].CrownPhase==R.Kill,
    TEXT("phase guard against burst damage")))return;
   View(FString::Printf(TEXT("Phase%d"),R.Kill));Go(40);
  }else Go(42);
 }else if(R.Step==42&&D>.86f){
  if(!Check(F.Bots.IsEmpty()&&!F.Clear&&L.Ticket.Room==3&&L.Ticket.Hero==1&&!PassageBook::Gold(P,R.Area)&&Safe(),
    TEXT("chest saved before claim")))return;
  R.Last=L.Ticket;
  Stand(Site->Boss,Site->Chest);Go(43);
 }else if(R.Step==43&&D>.46f){
  View(TEXT("Chest"));Tap(Map);Go(44);
 }else if(R.Step==44&&D>.34f){
  if(!Check(F.Menu&&F.Chart&&!L.Choosing,TEXT("map exit after fight")))return;
  Tap(Exit);Go(70);
 }
 if(R.Step==50&&D>.37f){
  Stand(Site->Chest,Site->Boss);Go(51);
 }else if(R.Step==51&&D>.47f){
  if(!Check(!F.Menu&&!L.Choosing&&!PassageBook::Gold(P,R.Area),TEXT("walking past chest cannot pay")))return;
  R.Aim=T+1.2f;Go(52);
 }else if(R.Step==52&&D>1.65f){
  if(!Check(F.Chart&&F.Menu&&L.Choosing&&L.Neutral&&!L.Confirm&&R.Last.Current(P),
    TEXT("opening order does not spend it")))return;
  View(TEXT("Order"));Tap(OK,.72f);Go(53);
 }else if(R.Step==53&&D>.92f){
  if(!Check(L.Confirm&&R.Last.Current(P)&&PassageBook::Bag(P)==R.Bag,TEXT("holding A cannot buy twice")))return;
  View(TEXT("Review"));Tap(Back);Go(54);
 }else if(R.Step==54&&D>.33f){
  if(!Check(!L.Confirm&&L.Choosing&&L.Neutral&&R.Last.Current(P),TEXT("cancel confirmation")))return;
  R.Before=P.GunXP[R.Gun];
  Tap(EKeys::Enter);Go(55);
 }else if(R.Step==55&&D>.31f){
  if(!Check(L.Confirm&&L.Choosing&&L.Neutral&&R.Last.Current(P),TEXT("keyboard confirm")))return;
  Tap(OK,.56f);Go(56);
 }else if(R.Step==56&&D>.75f){
  PassageBook::FPrize Again;
  if(!Check(F.Clear&&!L.Choosing&&L.Collected&&!L.Travel&&!F.Menu&&PassageBook::Wins(P,R.Area)==1&&
    PassageBook::Gold(P,R.Area)==1&&P.PassageChain==PassageBook::Flag(R.Area)&&L.Paid.Finish&&!L.Paid.Clean&&
    P.Owned.Contains(R.Gun)&&P.GunXP[R.Gun]==R.Before+L.Paid.XP&&L.Paid.Gun==R.Gun&&
    L.Paid.Part==R.Focus&&PassageBook::Bag(P)==(R.Bag|PassageBook::Bit(R.Focus))&&
    !FPassageTravel::Pay(P,R.Last,Again)&&Safe(),TEXT("exact item, grade and finish credited once")))return;
  View(TEXT("Paid"));Go(80);
 }
}
#endif
