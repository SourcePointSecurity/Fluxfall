#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "SignalPlan.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"

// The user inputs below enter through Unreal's player controller. Travel
// between floors and threshold damage are fixtures so every seed is repeatable.
// SignalViews covers the physical route with independent movement checks.
void FluxBeaconTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Player;TWeakObjectPtr<UFluxSave> Profile;
  int Step=0,Views=0,Tested=0,Floor=0,Before=0,Requests=0,Cast=-1,Hit=0,Bells=0,Stage=-1,Phase=0;
  int Elite=0,Normal=0,Champ=0,Pin=0;
  bool Done=false,Fault=false,Third=false,Fallen=false,Left=false;
  FKey Press;
  float Since=0,Release=0,Trigger=0,Stamp=0,Beat=0;
  BeaconBook::FTicket Last;
 };
 static FRun R;
 if(Previous<=0||R.Player.Get()!=&F){R=FRun{};R.Player=&F;R.Profile=F.P.Get();}
 const float T=F.Clock;
 if(R.Done||T<.085f)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& L=F.Lantern;
 auto Fail=[&](const TCHAR* Cause){
  F.TrialFail=R.Done=true;
  UE_LOG(LogTemp,Error,TEXT("BeaconGame FAIL %s step=%d time=%.3f floor=%d deck=%d sent=%d down=%d round=%d shots=%d yaw=%.2f"),
    Cause,R.Step,T,R.Floor,L.Ticket.Stage,L.Sent,L.Secured,L.Puzzle.Cursor,L.Launched,F.GetControlRotation().Yaw);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool Good,const TCHAR* What){
  if(Good){++R.Tested;UE_LOG(LogTemp,Display,TEXT("BeaconGame OK %d %s"),R.Tested,What);}
  else Fail(What);
  return Good;
 };
 const float D=T-R.Since;
 if(!PC||!F.Test||!F.TrialMode||!F.P||R.Profile.Get()!=F.P.Get()||F.TrialFail||F.Practice||F.Proof.Active||F.Story||T>125||D>13||
   !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxBeaconGame"))){
  Fail(TEXT("isolated trial or timeout"));return;
 }
 auto& P=*F.P;
 const auto* Site=SignalPlan::Read(F.GetWorld());
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto View=[&](const FString& Name){
  if(!Capture)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Fail(TEXT("capture spacing"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Signal"))+Name+TEXT(".png")),false,false);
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
 auto Stand=[&](FVector Base,FVector Look){
  F.SetActorLocation(Base+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  F.GetCharacterMovement()->StopMovementImmediately();
  PC->SetControlRotation((Look-Base).Rotation());
 };
 auto Sight=[&](int Icon){
  if(!Site||!L.Puzzle.Live())return false;
  int K=0;while(K<3&&L.Puzzle.Sockets[K]!=Icon)++K;
  if(K==3||!L.Targets[K].IsValid()||!L.Lamps[K].IsValid())return false;
  auto* Part=L.Targets[K].Get();
  if(!Part->IsVisible()||Part->GetNumSections()<1)return false;
  PC->SetControlRotation((Part->GetComponentLocation()-F.Eye->GetComponentLocation()).Rotation());
  return true;
 };
 auto Pull=[&](){
  R.Before=F.Ammo;R.Trigger=T+.047f;R.Stamp=T;R.Requests++;
  Axis(EKeys::Gamepad_RightTriggerAxis,1.f);
 };
 const FKey OK=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right;
 const FKey Route=EKeys::Gamepad_Special_Right,Signal=EKeys::Gamepad_LeftShoulder;
 const FKey Map=EKeys::Gamepad_DPad_Right,Pick=EKeys::Gamepad_FaceButton_Top;
 if(!F.Dead&&R.Step!=48)F.Evade=10;
 if(R.Step==0){
  P.JourneyId=1;P.Wave=1;P.Level=1;P.CampaignSeed=F.Seed=757;P.Owned={0,1};P.Equipped=0;
  P.PeakAt=P.CacheWave=P.TrekLane=P.TrekHall=P.TrekSeals=P.TrekPaid=P.BeaconIssued=P.BeaconActive=P.BeaconMastered=0;
  P.BeaconClears.Reset();BeaconBook::Release(P);F.Ready=true;F.Sector();Go(1);
 }else if(R.Step==1&&D>.22){
  if(!Check(F.Trek.Choosing(F)&&!Site,TEXT("original junction intact")))return;
  Tap(Route);Go(2);
 }else if(R.Step==2&&D>.23){
  if(!Check(F.Trek.Routes.Open&&F.Trek.Routes.Focus.Neutral,TEXT("atlas received menu button")))return;
  Tap(Signal);Go(3);
 }else if(R.Step==3&&D>.23){
  if(!Check(L.Reading&&L.Neutral&&!L.Active(),TEXT("voyage preview")))return;
  View(TEXT("Locked"));Tap(OK);Go(4);
 }else if(R.Step==4&&D>.26){
  if(!Check(!L.Confirm&&!P.BeaconPick&&L.Reading,TEXT("sector lock")))return;
  Tap(Back);Go(5);
 }else if(R.Step==5&&D>.21){
  if(!Check(!L.Reading&&F.Trek.Routes.Open,TEXT("back to atlas")))return;
  P.Wave=5;P.TrekPaid=1;P.WakeStudy={0,3,0};P.WakeTrack=P.WakeWorn=2;F.Sector();
  R.Elite=P.EliteRewardWave;R.Normal=P.LastRewardedBossWave;R.Champ=P.BossKills;R.Pin=P.CacheMask;
  Go(6);
 }else if(R.Step==6&&D>.25){
  if(!Check(F.Trek.Choosing(F)&&P.Wave==5&&!Site,TEXT("first eligible junction")))return;
  Tap(R.Left?EKeys::M:Route);Go(7);
 }else if(R.Step==7&&D>.23){
  if(!Check(F.Trek.Routes.Open&&F.Trek.Routes.Focus.Neutral,TEXT("atlas ready")))return;
  Tap(R.Left?EKeys::Q:Signal);Go(8);
 }else if(R.Step==8&&D>.28){
  if(!Check(L.Reading&&!F.Trek.Routes.Open&&L.Selection==0,TEXT("suggested or saved frame")))return;
  if(R.Left){View(TEXT("Resume"));Tap(EKeys::Enter);Go(11);}
  else{View(TEXT("Board"));Tap(Map);Go(9);}
 }else if(R.Step==9&&D>.22){
  if(!Check(L.Selection==1&&!L.Confirm,TEXT("select next frame")))return;
  Tap(EKeys::Gamepad_DPad_Left);Go(10);
 }else if(R.Step==10&&D>.21){
  if(!Check(L.Selection==0&&!P.BeaconPick,TEXT("inspection is free")))return;
  Tap(OK,.52f);Go(11);
 }else if(R.Step==11&&D>.25){
  if(!Check(L.Reading&&L.Confirm&&!L.Active()&&P.BeaconPick==int(R.Left),TEXT("held accept cannot sign twice")))return;
  if(!R.Left)View(TEXT("Confirm"));
  Go(12);
 }else if(R.Step==12&&D>.42){
  if(!Check(L.Neutral&&L.Confirm,TEXT("release required")))return;
  Tap(R.Left?EKeys::Enter:OK);Go(13);
 }else if(R.Step==13&&D>.27){
  if(!Check(Site&&L.Signed(F)&&L.Ticket.Stage==R.Floor&&!F.Trek.Pending&&!F.BossPending&&F.Trek.Room==0&&P.Wave==5,
     TEXT("isolated mission or resume")))return;
  if(R.Left){Go(20);return;}
  View(TEXT("Arrival"));Tap(Map);Go(14);
 }else if(R.Step==14&&D>.26){
  if(!Check(F.Menu&&F.Chart&&L.Active(),TEXT("floor map")))return;
  View(TEXT("Floors"));Tap(Back);Go(15);
 }else if(R.Step==15&&D>.31){
  if(!Check(!F.Menu&&!F.Chart,TEXT("close floor map")))return;
  PC->SetControlRotation(FRotator(45,156,0));
  if(!Check(F.Magic.Cast(F,1)&&F.Trek.Wake.Window.Primed==2,TEXT("earned wake primes on a real spell")))return;
  F.Trek.Wake.Dash(F);
  if(!Check(F.Trek.Wake.Window.Active==2&&!F.Trek.Wake.Status(F,0).IsEmpty(),TEXT("expedition wake is active inside mission")))return;
  Go(20);
 }else if(R.Step>=20&&R.Step<58&&(!L.Active()||!Site)){
  Fail(TEXT("site lost"));return;
 }else if(R.Step==20&&D>.24){
  if(!Check(L.Signed(F)&&L.Ticket.Stage==R.Floor&&L.Puzzle.Floor==R.Floor,TEXT("correct floor bound")))return;
  Stand(Site->Landing[R.Floor],Site->Goal[R.Floor]);
  Go(21);
 }else if(R.Step==21){
  if(L.Sent&&D>.59&&R.Stage!=R.Floor){
   R.Stage=R.Floor;View(FString::Printf(TEXT("Guard%d"),R.Floor));R.Beat=T+.27f;
  }
  if(T>R.Beat&&R.Stage==R.Floor){
   for(int I=F.Bots.Num()-1;I>=0;--I){
    if(!Check(!F.Bots[I].Boss()&&F.Bots[I].VaultGuard>=0&&FMath::Abs(F.Bots[I].Pos.Z-Site->Goal[R.Floor].Z)<260.,
       TEXT("roster guard on correct floor")))return;
    F.Damage(I,1000000.f,true);
   }
  }
  if(L.Secured==SignalRiddle::Forces(R.Floor,false)){Go(22);return;}
 }else if(R.Step==22&&D>.25){
  if(!Check(F.Bots.IsEmpty()&&L.Puzzle.Cursor==0&&!F.Clear&&!F.BossPending,TEXT("sentries unlock resonators")))return;
  Stand(Site->Secret[R.Floor],Site->Goal[R.Floor]);Go(23);
 }else if(R.Step==23&&D>.32){
  if(!Check(P.BeaconSecrets==(2<<(R.Floor))-1,TEXT("real chart contact")))return;
  View(FString::Printf(TEXT("Chart%d"),R.Floor));
  Stand(Site->Landing[R.Floor],Site->Goal[R.Floor]);Go(24);
 }else if(R.Step==24&&D>.33){
  if(!Check(Sight(L.Puzzle.Target()),TEXT("visible receiver and dynamic lamp")))return;
  View(FString::Printf(TEXT("Code%d"),R.Floor));
  if(R.Floor==0)Go(25);else if(R.Floor==1)Go(27);else Go(30);
 }else if(R.Step==25&&D>.22){
  Sight((L.Puzzle.Target()+1)%3);Pull();Go(26);
 }else if(R.Step==26&&D>.21){
  if(!Check(L.Puzzle.Reply==SignalRiddle::EReply::Different&&L.Puzzle.Cursor==0&&F.Ammo<R.Before,TEXT("wrong input retains progress")))return;
  Go(30);
 }else if(R.Step==27&&L.Puzzle.Clock>L.Puzzle.Duration()+.21f&&L.Puzzle.Clock<L.Puzzle.Period()-.22f){
  Sight(L.Puzzle.Target());Pull();Go(28);
 }else if(R.Step==28&&D>.22){
  if(!Check(L.Puzzle.Reply==SignalRiddle::EReply::OffBeat&&L.Puzzle.Cursor==0&&F.Ammo<R.Before,TEXT("mistimed shot stays recoverable")))return;
  Go(30);
 }else if(R.Step==30){
  if(!Sight(L.Puzzle.Target())){Fail(TEXT("lost glyph"));return;}
  if(!L.Puzzle.Listening()||F.Fire>0||F.Reload>0||T-R.Stamp<.45f||
    (R.Floor>0&&L.Puzzle.Clock>L.Puzzle.Duration()-.19f))return;
  R.Cast=L.Puzzle.Cursor;
  Pull();Go(31);
 }else if(R.Step==31&&D>.20){
  if(!Check(F.Ammo<R.Before&&L.Puzzle.Cursor==R.Cast+1&&L.FloorHits==R.Cast+1,TEXT("one real trigger earns one note")))return;
  R.Hit++;
  if(L.Puzzle.Live())Go(30);else Go(32);
 }else if(R.Step==32&&D>.61){
  ++R.Floor;
  if(!Check(P.BeaconStep==R.Floor&&L.Ticket.Stage==R.Floor,TEXT("banked exact checkpoint")))return;
  if(R.Floor==1){Tap(Map);Go(40);}
  else if(R.Floor==2){F.HP=0;Go(48);}
  else Go(50);
 }else if(R.Step==40&&D>.29){
  if(!Check(F.Chart&&F.Menu,TEXT("pause on map")))return;
  Tap(Pick);Go(80);
 }else if(R.Step==48&&D>.32){
  if(!Check(F.Dead&&P.BeaconStep==2&&P.BeaconSecrets==3,TEXT("death keeps charts and deck")))return;
  View(TEXT("Death"));Go(49);
 }else if(R.Step==49&&D>2.85){
  if(!Check(!F.Dead&&L.Signed(F)&&L.Ticket.Stage==2&&P.BeaconSecrets==3&&F.HP>0,TEXT("retry latest landing")))return;
  R.Fallen=true;Go(20);
 }else if(R.Step==80&&D>.38){
  if(!Check(!Site&&!L.Active()&&BeaconBook::ValidTrip(P)&&F.Trek.Choosing(F)&&P.Wave==5&&P.BeaconSecrets==1,
       TEXT("leave preserves the junction and chart")))return;
  R.Left=true;Go(6);
 }

 if(R.Step==50&&D>.32){
  if(!Check(L.Ticket.Stage==3&&F.HasBoss&&P.BeaconSecrets==7&&F.Bots.IsEmpty(),TEXT("top deck begins with a grace period")))return;
  Stand(Site->Boss-FVector(700,0,0),Site->Boss+FVector(0,0,80));
  Go(51);
 }else if(R.Step==51&&F.Bots.Num()&&D>1.4f){
  if(!Check(F.Bots.Num()==1&&F.Bots[0].Type==33&&F.Bots[0].CrownFight.IsValid()&&F.Bots[0].CrownFight->Keeper,
     TEXT("Palinor uses dedicated encounter")))return;
  View(TEXT("Keeper"));R.Last=L.Ticket;Go(52);
 }else if(R.Step==52&&D>.22){
  if(!F.Bots.Num()){Fail(TEXT("keeper fell too early"));return;}
  auto& B=F.Bots[0];auto& State=*B.CrownFight;
  auto& C=State.Beat;
  if(C.Play!=SummitDuel::EPlay::Tell||C.U()<.16f)return;
  if(!Check(C.Stage==R.Phase&&State.Signals>=R.Phase+1,TEXT("readable warning before strike")))return;
  F.Damage(0,1.e9f,true);
  if(!Check(F.Bots.Num()==1&&B.HP>0&&C.Stage==R.Phase,TEXT("overpowered strike cannot skip phase")))return;
  View(FString::Printf(TEXT("Verse%d"),R.Phase));
  Go(53);
 }else if(R.Step==53&&D>.23){
  if(R.Phase!=1){
   if(!Check(SummitCombat::Cut(F,F.Bots[0],1)&&!SummitCombat::Cut(F,F.Bots[0],1)&&
    SummitCombat::Cut(F,F.Bots[0],2),TEXT("individual bell masks")))return;
   R.Bells+=2;
  }
  Go(54);
 }else if(R.Step==54){
  if(!F.Bots.Num()){Fail(TEXT("keeper absent"));return;}
  const auto& State=*F.Bots[0].CrownFight;
  if(State.Beat.Play!=SummitDuel::EPlay::Open||State.Beat.U()<.09f)return;
  if(!Check(State.Verses==R.Phase+1&&State.Beat.CutOpen==(R.Phase!=1),TEXT("phase actually resolved")))return;
  View(FString::Printf(TEXT("Expose%d"),R.Phase));Go(55);
 }else if(R.Step==55&&D>.26){
  if(!F.Bots.Num()){Fail(TEXT("missing target"));return;}
  F.Damage(0,1.e9f,true);++R.Phase;
  Go(R.Phase<3?52:56);
 }else if(R.Step==56&&D>.44){
  if(!Check(F.Bots.IsEmpty()&&L.Secured==1&&!L.Won&&P.BeaconIssued==0&&P.BeaconStep==3&&!F.Clear,
    TEXT("keeper down is not automatic payment")))return;
  View(TEXT("Claim"));Stand(Site->Escape,Site->Glass);Go(57);
 }else if(R.Step==57&&D>.66){
  if(!Check(F.Clear&&L.Won&&L.Reward.Gun==415&&L.Reward.NewFrame&&L.Reward.NewRank&&
   P.Owned.Contains(415)&&BeaconBook::Mastered(P,0)&&BeaconBook::Worn(P,415)&&P.Rarity(415)==11&&P.BeaconPick==0&&
   P.BeaconClears[0]==1,TEXT("earned upgrade installed on owned weapon")))return;
  if(!Check(F.ToastTime<=0&&L.Task()==TEXT("Voyage complete")&&L.Progress()==TEXT("Frame collected")&&
    L.Direction(F)==TEXT("Returning to junction"),TEXT("collection closes claim prompts")))return;
  BeaconBook::FReceipt Dupe;
  if(!Check(!FLightkeeper::Pay(P,R.Last,Dupe)&&P.BeaconClears[0]==1,TEXT("old receipt rejected")))return;
  View(TEXT("Award"));Go(58);
 }else if(R.Step==58&&D>5.43){
  if(!Check(!L.Active()&&!Site&&P.Wave==5&&F.Trek.Choosing(F)&&!P.TrekHall&&P.TrekPaid==1&&P.CacheMask==R.Pin&&
   P.LastRewardedBossWave==R.Normal&&P.EliteRewardWave==R.Elite&&P.BossKills==R.Champ,TEXT("all regular expedition progress preserved")))return;
  Tap(Route);Go(81);
 }else if(R.Step==81&&D>.25){Tap(Signal);Go(82);}
 else if(R.Step==82&&D>.31){
  if(!Check(L.Reading&&L.Selection==1&&P.BeaconIssued==1,TEXT("next uncollected frame suggested")))return;
  Tap(EKeys::Gamepad_DPad_Left);Go(83);
 }else if(R.Step==83&&D>.23){
  View(TEXT("Owned"));Tap(EKeys::Gamepad_FaceButton_Left);Go(84);
 }else if(R.Step==84&&D>.26){
  if(!Check(!BeaconBook::Worn(P,415)&&BeaconBook::Has(P,0)&&BeaconBook::Mastered(P,0),
    TEXT("removing frame retains ownership")))return;
  Tap(EKeys::R);Go(85);
 }else if(R.Step==85&&D>.26){
  if(!Check(BeaconBook::Worn(P,415),TEXT("restore the earned frame")))return;
  Tap(Pick);Go(86);
 }else if(R.Step==86&&D>.29){
  if(!Check(L.Grade==1&&!P.BeaconPick&&R.Fallen&&R.Left&&R.Hit==9&&R.Requests==11&&R.Bells==4,
     TEXT("veteran preview and complete action count")))return;
  View(TEXT("Veteran"));Go(87);
 }else if(R.Step==87&&D>.32){
  R.Done=true;
  UE_LOG(LogTemp,Display,TEXT("BeaconGame complete PASS triggers=%d notes=%d bells=%d phases=%d views=%d tests=%d"),
       R.Requests,R.Hit,R.Bells,R.Phase,R.Views,R.Tested);
  FPlatformMisc::RequestExit(false);
 }
}
#endif
