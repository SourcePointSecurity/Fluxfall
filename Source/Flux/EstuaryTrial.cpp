#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "BasinPlan.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"

// Movement between wards, guard damage and phase skips are fixtures. The
// Atlas, exit, pin, aim, projectile, checkpoint, retry, physical pickups,
// Guardian binding and reward all exercise production code. BasinViews
// separately walks a simulated controller up both elevation transitions.
void FluxEstuaryTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Player;TWeakObjectPtr<UFluxSave> Profile;
  int Step=0,Views=0,Tested=0,Ward=0,Before=0,Requests=0,Goal=0,Visits=0,Kill=0;
  int Elite=0,Normal=0,Champ=0,Pin=0,Focus=0,Guards=0,Open=0;
  bool Done=false,Left=false,Fallen=false;
  FKey Press;
  float Since=0,Release=0,Trigger=0,Aim=0;
  EstuaryBook::FTicket Last;
 };
 static FRun R;
 if(Previous<=0||R.Player.Get()!=&F){R=FRun{};R.Player=&F;R.Profile=F.P.Get();}
 const float T=F.Clock;
 if(R.Done||T<.085f)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& L=F.Estuary;
 auto Fail=[&](const TCHAR* Cause){
  F.TrialFail=R.Done=true;
  UE_LOG(LogTemp,Error,TEXT("EstuaryPlay FAIL %s step=%d time=%.3f ward=%d area=%d sent=%d down=%d round=%d shots=%d yaw=%.2f"),
    Cause,R.Step,T,R.Ward,L.Area,L.Count,L.Defeated,L.Done,L.Signal,F.GetControlRotation().Yaw);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool Good,const TCHAR* What){
  if(Good){++R.Tested;UE_LOG(LogTemp,Display,TEXT("EstuaryPlay OK %d %s"),R.Tested,What);}
  else Fail(What);
  return Good;
 };
 const float D=T-R.Since;
 if(!PC||!F.Test||!F.TrialMode||!F.P||R.Profile.Get()!=F.P.Get()||F.TrialFail||F.Practice||F.Proof.Active||F.Story||T>168||D>16||
   !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxEstuaryPlay"))){
  Fail(TEXT("isolated trial or timeout"));return;
 }
 auto& P=*F.P;
 const auto* Site=BasinPlan::Read(F.GetWorld());
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto View=[&](const FString& Name){
  if(!Capture)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Fail(TEXT("capture spacing"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Estuary"))+Name+TEXT(".png")),false,false);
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
 const FKey Route=EKeys::Gamepad_Special_Right,Desk=EKeys::Gamepad_FaceButton_Left;
 const FKey Map=EKeys::Gamepad_DPad_Right,Pick=EKeys::Gamepad_FaceButton_Top;
 if(!F.Dead&&R.Step!=52)F.Evade=10;
 auto Preserved=[&](){
  return P.Wave==1&&!P.TrekLane&&!P.TrekHall&&!P.TrekPaid&&P.LastRewardedBossWave==R.Normal&&
     P.EliteRewardWave==R.Elite&&P.BossKills==R.Champ&&P.CacheMask==R.Pin;
 };
 if(R.Step==0){
  P.JourneyId=1;P.Wave=1;P.Level=1;P.CampaignSeed=F.Seed=757;P.Owned={0,1};P.Equipped=0;
  P.PeakAt=P.CacheWave=P.TrekLane=P.TrekHall=P.TrekSeals=P.TrekPaid=0;
  P.EstuaryCycle=P.EstuaryPaid=P.EstuaryGold=P.EstuaryViews=P.EstuaryFinds=0;
  P.EstuaryWins.Reset();P.EstuaryHero.Reset();EstuaryBook::Close(P);
  F.Ready=true;F.Sector();R.Normal=P.LastRewardedBossWave;R.Elite=P.EliteRewardWave;
  R.Champ=P.BossKills;R.Pin=P.CacheMask;Go(1);
 }else if(R.Step==1&&D>.31f){
  if(!Check(Preserved()&&F.Trek.Choosing(F)&&!Site&&!L.Active(),TEXT("original junction and Expedition checkpoint")))return;
  Tap(R.Left?EKeys::M:Route);Go(2);
 }else if(R.Step==2&&D>.26f){
  if(!Check(F.Trek.Routes.Open&&F.Trek.Routes.Focus.Neutral,TEXT("atlas ready")))return;
  if(R.Visits++==0)View(TEXT("Atlas"));
  Tap(R.Left?EKeys::R:Desk);Go(3);
 }else if(R.Step==3&&D>.26f){
  if(!Check(L.Neutral&&L.Board&&!F.Trek.Routes.Open&&!L.Active(),TEXT("Estuary board")))return;
  if(P.EstuaryPaid==7){
   View(TEXT("Finish"));Tap(Pick,.7f);Go(70);
  }else if(R.Left){
   if(!Check(L.Select==1&&L.Offer[1]==P.EstuaryGun&&P.EstuaryParcel==2,TEXT("stored chest exact pinned offer")))return;
   View(TEXT("Saved"));Tap(EKeys::Enter);Go(7);
  }else if(R.Visits==1){
   if(!Check(L.Select==0&&!P.EstuaryPaid&&P.EstuaryCycle==1,TEXT("starts in first ward")))return;
   if(!Check(L.Offer[0]>=0&&L.Offer[1]>=0&&L.Offer[2]>=0&&L.Offer[0]!=L.Offer[1]&&
      L.Offer[0]!=L.Offer[2]&&L.Offer[1]!=L.Offer[2],TEXT("three distinct starting rewards")))return;
   View(TEXT("Board"));Tap(Map);Go(4);
  }else{Tap(OK,.48f);Go(7);}
 }else if(R.Step==4&&D>.24f){
  if(!Check(L.Select==1&&!P.EstuaryPaid,TEXT("board pin has no cost")))return;
  View(TEXT("Choice"));Tap(Pick);Go(5);
 }else if(R.Step==5&&D>.24f){
  if(!Check(P.EstuaryCycle==1&&L.Board&&L.Notice>0,TEXT("early reset blocked")))return;
  Tap(Back);Go(6);
 }else if(R.Step==6&&D>.25f){
  if(!Check(!L.Board&&F.Trek.Routes.Open&&!P.EstuaryPaid,TEXT("back to route atlas")))return;
  Tap(Back);Go(1);
 }else if(R.Step==7&&D>.66f){
  if(!Check(Site&&L.Active()&&L.Legal(F)&&!F.HasBoss&&!F.BossPending&&!F.Trek.Pending&&
    !F.Trek.Room&&!F.Left&&!F.Bots.Num()&&Preserved(),TEXT("isolated free roam")))return;
  if(R.Left){
   if(!Check(L.Chest&&L.Area==1&&L.Hard()&&L.Ticket.Cash(P),TEXT("resume bypasses settled fight")))return;
   Go(44);
  }else{View(TEXT("Arrival"));Tap(Map);Go(8);}
 }else if(R.Step==8&&D>.29f){
  if(!Check(F.Menu&&F.Chart&&L.Active()&&L.Area==-1,TEXT("regional map")))return;
  View(TEXT("Map"));Tap(EKeys::Gamepad_RightShoulder);Go(9);
 }else if(R.Step==9&&D>.25f){
  if(!Check(L.Select==1&&L.Path.Legs.Num()>=2,TEXT("high ward can be pinned and reached")))return;
  View(TEXT("Pin"));Tap(Back);Go(10);
 }else if(R.Step==10&&D>.26f){
  if(!Check(!F.Menu&&!F.Chart&&!F.Clear,TEXT("escape the map without travel")))return;
  Go(11);
 }else if(R.Step>=11&&R.Step<60&&(!L.Active()||!Site)){
  Fail(TEXT("region lost during trial"));
 }else if(R.Step==11&&D>.18f){
  const auto& W=Site->Ward[R.Ward];
  Stand(W.Start,W.Goal[0]);Go(12);
 }else if(R.Step==12&&D>.39f){
  if(!Check(L.Area<0&&F.Bots.IsEmpty(),TEXT("walking through the local pad never commits")))return;
  R.Focus=EstuaryBook::Focus(P,R.Ward);
  R.Aim=T+1.06f;Go(13);
 }else if(R.Step==13&&D>1.36f){
  if(!Check(!F.Clear&&L.Area==R.Ward&&!L.Hard()&&L.Count==2&&F.Bots.Num()==2&&
    L.Ticket.Id==R.Focus&&L.Ticket.Match(P),TEXT("held left trigger commits the local ward")))return;
  R.Last=L.Ticket;
  View(FString::Printf(TEXT("Start%d"),R.Ward));
  if(R.Ward==1){Stand(Site->Ward[1].Risk,Site->Ward[1].Start);Go(14);}else Go(15);
 }else if(R.Step==14&&D>.36f){
  if(!Check(L.Hard()&&L.Count==3&&F.Bots.Num()==3,TEXT("heroic pad adds a wild guard")))return;
  View(TEXT("Heroic"));Go(15);
 }else if(R.Step==15&&D>.23f){
  Stand(Site->Secret[R.Ward*2],Site->Ward[R.Ward].Elite);Go(16);
 }else if(R.Step==16&&D>.3f){
  if(!Check((P.EstuaryFinds&(1<<(2*R.Ward)))!=0,TEXT("first specimen")))return;
  Stand(Site->Secret[R.Ward*2+1],Site->Ward[R.Ward].Start);Go(17);
 }else if(R.Step==17&&D>.3f){
  if(!Check((P.EstuaryFinds&(1<<(2*R.Ward+1)))!=0,TEXT("second specimen")))return;
  Stand(Site->Vista[R.Ward],Site->Ward[R.Ward].Start);Go(18);
 }else if(R.Step==18&&D>.49f){
  if(!Check(EstuaryBook::Album(P,R.Ward),TEXT("complete survey via physical contact")))return;
  View(FString::Printf(TEXT("Vista%d"),R.Ward));R.Goal=0;Go(20);
 }
 if(R.Step==60&&D>.34f){
  if(!Check(!L.Active()&&!Site&&F.Trek.Choosing(F)&&Preserved(),TEXT("left without altering keep")))return;
  Go(1);return;
 }
 if(R.Step==70&&D>.91f){
  if(!Check(P.EstuaryCycle==2&&P.EstuaryGold==0&&P.EstuaryPaid==0&&P.EstuaryFinds==63&&
   P.EstuaryViews==7&&L.Board&&R.Fallen&&R.Left&&R.Guards==21&&R.Open==3&&R.Requests==3&&Preserved(),
    TEXT("held reroll grants only one fresh circuit")))return;
  View(TEXT("Next"));Go(71);return;
 }
 if(R.Step==71&&D>.33f){
  R.Done=true;
  UE_LOG(LogTemp,Display,TEXT("EstuaryPlay complete PASS guards=%d guardians=%d coils=%d shots=%d checks=%d"),
   R.Guards,R.Open,R.Requests,R.Views,R.Tested);
  FPlatformMisc::RequestExit(false);return;
 }
 if(!Site||R.Done)return;
 const auto& W=Site->Ward[R.Ward];
 if(R.Step==20&&D>.24f){
  if(!Check(L.Done==R.Goal&&!L.Guardian&&!F.Clear&&F.Bots.Num()>=2,TEXT("guards before each goal")))return;
  for(int I=F.Bots.Num()-1;I>=0;--I){
   if(!Check(!F.Bots[I].Boss()&&F.Bots[I].VaultGuard>=0,TEXT("ward guard tag")))return;
   F.Damage(I,1.e6f,true);++R.Guards;
  }
  if(!Check(F.Bots.IsEmpty()&&L.Defeated==L.Count,TEXT("guard clear never skips goal")))return;
  if(R.Ward!=2)Stand(W.Goal[R.Goal],W.Elite);
  else{
   const auto Goal=W.Goal[R.Goal];
   Stand(Goal+FVector(-441,0,0),Goal+FVector(0,0,20));
  }
  Go(21);
 }else if(R.Step==21&&D>.35f){
  if(R.Ward==0){
   if(!Check(L.Charge>.12f&&L.Done==R.Goal,TEXT("rain charge is sustained")))return;
   if(!R.Goal)View(TEXT("Rain"));
  }else if(R.Ward==1){
   if(!Check(L.Done==R.Goal+1&&L.Combo>0&&F.DashCD<=0,TEXT("pollen and dash refreshed")))return;
   if(!R.Goal)View(TEXT("Pollen"));
  }else{
   if(!Check(L.Signal==R.Goal&&L.Done==R.Goal&&F.Ammo>0,TEXT("only a shot can trigger a coil")))return;
   PC->SetControlRotation((W.Goal[R.Goal]+FVector(0,0,170)-F.Eye->GetComponentLocation()).Rotation());
   Go(22);return;
  }
  Go(23);
 }else if(R.Step==22&&D>.24f){
  if(!R.Goal)View(TEXT("Coil"));
  PC->SetControlRotation((W.Goal[R.Goal]+FVector(0,0,170)-F.Eye->GetComponentLocation()).Rotation());
  R.Before=F.Ammo;R.Trigger=T+.061f;++R.Requests;
  Axis(EKeys::Gamepad_RightTriggerAxis,1.f);Go(23);
 }else if(R.Step==23&&D>.32f&&L.Done==R.Goal+1){
  if(R.Ward==2&&!Check(F.Ammo<R.Before&&L.Signal==R.Goal+1,TEXT("one controller burst one active coil")))return;
  if(++R.Goal<3)Go(20);
  else{
   const FVector StandAt=W.Elite+(W.Start-W.Elite).GetSafeNormal2D()*930.;
   Stand(StandAt,W.Elite+FVector(0,0,34));Go(24);
  }
 }else if(R.Step==24&&D>.37f){
  if(!Check(L.Guardian&&F.Bots.Num()==1&&F.Bots[0].Type==33+R.Ward&&!F.HasBoss&&!F.BossPending,TEXT("correct district guardian")))return;
  const auto& B=F.Bots[0];
  if(!Check(B.CrownRig.IsValid()&&B.CrownRig->Part[1]&&B.CrownFight.IsValid()&&
    B.CrownFight->Estuary&&B.CrownFight->Grown&&B.Core==nullptr&&B.CrownFight->Beat.Level==(R.Ward==1?2:0),
    TEXT("dedicated shell and exposed core")))return;
  View(FString::Printf(TEXT("Guardian%d"),R.Ward));Go(25);
 }else if(R.Step==25&&D>.24f){
  if(!F.Bots.Num()){Fail(TEXT("guardian missing"));return;}
  const auto& Beat=F.Bots[0].CrownFight->Beat;
  if(!Beat.Lit()||Beat.U()<.29f)return;
  View(FString::Printf(TEXT("Threat%d"),R.Ward));
  Go(26);
 }else if(R.Step==26&&D>.105f){
  auto& B=F.Bots[0];
  auto& C=B.CrownFight->Beat;
  const int Mask=C.Lit();
  if(!Check(Mask!=0,TEXT("interrupt window")))return;
  for(int J:{1,2})if((Mask&J)&&!Check(SummitCombat::Cut(F,B,J)&&!SummitCombat::Cut(F,B,J),TEXT("single credit per relay")))return;
  if(!Check(C.CutOpen&&C.Play==SummitDuel::EPlay::Open,TEXT("vulnerable after interrupt")))return;
  ++R.Open;R.Kill=0;Go(27);
 }else if(R.Step==27&&D>.19f){
  View(FString::Printf(TEXT("Expose%d"),R.Ward));Go(28);
 }else if(R.Step==28&&D>.26f){
  if(!F.Bots.Num()||++R.Kill>5){Fail(TEXT("guardian phase fixture"));return;}
  F.Damage(0,1.e9f,true);
  if(F.Bots.Num()&&R.Kill<3)Go(28);
  else Go(30);
 }else if(R.Step==30&&D>.29f){
  if(!Check(L.Chest&&!L.Guardian&&!F.Bots.Num()&&Preserved()&&R.Last.Cash(P)&&R.Kill==3&&
   EstuaryBook::Victories(P,R.Ward)==0&&!F.Clear,TEXT("saved chest after three actual damage phases")))return;
  Stand(W.Chest+FVector(560,0,0),W.Chest+FVector(0,0,-29));
  Go(31);
 }else if(R.Step==31&&D>.45f){
  View(FString::Printf(TEXT("Chest%d"),R.Ward));
  if(!R.Ward&&!R.Fallen){F.HP=0;Go(52);}
  else if(R.Ward==1&&!R.Left){Tap(Map);Go(53);}
  else Go(44);
 }else if(R.Step==52&&D>.39f){
  if(!Check(F.Dead&&R.Last.Cash(P),TEXT("chest survives player loss")))return;
  R.Fallen=true;View(TEXT("Retry"));Go(54);
 }else if(R.Step==54&&D>2.87f){
  if(!Check(F.HP>0&&L.Active()&&L.Chest&&L.Area==0&&R.Last.Cash(P)&&!F.Dead&&F.Bots.IsEmpty(),TEXT("automatic retry restores the reward")))return;
  Go(44);
 }else if(R.Step==53&&D>.29f){
  if(!Check(F.Menu&&F.Chart&&L.Chest,TEXT("check unopened chest on map")))return;
  View(TEXT("Receipt"));R.Left=true;Tap(Pick);Go(60);
 }else if(R.Step==44&&D>.32f){
  if(!Check(R.Last.Cash(P)&&P.EstuaryPlus==int(R.Ward==1),TEXT("exact difficulty at collection")))return;
  R.Before=P.GunXP[R.Focus];
  Stand(W.Chest,W.Start);Go(45);
 }else if(R.Step==45&&D>.49f){
  EstuaryBook::FAward Dupe;
  if(!Check(!F.Clear&&!L.Chest&&L.Area<0&&!P.EstuaryParcel&&L.Last.Gun==R.Focus&&P.Owned.Contains(R.Focus)&&L.Last.Special&&
    P.GunXP[R.Focus]==R.Before+L.Last.WeaponXP&&!FEstuaryTravel::Pay(P,R.Last,Dupe)&&P.EstuaryPaid==(2<<R.Ward)-1&&
    EstuaryBook::Victories(P,R.Ward)==1&&Preserved(),TEXT("no double claim, weapon acquired, free roam resumes")))return;
  View(FString::Printf(TEXT("Paid%d"),R.Ward));
  if(R.Ward<2){++R.Ward;Go(11);}
  else{Tap(Map);Go(46);}
 }else if(R.Step==46&&D>.28f){
  if(!Check(F.Menu&&F.Chart&&P.EstuaryGold==2&&P.EstuaryPaid==7&&P.EstuaryFinds==63&&P.EstuaryViews==7,TEXT("circuit complete")))return;
  View(TEXT("All"));Tap(Pick);Go(60);
 }
}
#endif
