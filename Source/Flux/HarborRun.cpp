#include "Field.h"
#include "BlastCue.h"
#if !UE_BUILD_SHIPPING
#include "Wildhunt.h"
#include "TitanBeam.h"
#include "Highcourt.h"
#include "PetBond.h"
#include "Tactics.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Production pacing probe. Only taps, axes and reaction-limited camera control.
// Starts with a real empty preview. No direct damage, grants or player storage.
void FluxHarborRun(AField& F,APlayerController& PC,float Previous)
{
 struct FPilot
 {
  int Route=0,Wave=0,Shots=0,LastAmmo=-1,PrevKills=0,Charges=0,Strikes=0,Guard=0,Deaths=0,Records=0;
  bool Ended=false,Down=false,Boss=false,LastCharge=false;
  float LastEarn=0,NextTurn=0,Action=0,Start=0,LastStatus=0;
  float Arrival=0,Contact=0,Seen=0;
  int Crossed=0,Guardians=0,Defences=0,DownAtStart=0;
  int EntryKills=0,EntryShots=0,EntryAlloy=0;
  int Champions=0,LensFrames=0,LateDodges=0;
  bool Between=false;
  int ClassId=-1,Leaps=0,Evades=0,Shift=0,Attempts=0,PowerAttempts=0;
  float LastLeap=-5,Blocked=0,Detour=0;
  int Window=-1,Exposure=0,Tells=0,Trigger=0;
  bool Resolved=false,Wind=false;
  FFluxNav Nav;
 };
 static FPilot Run;
 if(Run.Ended)return;
 const float T=F.Clock,Dt=T-Previous;
 auto& P=*F.P;
 auto Stop=[&](bool OK,const TCHAR* Why){
  Run.Ended=true;
  const auto& C=F.EnemyMotion;
  UE_LOG(LogTemp,Display,TEXT("HarborRun loadout officers=%d signals=%d interrupted=%d defeated=%d armor=%d parts=%d"),C.Officers,C.Signals,C.Broken,C.Defeated,F.Ward.Kit.Rolls,F.BenchFX.Finds);
  if(Run.ClassId>=0)UE_LOG(LogTemp,Display,TEXT("HarborRun prompts bracketFrames=%d lateDodges=%d"),Run.LensFrames,Run.LateDodges);
  F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("HarborRun complete %s %s route=%d time=%.2f wave=%d rounds=%d boss=%d kills=%d level=%d xp=%d hp=%.1f guns=%d pet=%d contacts=%d answers=%d marks=%d shelter=%d surge=%d shots=%d deaths=%d"),
   OK?TEXT("PASS"):TEXT("FAIL"),Why,Run.Route,T-Run.Start,P.Wave,Run.Wave,int(Run.Boss),P.Kills,P.Level,P.XP,F.HP,P.Owned.Num(),P.PetSlot,F.Pets.Contacts,F.Pets.Answers,Run.Charges,Run.Guard,Run.Strikes,Run.Shots,Run.Deaths);
  FPlatformMisc::RequestExit(false);
 };
 const auto* Args=FCommandLine::Get();
 const bool Isles=FParse::Param(Args,TEXT("FluxIslesRun"));
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||
    !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
    !FParse::Param(Args,TEXT("FluxSiege"))||P.SaveRevision()||P.ReadOnly()||F.SaveFail){Stop(false,TEXT("isolation"));return;}
 auto At=[&](float X){return Previous<X&&T>=X;};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](FKey K,bool Down){PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));};
 auto Tap=[&](FKey K,float X){if(At(X)||At(X+.085f))Key(K,At(X));};
 auto Held=[&](FKey K,bool Pressed){if(PC.IsInputKeyDown(K)!=Pressed)Key(K,Pressed);};
 auto Axis=[&](FKey K,float V){PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,V,Dt,1,FPlatformTime::Cycles64()));};
 auto Shot=[&](const TCHAR* Label){
  if(!FParse::Param(Args,TEXT("FluxShots")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Run%d_%s.png"),Run.Route,Label),false,false);
 };
 if(At(.12f)){
  FParse::Value(Args,TEXT("FluxRoute="),Run.Route);
  if(FParse::Value(Args,TEXT("FluxHarborClass="),Run.ClassId)&&!FluxClasses::Valid(Run.ClassId)){
   Stop(false,TEXT("unknown class"));return;
  }
  if(FParse::Value(Args,TEXT("FluxHarborShift="),Run.Shift)&&(Run.ClassId<0||Run.Shift<0||Run.Shift>2)){
   Stop(false,TEXT("invalid class rotation"));return;
  }
 }
 const bool Tour=Run.ClassId>=0,PadActions=Tour&&Run.Shift>0;
 const bool Coastal=Run.Route==FluxJourney::Lifeline||Run.Route==FluxJourney::Outlands;
 if(Coastal&&(!Tour||Run.Shift||Isles)){Stop(false,TEXT("invalid coastal route"));return;}
 // The route and button repeat every nine classes. Rotate within the
 // same column even when the last row of operators is incomplete.
 const int PilotIndex=Tour?Run.ClassId%Crew::Count:0;
 const int PilotColumn=PilotIndex%9;
 const int PilotRows=1+(Crew::Count-1-PilotColumn)/9;
 const int Hero=PilotColumn+9*((PilotIndex/9+Run.Shift)%PilotRows);
 const int Lane=Tour?(Run.ClassId+Run.Shift)%3:0;
 const float Launch=Tour?14.6f:2.47f;
 if(T<Launch+(Isles?2.10f:1.33f)){
  if(Coastal)Tap(EKeys::Gamepad_DPad_Left,.43f);
  else if(Run.Route>=1)Tap(EKeys::Gamepad_DPad_Right,.43f);
  if(Run.Route==FluxJourney::Lifeline)Tap(EKeys::Gamepad_DPad_Left,.73f);
  if(Run.Route==2)Tap(EKeys::Gamepad_DPad_Right,.73f);
  Tap(EKeys::Gamepad_FaceButton_Bottom,1.f);
  Tap(EKeys::Gamepad_DPad_Right,1.32f);
  Tap(EKeys::Gamepad_FaceButton_Bottom,1.6f);
  if(At(2.16f)){
   if(F.GateEnabled||F.Ready||P.ProfileSlot!=1||P.JourneyId!=Run.Route||P.PetSlot!=FieldPet::Starter(Run.Route)||
      P.Level!=1||P.Kills||P.XP||P.Owned.Num()!=2){Stop(false,TEXT("draft"));return;}
   Shot(TEXT("Deck"));
  }
  if(Tour){
   // Use actual title-screen navigation and an unspent level-one point.
   // Timings are independent of class and operator so all taps have time
   // to return to neutral before the next menu samples the controller.
   const int PilotTurn=Hero>Crew::Count/2?Hero-Crew::Count:Hero;
   // Thirty full taps fit before class selection, including a neutral
   // sample after every 85 ms hold at the replay's 30 Hz frame rate.
   for(int I=0;I<FMath::Abs(PilotTurn);++I)Tap(PilotTurn<0?EKeys::Gamepad_DPad_Left:EKeys::Gamepad_DPad_Right,2.3f+.135f*I);
   if(At(6.62f)&&F.Deck.Selected!=Hero){Stop(false,TEXT("operator pick"));return;}
   Tap(EKeys::Gamepad_Special_Right,6.85f);
   // Turn the actual title pages, then take the shorter bumper path.
   const int Page=(Run.ClassId+FluxClasses::PageSize/2)/FluxClasses::PageSize;
   const int Offset=Run.ClassId-Page*FluxClasses::PageSize;
   for(int I=0;I<Page;++I)Tap(EKeys::Gamepad_RightTrigger,7.16f+.21f*I);
   for(int I=0;I<FMath::Abs(Offset);++I)Tap(Offset<0?EKeys::Gamepad_LeftShoulder:EKeys::Gamepad_RightShoulder,8.14f+.21f*I);
   if(At(11.82f)&&(!F.Classes.Active||F.Classes.Id!=Run.ClassId)){Stop(false,TEXT("class pick"));return;}
   Tap(EKeys::Gamepad_FaceButton_Bottom,12.f);
   for(int I=0;I<Lane;++I)Tap(EKeys::Gamepad_DPad_Right,12.31f+.24f*I);
   Tap(EKeys::Gamepad_FaceButton_Bottom,12.91f);
   Tap(EKeys::Gamepad_Special_Right,13.39f);
   if(At(14.f)&&(F.Ready||F.Menu||F.Classes.Active||P.Calling()!=Run.ClassId||
       FluxClasses::Rank(P.CallingBuild(),Lane)!=1||P.Level!=1||P.XP||P.Kills||F.Deck.Selected!=Hero)){
    Stop(false,TEXT("class point"));return;
   }
  }
  Tap(EKeys::Gamepad_FaceButton_Bottom,Launch);
  if(Isles){
   Tap(EKeys::I,Launch+.40f);
   if(At(Launch+.64f)&&(!F.IsleRun.Open||Run.Route!=1||!Tour)){Stop(false,TEXT("archipelago board"));return;}
   Tap(EKeys::Gamepad_FaceButton_Bottom,Launch+.83f);
   Tap(EKeys::Gamepad_FaceButton_Bottom,Launch+1.31f);
   if(At(Launch+1.77f)&&(!BrassIsles::Booked(P)||P.Isles.Hall!=1||P.Isles.Track!=BrassIsles::Gun)){
    Stop(false,TEXT("signed passage"));return;
   }
  }else if(Run.Route==1)Tap(EKeys::Gamepad_FaceButton_Bottom,Launch+.52f);
  if(At(Launch+.98f))Shot(TEXT("Arrival"));
  return;
 }
 if(Coastal)
 {
  if(T<16.f)return;
  if(F.GateEnabled||P.JourneyId!=Run.Route||P.ProfileSlot!=1||P.Hero!=Hero||P.Calling()!=Run.ClassId||
     FluxClasses::Rank(P.CallingBuild(),Lane)!=1){Stop(false,TEXT("coastal deployment"));return;}
  if(Run.Route==FluxJourney::Lifeline)
  {
   extern void FluxLifelineTour(AField&,APlayerController&,float);
   FluxLifelineTour(F,PC,Previous);
  }
  else F.Outlands.Trial(F,PC,Previous);
  return;
 }
 if(!F.Ready||F.Menu||F.Trek.Pending||F.GateEnabled||!F.Opening.Siege.Enabled||P.JourneyId!=Run.Route||P.ProfileSlot!=1){
  Stop(false,TEXT("deploy"));return;
 }
 if(Tour&&(P.Hero!=Hero||P.Calling()!=Run.ClassId||FluxClasses::Rank(P.CallingBuild(),Lane)<1)){
  Stop(false,TEXT("build changed in field"));return;
 }
 if(Isles&&F.Clear){
  for(const auto& K:{EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_FaceButton_Top,
    EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_RightShoulder,EKeys::Gamepad_DPad_Down,
    EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::R,EKeys::Z,EKeys::F,EKeys::E,EKeys::LeftControl})Held(K,false);
  for(const auto& K:{EKeys::Gamepad_RightTriggerAxis,EKeys::Gamepad_LeftTriggerAxis,EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY})Axis(K,0);
  if(Run.Between){
   if(F.AfterAction.Reading||T-Run.Start>1010)Stop(false,TEXT("timer blocked"));
   return;
  }
  const int Stage=++Run.Crossed;
  const bool Hunt=Stage==2||Stage==3;
  if(Hunt){
   ++Run.Guardians;Run.Defences+=F.IsleRun.Breaks;
   Run.Champions|=1<<FMath::Clamp(F.IsleRun.Kind(),0,2);
  }
  const float Time=T-Run.Start;
  UE_LOG(LogTemp,Display,TEXT("IslesRun stop=%d time=%.1f kills=%d deaths=%d shots=%d level=%d alloy=%d gear=%d upgrades=%d rank=%d xp=%d guardians=%d body=%d duel=%.1f casts=%d breaks=%d payouts=%d deck=%s"),
   Stage,Time,P.Kills-Run.EntryKills,Run.Deaths-Run.DownAtStart,Run.Shots-Run.EntryShots,P.Level,P.Alloy-Run.EntryAlloy,
   F.AfterAction.New,F.AfterAction.Upgrades,P.ClassRank(),F.AfterAction.TotalXP,Run.Guardians,F.IsleRun.Kind(),Run.Arrival>0?T-Run.Arrival:-1.f,
   F.IsleRun.Shots,F.IsleRun.Breaks,P.Isles.Captures,*F.District);
  if(Stage>4||P.Wave!=Stage+1||!F.AfterAction.Visible(F)||F.AfterAction.Room!=Stage||F.AfterAction.TotalXP<=0||
     !Run.Boss||Time<120||Time>980||P.Kills<=Run.EntryKills||Run.EntryShots==Run.Shots||
     !F.AfterAction.Lists[FSectorReport::Summary].Num()||P.Isles.Captures!=Run.Guardians||
     F.IsleRun.Active()!=Hunt||(Hunt&&(!F.IsleRun.Defeated||F.IsleRun.Receipt.IsEmpty()||P.Isles.PaidWave!=Stage))){
   Stop(false,TEXT("room settlement"));return;
  }
  if(Stage==4){
   const bool Success=F.HasBoss&&P.TrekPaid>0&&Run.Guardians==2&&FPlatformMath::CountBits64(uint64(Run.Champions))==2&&
      !F.Trek.Receipt.IsEmpty()&&P.Level>8&&P.Vocation.XP(Run.ClassId)>0&&P.Owned.Num()>2&&P.PetSlot==4&&P.SaveRevision()==0;
   UE_LOG(LogTemp,Display,TEXT("IslesRun complete %s rooms=%d guardians=%d breaks=%d level=%d class=%d xp=%d guns=%d shots=%d kills=%d deaths=%d writes=%d"),
     Success?TEXT("PASS"):TEXT("FAIL"),Stage,Run.Guardians,Run.Defences,P.Level,P.ClassRank(),P.Vocation.XP(Run.ClassId),P.Owned.Num(),Run.Shots,P.Kills,Run.Deaths,int(P.SaveRevision()));
   Stop(Success,TEXT("four districts"));return;
  }
  Run.Between=true;Run.DownAtStart=Run.Deaths;return;
 }
 if(!Run.Start||(!F.Dead&&Run.Down)||Run.Between){
  if(Isles){
   if(P.Wave!=Run.Crossed+1||F.AfterAction.Ready||F.IsleRun.Active()!=(P.Wave==2||P.Wave==3)){
    Stop(false,TEXT("room change"));return;
   }
   Run.Between=false;Run.EntryKills=P.Kills;Run.EntryShots=Run.Shots;Run.EntryAlloy=P.Alloy;
   Run.LastStatus=T;Run.LastCharge=false;Run.NextTurn=T;
  }
  Run.Down=false;Run.Start=T;Run.Nav.Init(F.GetWorld());Run.LastEarn=T;Run.Blocked=Run.Detour=0;
  Run.Wave=0;Run.Boss=false;Run.LastAmmo=F.Ammo;
  Run.Arrival=Run.Contact=Run.Seen=0;Run.Window=-1;
  Run.Exposure=Run.Tells=Run.Trigger=0;Run.Resolved=Run.Wind=false;
  UE_LOG(LogTemp,Display,TEXT("HarborRun enter route=%d layout=%d district=%s pet=%d wave=%d"),Run.Route,F.LayoutSeed,*F.District,P.PetSlot,P.Wave);
 }
 // Time the whole visit and the period after actual damage separately. The
 // pilot retains its normal strafe and aim decisions during these checks.
 if(Run.Boss&&!Run.Resolved&&F.BossPact.Defeated){
  Run.Resolved=true;
  const auto& D=F.BossPact.Flank.Drive;
  UE_LOG(LogTemp,Display,TEXT("HarborRun duel %.2fs first_hit=%.2fs active=%.2fs visible=%.2fs contact=%.2fs windows=%d flanks=%d tells=%d shots=%d hp=%.1f"),
    T-Run.Arrival,Run.Contact>0?Run.Contact-Run.Arrival:-1.f,Run.Contact>0?T-Run.Contact:0.f,Run.Seen,D.Contact,
    Run.Window+1,D.Opened,Run.Tells,Run.Shots-Run.Trigger,F.HP);
 }
 if(!Isles&&(F.Clear||P.Wave>1)){
  int Plates=0;
  for(int Value:P.PlateStock)Plates+=Value;
  const bool OK=P.Wave==2&&P.Kills>=185&&P.Level>=8&&P.Owned.Num()>2&&Plates>0&&P.PetSlot==3+Run.Route&&Run.Boss&&Run.Shots>20&&Run.Charges&&Run.Guard+Run.Strikes>0&&T-Run.Start>290;
  if(Tour){
   const int Earned=P.Vocation.XP(Run.ClassId);
   UE_LOG(LogTemp,Display,TEXT("HarborRun evasion jumps=%d dashes=%d"),Run.Leaps,Run.Evades);
   const auto& Chosen=F.Arts.Slots[Lane];
   UE_LOG(LogTemp,Display,TEXT("HarborRun crew hero=%d class=%d branch=%d seed=%d earned=%d signatures=%d casts=%d"),
    P.Hero,P.Calling(),Lane,P.CampaignSeed,Earned,F.Calling.Starts,Chosen.Starts);
   if(Earned<=0||F.Calling.Starts<=0||Chosen.Starts<=0){Stop(false,TEXT("no class action or reward"));return;}
   if(PadActions){
    if(Run.PowerAttempts<F.Calling.Starts||Run.Attempts<Chosen.Starts||
       F.Arts.Slots[(Lane+1)%3].Starts||F.Arts.Slots[(Lane+2)%3].Starts){
     Stop(false,TEXT("ambiguous controller chord"));return;
    }
    UE_LOG(LogTemp,Display,TEXT("HarborRun action pad shift=%d signature=%d branch=%d attempts=%d"),
     Run.Shift,Run.PowerAttempts,Lane,Run.Attempts);
   }
  }
  UE_LOG(LogTemp,Display,TEXT("HarborRun armor=%d"),Plates);
  Stop(OK,TEXT("clear"));return;
 }
 if(F.Dead||F.Wait>0){
  if(!Run.Down){Run.Down=true;++Run.Deaths;UE_LOG(LogTemp,Display,TEXT("HarborRun down %.2fs kills=%d"),T-Run.Start,P.Kills);}
  if(Tour)Held(EKeys::Gamepad_FaceButton_Bottom,false);
  if(PadActions){
   for(const FKey& K:{EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_FaceButton_Left,
       EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_RightShoulder,EKeys::Gamepad_DPad_Down})Held(K,false);
  }else if(Tour)Held(EKeys::LeftControl,false);
  Axis(EKeys::Gamepad_RightTriggerAxis,0);Axis(EKeys::Gamepad_LeftTriggerAxis,0);
  Axis(EKeys::Gamepad_LeftX,0);Axis(EKeys::Gamepad_LeftY,0);
  if(Run.Deaths>(Isles?6:2))Stop(false,TEXT("retries"));
  return;
 }
 if(P.Kills!=Run.PrevKills){Run.PrevKills=P.Kills;Run.LastEarn=T;}
 if(T>(Isles?7500.f:1700.f)||T-Run.Start>940||T-Run.LastEarn>(Isles?155.f:90.f)){Stop(false,TEXT("pacing"));return;}
 if(F.Ammo<Run.LastAmmo)Run.Shots+=Run.LastAmmo-F.Ammo;
 Run.LastAmmo=F.Ammo;
 const bool Charged=F.Waymarks.Meter.Full(P.Level);
 if(Charged&&!Run.LastCharge){++Run.Charges;if(Run.Charges==1)Shot(TEXT("Charged"));}
 if(!Charged&&Run.LastCharge){Run.Guard+=F.Waymarks.Used==1;Run.Strikes+=F.Waymarks.Used==2;}
 Run.LastCharge=Charged;
 if(F.Opening.Siege.Round>Run.Wave||T-Run.LastStatus>35){
  Run.Wave=F.Opening.Siege.Round;Run.LastStatus=T;
  UE_LOG(LogTemp,Display,TEXT("HarborRun split %.1f round=%d alive=%d left=%d level=%d hp=%.1f kills=%d clips=%d charge=%d pet=%d/%d"),
   T-Run.Start,Run.Wave,F.Bots.Num(),F.Left,P.Level,F.HP,P.Kills,Run.Shots,Run.Charges,F.Pets.Contacts,F.Pets.Answers);
 }
 const auto Here=F.GetActorLocation(),Eye=F.Eye->GetComponentLocation();
 int Chase=-1,Target=-1,Near=0;
 double Distance=1.e9,Priority=1.e9,Range=1.e9;
 FVector Aim=FVector::ZeroVector;
 for(int I=0;I<F.Bots.Num();++I){
  const auto& Bot=F.Bots[I];
  if(Bot.Principal()){
   const auto& D=F.BossPact.Flank.Drive;
   if(!Run.Boss){
    Run.Boss=true;Run.Arrival=T;Run.Trigger=Run.Shots;Shot(TEXT("Boss"));
    UE_LOG(LogTemp,Display,TEXT("HarborRun boss %.2fs type=%d hp=%.1f rated=%.1f broadside=%d"),
     T-Run.Start,Bot.Type,Bot.Max,P.DPSFor(P.Equipped),int(D.Enabled));
   }
   if(!Run.Contact&&Bot.HP<Bot.Max)Run.Contact=T;
   if(D.Shown)Run.Seen+=Dt;
   if(!Run.Wind&&Bot.Wind>0)++Run.Tells;
   Run.Wind=Bot.Wind>0;
   if(D.Enabled&&D.Shown&&D.Round>Run.Window&&D.Open<=0&&!D.Spent()){
    Run.Window=D.Round;Shot(Run.Window==0?TEXT("Strafe"):Run.Window==1?TEXT("Turn"):TEXT("Last"));
   }
   if(D.Opened>Run.Exposure){
    Run.Exposure=D.Opened;Shot(Run.Exposure==1?TEXT("Open"):Run.Exposure==2?TEXT("Break"):TEXT("Final"));
    UE_LOG(LogTemp,Display,TEXT("HarborRun flank %.2fs band=%d side=%d hp=%.1f target=%.1f"),
      T-Run.Arrival,D.Round,D.Side(),F.HP,Bot.HP);
   }
  }
  const double D=FVector::Dist2D(Here,Bot.Pos);
  if(D<Distance){Chase=I;Distance=D;}
  Near+=D<900;
  const double Score=D*(Bot.Principal()&&D>600?.73:1.);
  if(Score>=Priority||D>10000)continue;
  // Use only the bracket an operator can see. Never aim through an
  // intervening wall, outside sight range or during a Warden cast.
  if(Tour&&Bot.Principal()&&!Highcourt::Exclusive(Bot)&&TitanBeam::Active(Bot)){
   const auto Lamp=TitanBeam::Lens(Bot,TitanBeam::Side(Bot.Pattern));
   if(TitanBeam::Reachable(FVector::DistSquared(Eye,Lamp))&&
      !F.GetWorld()->LineTraceTestByChannel(Eye,Lamp,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F))){
    Priority=Score;Target=I;Range=D;Aim=Lamp;++Run.LensFrames;continue;
   }
  }
  for(int Slot:{3,2,1}){
   const auto Point=Slot==3&&Bot.Boss()?Wildhunt::Aim(Bot):Wildhunt::Sample(Bot,Slot).Center;
   if(F.GetWorld()->LineTraceTestByChannel(Eye,Point,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
   Priority=Score;Target=I;Range=D;Aim=Point;break;
  }
 }
 const bool Visible=Target>=0,Boss=Visible&&F.Bots[Target].Principal();
 FVector Move=FVector::ZeroVector;
 if(!Visible&&Chase>=0){
  if(T>=Run.NextTurn){Run.NextTurn=T+.36f;Run.Nav.Update(F.Bots[Chase].Pos);}
  Move=Run.Nav.Direction(Here);
  if(Move.IsNearlyZero())Move=(F.Bots[Chase].Pos-Here).GetSafeNormal2D();
 }
 auto Look=F.GetControlRotation();
 bool Aligned=false;
 if(Visible||Chase>=0){
  const FRotator Goal=Visible?(Aim-Eye).Rotation():Move.Rotation();
  Look.Yaw=FMath::FixedTurn(Look.Yaw,Goal.Yaw,Dt*320.);
  Look.Pitch=FMath::FixedTurn(Look.Pitch,Goal.Pitch,Dt*215.);
  Look.Roll=0;
  PC.SetControlRotation(Look);
  Aligned=Visible&&(Look.Vector()|Goal.Vector())>.9983;
 }
 const auto Facing=FRotator(0,Look.Yaw,0);
 if(Visible){
  const auto& Hint=F.BossPact.Flank.Drive;
  const bool Follow=Tour&&Boss&&Hint.Enabled&&Hint.Shown&&!Hint.Spent()&&Hint.Open<=0;
  const float Side=Follow?.90f*Hint.Side():(int(T/1.45f)%2?.89f:-.89f);
  Move=Facing.RotateVector(FVector(Range<885?-.75:Range>2050?.73:.015,Side,0));
  if(Here.Size2D()>3550)Move-=Here.GetSafeNormal2D()*.81;
 }
 // The roster replay reacts to visible rings and incoming shots. The
 // baseline pilots keep their independent strafe for pace comparisons.
 // These are button presses, never changes to damage, health or time.
 bool Escape=false,Jump=false,Hurry=false;
 if(Tour&&Run.Boss){
  const bool Grounded=F.GetCharacterMovement()->IsMovingOnGround();
  const auto Prompt=FluxContact::BlastCue(F,Here);
  const FVector GapMove=Prompt.Step.GetSafeNormal2D();
  for(const auto& Mark:F.Zones){
   if(Mark.Spent||Mark.Life<=0)continue;
   const double Gap=FVector::Dist2D(Here,Mark.Pos);
   if(Mark.Wave){
    // A visible Forge Quake expands at 10 m/s. Jump at the approaching
    // edge. A second ring can arrive just as the first jump ends.
    const float Arrival=FluxTactics::QuakeLead(Mark.Life,Gap);
    if(Arrival>=0&&Arrival<.24f){
     if(Grounded&&T-Run.LastLeap>.42f)Jump=true;
     else if(Arrival<.145&&F.GetVelocity().Z<-220.f)Escape=true;
    }
   }else if(Mark.Life<.85f&&Gap<Mark.Radius+105.f){
    const FVector Away=(Here-Mark.Pos).GetSafeNormal2D();
    Move+=Away*1.45;
    Hurry=true;
    if(Mark.Life<.175f&&Gap<Mark.Radius+15.f)Escape=true;
   }
  }
  if(!GapMove.IsNearlyZero()){Move=GapMove;Hurry=true;}
  // Against a spread of bolts the pilot trades some aimed damage for
  // lateral speed and keeps crossing until the volley has gone by.
  if(Boss&&F.Bolts.Num()>=3)Hurry=true;
  const FVector Travel=F.GetVelocity();
  const auto& Flank=F.BossPact.Flank.Drive;
  if(Boss&&Flank.Enabled&&Flank.Shown&&!Flank.Spent()&&Flank.Open<=0&&GapMove.IsNearlyZero()){
   // An optional flank needs three metres of actual lateral travel.
   // If the pilot is pushing into scenery, step clear before trying
   // again. Keep the same test for a real opening in each health band.
   const FVector Side=Facing.RotateVector(FVector(0,Flank.Side(),0));
   Run.Blocked=(Travel|Side)<55.?Run.Blocked+Dt:0.f;
   if(Run.Blocked>.34f&&T>=Run.Detour){
    Run.Detour=T+.62f;Run.Blocked=0;
   }
   if(Run.Detour>T){
    Hurry=true;
    const FVector Forward=Facing.Vector();
    const bool Ahead=F.Nav.Walkable(Here+Forward*165.);
    const bool Back=F.Nav.Walkable(Here-Forward*165.);
    const bool Advance=Ahead&&(!Back||Range>950);
    Move=Forward*(Advance?1.:-1.)+Side*(Ahead||Back?.17:-.9);
   }
  }else Run.Detour=Run.Blocked=0;
  if(Boss&&Hurry&&GapMove.IsNearlyZero()){
   // Compare twelve stick directions. Do not reverse into an approaching
   // spread simply because the baseline strafe timer ticked over.
   const FVector Want=Move.IsNearlyZero()?Facing.Vector():Move.GetSafeNormal2D();
   const FVector Continuing=Travel.GetSafeNormal2D();
   double BestCost=1.e8;
   for(int Way=0;Way<12;++Way){
    const FVector Heading=Want.RotateAngleAxis(Way*30.,FVector::UpVector);
    const FVector Pace=Heading*625.;
    double Cost=1.-(Want|Heading)+.82*(1.-(Continuing|Heading));
    if(!F.Nav.Walkable(Here+Heading*170.))Cost+=7.;
    for(const auto& Mark:F.Zones){
     if(Mark.Wave||Mark.Spent||Mark.Life<=0||Mark.Life>1.08f)continue;
     const double Turn=FMath::Min(double(Mark.Life),.092);
     const FVector StepTo=Here+Travel*Turn+Pace*(Mark.Life-Turn);
     const double Margin=FVector::Dist2D(StepTo,Mark.Pos)-Mark.Radius;
     if(Margin<62.)Cost+=(62.-Margin)*.033/(.36+Mark.Life);
    }
    for(const auto& Round:F.Bolts){
     const FVector Offset=Round.Pos-Here;
     if(!Round.BossStrike||Offset.SizeSquared()>1100.*1100.||(Offset|Look.Vector())<=0)continue;
     const FVector Relative=Round.Velocity-Pace;
     const FVector From=Offset+(Pace-Travel)*.078;
     const double Time=-(From|Relative)/FMath::Max(1.,Relative.SizeSquared2D());
     if(Time<.078||Time>.76||Time>Round.Life)continue;
     const FVector Miss=From+Relative*Time;
     if(FMath::Abs(Miss.Z)<122.&&Miss.SizeSquared2D()<132.*132.)Cost+=(132.-Miss.Size2D())*.042/(Time+.23);
    }
    if(Cost<BestCost){Move=Heading;BestCost=Cost;}
   }
  }
  for(const auto& ShotIn:F.Bolts){
   if(!ShotIn.BossStrike)continue;
   const FVector Delta=ShotIn.Pos-Here;
   if(Delta.SizeSquared()>740.*740.||(Delta|Look.Vector())<=0)continue;
   const FVector Relative=ShotIn.Velocity-Travel;
   const double Ahead=-FVector::DotProduct(Delta,Relative)/FMath::Max(1.,Relative.SizeSquared2D());
   const FVector Miss=Delta+Ahead*Relative;
   if(Ahead>0&&Ahead<.158&&Miss.SizeSquared2D()<90.*90.&&FMath::Abs(Miss.Z)<116.){
    Escape=true;Hurry=true;break;
   }
  }
  if(Boss&&(F.Bots[Target].Dash>0&&Range<615))Escape=true;
  if(Boss&&F.Bots[Target].Diadem){
   const auto& Cast=F.Bots[Target].Diadem->Run;
   // React after the DODGE NOW cue, with the normal input and cooldown.
   if(Cast.Live()&&Highcourt::Valid(Cast.Id)&&Highcourt::Cards[Cast.Id].Answer==Highcourt::EBreak::Veil&&
      Cast.Left>0.f&&Cast.Left<Highcourt::Reply::Late-.14f&&F.DashCD<=0&&F.Evade<=0&&!Jump){
    Escape=true;++Run.LateDodges;
   }
  }
 }
 if(Tour){
  if(Jump){Run.LastLeap=T;++Run.Leaps;}
  Held(EKeys::Gamepad_FaceButton_Bottom,Jump);
 }
 const FVector Local=Facing.UnrotateVector(Move.GetClampedToMaxSize(1.));
 Axis(EKeys::Gamepad_LeftY,float(Local.X));Axis(EKeys::Gamepad_LeftX,float(Local.Y));
 const bool Aimed=!Hurry&&Aligned&&Range>835;
 const bool Reload=!Visible&&F.Ammo<P.Magazine()/2&&F.Reload<=0;
 if(!PadActions)Axis(EKeys::Gamepad_LeftTriggerAxis,Aimed?1.f:0.f);
 Axis(EKeys::Gamepad_RightTriggerAxis,Aligned?1.f:0.f);
 if(!PadActions)Held(EKeys::R,Reload);
 const bool Act=T>=Run.Action;
 const bool Heal=Act&&F.Heal<=0&&(F.HP<(Tour&&Run.Boss?.8f:.65f)*P.MaxHP()||(Charged&&Run.Guard<=Run.Strikes));
 const bool Nova=Act&&!Heal&&F.Pulse<=0&&(Near>=2||Distance<450||(Charged&&Visible&&Run.Guard>Run.Strikes));
 const bool Cast=Act&&!Heal&&!Nova&&Aligned;
 const bool Signature=Tour&&Cast&&F.Calling.CD<=0&&!F.Calling.Active();
 const bool Path=Tour&&Cast&&!Signature&&!F.Arts.Slots[Lane].Up&&F.Arts.Slots[Lane].CD<=0;
 if(Tour&&!PadActions){
  Held(EKeys::Three,Signature);
  Held(Lane==0?EKeys::Four:Lane==1?EKeys::Five:EKeys::Six,Path);
 }
 const bool Lightning=Cast&&!Signature&&!Path&&F.Magic.Cooldown[0]<=0&&F.Magic.Mana>=P.Spell(0).Cost;
 const bool Power=Cast&&!Signature&&!Path&&!Lightning&&F.HeroCD<=0;
 const bool Fireball=Cast&&!Signature&&!Path&&!Lightning&&!Power&&F.Magic.Cooldown[1]<=0&&F.Magic.Mana>=P.Spell(1).Cost;
 if(PadActions){
  // Aim plus Y launches the signature. Release aim for an action chord
  // or first aid. Shared buttons get exactly one input event each frame.
  const bool Trigger=Signature||Lightning||Fireball||(Aimed&&!Path&&!Heal&&!Nova);
  Axis(EKeys::Gamepad_LeftTriggerAxis,Trigger?1.f:0.f);
  Held(EKeys::Gamepad_FaceButton_Top,Signature||Path);
  Held(EKeys::Gamepad_LeftShoulder,Heal||Lightning||(Path&&Lane==0));
  Held(EKeys::Gamepad_RightShoulder,Nova||Fireball||(Path&&Lane==2));
  Held(EKeys::Gamepad_FaceButton_Left,Reload||(Path&&Lane==1));
  Held(EKeys::Gamepad_DPad_Down,Power);
  Run.Attempts+=int(Path);Run.PowerAttempts+=int(Signature);
 }else{
  Held(EKeys::E,Heal);Held(EKeys::F,Nova);Held(EKeys::One,Lightning);Held(EKeys::Two,Fireball);Held(EKeys::Z,Power);
 }
 const bool Dash=F.DashCD<=0&&!Jump&&((Tour&&Run.Boss)?
   (Escape||(Boss&&Range<430&&F.Bots[Target].Wind>0&&F.Bots[Target].Wind<.17f)):
   (Visible&&(Range<440||(Boss&&F.Bots[Target].Wind>.1f))));
 const auto DashKey=PadActions?EKeys::Gamepad_FaceButton_Right:EKeys::LeftControl;
 if(Tour&&Dash&&!PC.IsInputKeyDown(DashKey))++Run.Evades;
 Held(DashKey,Dash);
 if(Heal||Nova||Lightning||Fireball||Power||Signature||Path)Run.Action=T+.34f;
 if(At(16.f))Shot(TEXT("Fight"));
}
#endif
