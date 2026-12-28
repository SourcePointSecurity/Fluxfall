#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "AuroraBook.h"
#include "VaultPlan.h"
#include "VaultRecall.h"
#include "VaultWorks.h"
#include "SummitPlan.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// The environment trial separately walks the gallery ramps. This integration
// replay places a disposable operator at each interaction, drives the actual
// pad and lets character movement establish grounded contact. Accelerated
// damage resolves the fights. Do not simulate progressing a real save.
void FluxDungeonReplay(AField& F,float Previous)
{
 using D=FDungeonTrail;
 struct FReplay{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  int Stage=0,Pass=0,Room=0,Shots=0,Checks=0,Before=0,StartMask=0,Prior=0,Elite=0,Champ=0;
  int Views=0,Key=-1,Guard=-1;
  bool Done=false,Fresh=true;
  FKey Press;
  float Begin=0,Release=0;
  AuroraRoute::FVisit Ticket;
 };
 static FReplay R;
 if(Previous<=0||R.Owner.Get()!=&F){R=FReplay{};R.Owner=&F;R.Profile=F.P.Get();}
 const float T=F.Clock;
 if(R.Done||T<.08f)return;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Finish=[&](bool Success){
  R.Done=true;
  if(Success&&!F.TrialFail){
   UE_LOG(LogTemp,Display,TEXT("DungeonReplay complete PASS clears=%d chambers=%d checks=%d views=%d"),R.Pass,R.Views,R.Checks,R.Shots);
  }else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("DungeonReplay complete FAIL pass=%d room=%d stage=%d time=%.2f checks=%d views=%d"),
       R.Pass,R.Room,R.Stage,T,R.Checks,R.Shots);
  }
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.TrialFail||F.Proof.Active||F.Practice||!F.P||F.Story||R.Profile.Get()!=F.P.Get()||
  !FParse::Param(FCommandLine::Get(),TEXT("FluxDungeonReplay"))||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||
  T>116.f||T-R.Begin>8.f){Finish(false);return;}
 auto& P=*F.P;
 auto& S=F.Dungeon;
 const int Z=R.Pass==3?0:R.Pass;
 const auto* Room=VaultPlan::Get(F.GetWorld());
 const auto* State=D::Checkpoint(P,Z);
 auto Check=[&](bool OK,const TCHAR* What){
  ++R.Checks;
  if(OK){UE_LOG(LogTemp,Display,TEXT("DungeonReplay OK %s"),What);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("DungeonReplay FAIL %s pass=%d stage=%d room=%d live=%d zone=%d t=%.2f keys=%d foes=%d aim=%d hold=%.2f at=%.0f %.0f %.0f"),
    What,R.Pass,R.Stage,R.Room,int(S.Active()),S.Visit.Zone,T,State?State->Keys:-1,State?State->Foes:-1,int(S.Sight),
    S.Hold.Time,F.GetActorLocation().X,F.GetActorLocation().Y,F.GetActorLocation().Z);
  }
  return OK;
 };
 auto View=[&](FString Name){
  if(!Gallery)return;
  if(!Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("separate image request")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
  ++R.Shots;
 };
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](FKey K,bool Down){PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));};
 if(R.Press.IsValid()&&T>=R.Release){Key(R.Press,false);R.Press=FKey();}
 auto Tap=[&](FKey K){
  if(R.Press.IsValid())Key(R.Press,false);
  R.Press=K;R.Release=T+.071f;Key(K,true);
 };
 auto Stick=[&](FKey K,float Value){
  PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,Value,T-Previous,1,FPlatformTime::Cycles64()));
 };
 const float Elapsed=T-R.Begin;
 const bool Enter=R.Fresh;R.Fresh=false;
 auto Go=[&](int Stage){R.Stage=Stage;R.Begin=T;R.Fresh=true;};
 auto Stand=[&](FVector Spot,FVector Look){
  F.SetActorLocation(Spot+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  F.GetCharacterMovement()->StopMovementImmediately();
  PC->SetControlRotation((Look-Spot).Rotation());
 };
 const bool Initial=R.Pass==0&&R.Room==0;
 // The confirm is processed by the next input tick. Keep the selection
 // alive through that frame and require the actual checkpoint by 0.30s.
 const bool VisitStage=R.Stage>=10&&R.Stage<70&&R.Stage!=33&&R.Stage!=34&&
    (R.Stage!=36||Elapsed>.30f);
 if(VisitStage&&(!State||!Room||!S.Active()||S.Visit.Zone!=Z||S.Visit.Room!=R.Room)){
  Check(false,TEXT("room and checkpoint agree"));Finish(false);return;
 }
 F.Evade=15.f;F.Spawn=100.f;
 if(R.Stage==0){
  P.JourneyId=1;P.Wave=1;P.Level=1;P.Equipped=0;P.Owned={0,1};
  P.PeakWins.Reset();P.PeakStars.Reset();P.PeakCrest=0;
  P.DungeonReceipts.Reset();P.DungeonStops.Reset();P.DungeonAscended=0;
  P.TrekLane=P.TrekHall=P.TrekSeals=P.TrekPaid=0;
  F.Ready=true;F.Sector();
  R.StartMask=P.CacheMask;R.Prior=P.LastRewardedBossWave;R.Elite=P.EliteRewardWave;R.Champ=P.BossKills;
  Go(1);
 }else if(R.Stage==1&&Elapsed>.25f){
  Check(F.Trek.Choosing(F)&&P.Wave==1&&!S.Active()&&!P.PeakAt&&!P.TrekPaid,TEXT("unsigned junction unaffected"));
  if(R.Pass==4){
   Check(!F.TrialFail&&P.DungeonStage(0)==2&&P.DungeonStage(1)==1&&P.DungeonStage(2)==1&&R.Views==12,
     TEXT("three weapons and one upgraded trait"));
   Finish(!F.TrialFail);return;
  }
  Tap(R.Pass==2?EKeys::V:EKeys::Gamepad_Special_Left);Go(2);
 }else if(R.Stage==2&&Elapsed>.22f){
  Check(S.Open&&F.Trek.Choosing(F)&&!F.Summit.Open&&S.Row==Z,TEXT("board suggests the next accessible route"));
  if(R.Pass==0&&R.Views==0){
   View(TEXT("DungeonRoutes"));Tap(EKeys::Gamepad_DPad_Left);Go(3);
  }else if(R.Pass==3){Tap(EKeys::Gamepad_DPad_Up);Go(6);}
  else Go(7);
 }else if(R.Stage==3&&Elapsed>.21f){
  Check(S.Row==2,TEXT("direction wraps to locked third card"));Tap(EKeys::Gamepad_FaceButton_Bottom);Go(4);
 }else if(R.Stage==4&&Elapsed>.21f){
  Check(S.Open&&!D::Checkpoint(P,2),TEXT("locked route cannot spend an attempt"));
  Tap(EKeys::Gamepad_DPad_Right);Go(5);
 }else if(R.Stage==5&&Elapsed>.21f){
  Check(S.Row==0,TEXT("return to first destination"));Go(7);
 }else if(R.Stage==6&&Elapsed>.2f){
  Check(S.Risk==1,TEXT("veteran after first victory"));View(TEXT("DungeonVeteran"));
  Tap(EKeys::Gamepad_FaceButton_Top);Go(8);
 }else if(R.Stage==8&&Elapsed>.2f){
  Check(S.Honours,TEXT("view earned marks"));View(TEXT("DungeonHonours"));
  Tap(EKeys::Gamepad_FaceButton_Top);Go(7);
 }else if(R.Stage==7&&Elapsed>.25f){
  if(R.Pass==1&&R.Room==0)View(TEXT("DungeonBore"));
  if(R.Pass==2&&R.Room==0)View(TEXT("DungeonLocks"));
  Tap(R.Pass==2?EKeys::Enter:EKeys::Gamepad_FaceButton_Bottom);Go(9);
 }else if(R.Stage==9&&Elapsed>.29f){
  if(!Check(Room&&State&&S.Active()&&Room->Dungeon==Z&&Room->Room==R.Room&&S.Visit.Risk==int(R.Pass==3),
   TEXT("right chamber and difficulty")))return;
  Check(F.HasBoss==(R.Room==2)&&!F.BossPending&&F.Supplies.IsEmpty()&&!P.TrekLane&&S.Venue()==Z*3+R.Room,
   TEXT("no main encounter, relic or cache bleed"));
  Check(F.Bots.Num()==(R.Room==2?1:2),TEXT("only the correct guardians"));
  R.Ticket=S.Visit;
  if(Initial&&!R.Views){
   Tap(EKeys::Gamepad_DPad_Right);Go(11);
  }else Go(10);
 }else if(R.Stage==11&&Elapsed>.20f){
  Check(F.Menu&&F.Chart,TEXT("dungeon chart opens"));View(TEXT("DungeonMap"));
  Tap(EKeys::Gamepad_FaceButton_Right);Go(12);
 }else if(R.Stage==12&&Elapsed>.22f){
  Check(!F.Menu&&!F.Chart,TEXT("chart closes"));
  R.Key=(S.Visit.Need(*State)+1)%3;
  Stand(Room->Goal[R.Key],Room->Exit);Go(13);
 }else if(R.Stage==13){
  Stick(EKeys::Gamepad_LeftTriggerAxis,Elapsed<.9f?1.f:0.f);
  if(Elapsed>1.05f){
   Check(!State->Keys&&!F.Clear,TEXT("wrong station harmless"));
   Stand(Room->Goal[S.Visit.Need(*State)],Room->Exit);Go(14);
  }
 }else if(R.Stage==14){
  Stick(EKeys::Gamepad_LeftTriggerAxis,Elapsed<.34f?1.f:0.f);
  if(Elapsed>.55f){
   Check(!State->Keys&&!S.Hold.Time,TEXT("broken hold does not complete"));Go(10);
  }
 }else if(R.Stage==10){
  if(Enter){
   ++R.Views;
   if(R.Pass<3)View(FString::Printf(TEXT("DungeonRoom%d"),S.Venue()));
  }
  if(Elapsed>.19f){
   Stand(Room->Chest,Room->Exit);Go(20);
  }
 }else if(R.Stage==20&&Elapsed>.27f){
  Check((State->Cabinets&(1<<R.Room))!=0,TEXT("chest by grounded approach"));
  // Force a stalled chase with the actual room, pawn and navigation flood.
  // No progress or kill is issued by the recovery. The subsequent fight
  // still needs both tagged sentinels or the stationary court boss.
  F.Nav.Update(F.GetActorLocation());
  int Tags=0;
  const int Prior=F.Doorways.Rescues;
  const int Markers=F.Doorways.Announced;
  FVector Anchor=FVector::ZeroVector;
  for(auto& B:F.Bots)
  {
   if(B.VaultGuard<0)continue;
   if(R.Room!=2)B.Pos=B.Prev=FVector(1480,Tags*520,0);
   const FVector BeforeMove=B.Pos;
   Anchor=BeforeMove;
   ++Tags;
   B.Blocked=4.125f;
   B.Door=DoorPlay::FUnit{};
   // A stale district edge must never be accepted at the end of a warning.
   B.Door.Arrival=FluxSpawn(F.GetWorld(),0);
   B.Door.Warning=.001f;B.Door.Recover=1.25f;
   F.Doorways.Recover(F,B,1.f/60);
   if(!Check(B.Pos.Equals(BeforeMove)&&F.Doorways.Rescues==Prior,TEXT("reject external guard recovery")))return;
  }
  // Step both guards together. Even if one of them has an empty post,
  // its warning already reserves that area before the other one looks.
  for(int N=0;N<128;++N)for(auto& B:F.Bots)
   if(B.VaultGuard>=0&&B.Blocked>2.5f)F.Doorways.Recover(F,B,1.f/60);
  if(!Check(F.Doorways.Rescues==Prior+(R.Room==2?0:Tags)&&F.Doorways.Announced<=Markers+Tags,
      TEXT("one bounded recovery per guard with different posts")))return;
  for(const auto& B:F.Bots)
  {
   if(B.VaultGuard<0)continue;
   if(R.Room==2){
    if(!Check(B.Pos.Equals(Anchor)&&!B.Door.Warning,TEXT("boss anchored")))return;
   }else if(!Check(!B.Blocked&&B.Attack>=1.42f&&F.Nav.Connected(B.Pos)&&
        VaultPlan::FRecall::Member(*Room,B.VaultGuard,B.Pos),TEXT("mobile key rescued within the room")))return;
  }
  if(!Check(Tags==(R.Room==2?1:2)&&!State->Foes,TEXT("recovery cannot pay for a kill")))return;
  R.Before=P.Alloy;
  if(Initial&&R.Views==1){
   F.HP=0;Go(21);
  }else Go(25);
 }else if(R.Stage==21&&Elapsed>.19f){
  Check(F.Dead&&State->Falls==1&&P.Alloy==R.Before,TEXT("one death logged"));
  View(TEXT("DungeonRetry"));F.Wait=.04f;Go(22);
 }else if(R.Stage==22&&Elapsed>.28f){
  Check(!F.Dead&&State->Cabinets==1&&State->Falls==1,TEXT("chest and fall count survive defeat"));
  Stand(Room->Chest,Room->Exit);Go(23);
 }else if(R.Stage==23&&Elapsed>.28f){
  Check(State->Cabinets==1&&P.Alloy==R.Before,TEXT("chest refuses duplicate payout"));Go(25);
 }else if(R.Stage==25){
  R.Key=State->Keys;
  const int Next=S.Visit.Need(*State);
  if(Next<0){Go(30);}
  else{Stand(Room->Goal[Next],Room->Exit);Go(26);}
 }else if(R.Stage==26){
  const bool Link=Elapsed>.12f&&Elapsed<1.02f;
  Stick(EKeys::Gamepad_LeftTriggerAxis,Link?1.f:0.f);
  if(R.Pass<3&&R.Room==1&&R.Key==1&&R.Guard!=R.Pass&&Elapsed>.48f){
   View(FString::Printf(TEXT("DungeonHold%d"),Z));R.Guard=R.Pass;
  }
  if(Elapsed>1.13f){
   if(!Check(State->Keys==R.Key+1,TEXT("only ordered grounded pad link succeeds")))return;
   const auto* Works=VaultPlan::Locate(F.GetWorld());
   Check(Works&&Works->Motion.Linked==S.Visit.Linked(*State)&&Works->Motion.Focus==S.Visit.Need(*State),
    TEXT("physical stations follow shuffled order"));
   Go(25);
  }
 }else if(R.Stage==30&&Elapsed>.12f){
  Check(State->Keys==AuroraRoute::Slots(R.Room)&&!AuroraRoute::Ready(*State),TEXT("guard keys still needed"));
  Check(D::Claim(P,R.Ticket)==INDEX_NONE,TEXT("locked exit refuses a prize"));
  for(int I=F.Bots.Num()-1;I>=0;--I){
   F.Bots[I].HP=8.f;F.Damage(I,100000.f,true);
  }
  Go(31);
 }else if(R.Stage==31&&Elapsed>.25f){
  if(!Check(AuroraRoute::Ready(*State)&&F.Bots.IsEmpty()&&!F.Clear&&!F.Left,TEXT("linger at an open gate")))return;
  if(Initial){
   F.HP=0;Go(32);
  }else Go(35);
 }else if(R.Stage==32&&Elapsed>.18f){
  if(!Check(F.Dead&&State->Falls==2,TEXT("fall at an open door")))return;
  Tap(EKeys::Gamepad_FaceButton_Right);Go(33);
 }else if(R.Stage==33&&Elapsed>.26f){
  Check(F.Trek.Choosing(F)&&!S.Active()&&State&&State->Keys==1&&State->Foes==3&&State->Cabinets==1,
   TEXT("park run during defeat"));
  Tap(EKeys::Gamepad_Special_Left);Go(34);
 }else if(R.Stage==34&&Elapsed>.24f){
  Check(S.Open&&S.Row==0,TEXT("resume suggested from junction"));
  View(TEXT("DungeonResume"));Tap(EKeys::Gamepad_FaceButton_Bottom);Go(36);
 }else if(R.Stage==36&&Elapsed>.30f){
  Check(S.Active()&&State&&State->Foes==3&&F.Bots.IsEmpty()&&State->Cabinets==1&&State->Falls==2,
   TEXT("no guard or cache farming on resume"));Go(35);
 }else if(R.Stage==35){
  if(Enter){
   Stand(Room->Exit-FVector(445,0,0),Room->Exit);
   F.Evade=10.f;
  }
  if(Elapsed>.22f){
   // Walk through the boundary with controller movement. No direct call
   // to travel, claim or the gate timer participates in this transition.
   Stick(EKeys::Gamepad_LeftY,1.f);Go(70);
  }
 }else if(R.Stage==70){
  Stick(EKeys::Gamepad_LeftY,!F.Clear&&F.GetActorLocation().X<8650?1.f:0.f);
  if(!F.Clear&&Elapsed>3.1f){Check(false,TEXT("gate responds to forward motion"));return;}
  if(F.Clear){
   Check(P.Wave==1&&P.CacheMask==R.StartMask&&P.LastRewardedBossWave==R.Prior&&P.EliteRewardWave==R.Elite&&
    P.BossKills==R.Champ&&!P.PeakAt&&!P.TrekPaid,TEXT("unrelated receipts intact"));
   const int Inventory=P.Alloy;
   Check(D::Claim(P,R.Ticket)==INDEX_NONE&&P.Alloy==Inventory,TEXT("stale ticket cannot double pay"));
   if(R.Room==2){
    Check(S.Paid&&!D::Checkpoint(P,Z)&&D::Wins(P,Z)==(R.Pass==3?2:1)&&P.Owned.Contains(AuroraBook::Weapon(Z)),
     TEXT("signed weapon and one receipt"));
    Check(P.DungeonStage(Z)==(R.Pass==3?2:1),TEXT("trait stage matches veteran eligibility"));
    View(FString::Printf(TEXT("DungeonPrize%d"),R.Pass));
   }else{
    Check(!S.Paid&&State&&State->Chamber==R.Room+1&&State->Keys==0&&State->Foes==0&&
     State->Cabinets==((2<<R.Room)-1),TEXT("destination committed before travel"));
   }
   Go(71);
  }
 }else if(R.Stage==71&&Elapsed>.20f){
  F.Wait=.035f;
  Go(72);
 }else if(R.Stage==72&&Elapsed>.2f){
  if(R.Room==2){R.Room=0;++R.Pass;Go(1);}
  else{++R.Room;Go(9);}
 }
 if(F.TrialFail)Finish(false);
}
#endif
