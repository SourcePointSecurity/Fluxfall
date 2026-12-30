#include "Field.h"
#include "ProofroomArena.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRehearsalChecks,"Flux.Rehearsal.Practice",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FRehearsalChecks::RunTest(const FString&)
{
 using namespace Rehearsal;
 for(int K=0;K<Studies;++K){
  FTrack T;T.Study=K;
  for(int I=0;I<Beats;++I){
   const int Focus=T.Focus(I);
   const double Time=I*Period;
   TestFalse(TEXT("Reject another plate"),T.Touch((Focus+1)%3,Time,true,true,true,true,true));
   if(K==0)TestTrue(TEXT("Stagger interrupts"),T.Touch(Focus,Time,false,false,false,true,false));
   if(K==1){
    TestFalse(TEXT("Volley primes"),T.Touch(Focus,Time,true,false,false,false,false));
    TestFalse(TEXT("Same target fails"),T.Touch(Focus,Time,true,false,false,false,false));
    TestTrue(TEXT("Second direct"),T.Touch(T.Next(I),Time+.5,true,false,false,false,false));
   }
   if(K==2){
    TestTrue(TEXT("Quarter armor active"),T.Shield(Focus,Time));
    TestFalse(TEXT("Magic must be paired"),T.Touch(Focus,Time,false,true,false,false,false));
    TestTrue(TEXT("Shot cracks seal"),T.Touch(Focus,Time+1.,true,false,false,false,false));
    TestFalse(TEXT("Suppression ends"),T.Shield(Focus,Time+1.));
   }
   TestFalse(TEXT("Cannot interrupt twice"),T.Touch(Focus,Time+.5,true,true,true,true,true));
   TestFalse(TEXT("No late strike"),T.Deadline(I,Time+Cutoff));
  }
  TestEqual(TEXT("Exactly five stops"),T.Stops(),Beats);
  for(int Hz:{20,30,60,120,240}){
   FProofScore S;S.Limit=Duration;S.Started=true;
   FTrack Miss;Miss.Study=K;
   int Count=0;
   for(int N=0;N<35*Hz;++N){
    S.Step(1.f/Hz);
    for(int I=0;I<Beats;++I)Count+=Miss.Deadline(I,S.Elapsed);
   }
   TestTrue(TEXT("Equal clocks"),!S.Live()&&S.Elapsed==Duration&&Count==Beats);
   S.Hit(14,true);TestTrue(TEXT("No spillover"),S.Damage==0);
   for(int I=0;I<3;++I)for(int N=0;N<=350;++N){
    const auto V=FRehearsal::Position(K,I,.1*N);
    if(V.X<950||V.X>2000||FMath::Abs(V.Y)>520||V.Z!=0)return false;
   }
  }
 }
 TestTrue(TEXT("Veteran selectable but not a fourth semaphore asset"),Available(Veteran)&&!Valid(Veteran));
 TestFalse(TEXT("No fifth entry"),Available(Drills));
 for(int Course=0;Course<Judge::Courses;++Course){
  FTrack T;T.Study=Veteran;T.Plan.Course=Course;
  FTrack Other=T;Other.Plan.Course=(Course+1)%Judge::Courses;
  TestFalse(TEXT("Distinct courses cannot share a comparison"),T.Matched(Other));
  double Y=0;
  for(int I=0;I<Beats;++I){
   const double At=I*Period;
   TestTrue(TEXT("Armored until stopped"),T.Armor(At)==.35f&&T.Next(I)==T.Focus(I));
   const int Length=Judge::Length(Course,I);
   for(int J=0;J<Length;++J){
    const double Time=At+.18+J*.45;
    const char Code=Judge::Order(Course,I)[J];
    const int K=T.Next(I);
    if(!Target(K)||T.Plan.Step[I]!=J||T.Plan.Need(I)!=Code)return false;
    const int Before=T.Plan.Actions();
    if(Judge::Shift(Code)){
     const int Way=T.Plan.Direction;
     TestTrue(TEXT("Movement has a locked origin and direction"),T.Crossing(I)&&Way&&Y==T.Plan.OriginY);
     TestFalse(TEXT("Shooting through a shift is not a step"),T.Touch(K,Time,true,true,true,true,true,Y));
     TestFalse(TEXT("Wrong side"),T.Cross(Time,Y-300*Way));
     TestFalse(TEXT("One centimetre short"),T.Cross(Time,Y+179*Way));
     Y+=Way*Judge::StepCm;
     TestTrue(TEXT("Exact lateral crossing"),T.Cross(Time,Y));
     TestFalse(TEXT("Crossing consumes only one action"),T.Cross(Time,Y));
    }else{
     const bool Magic=Judge::Cast(Code);
     TestFalse(TEXT("Wrong end"),T.Touch((K+1)%3,Time,true,true,true,true,true,Y));
     TestFalse(TEXT("Damage source matters"),T.Touch(K,Time,Magic,!Magic,true,true,true,Y));
     TestFalse(TEXT("An expired action cannot land"),T.Touch(K,At+Cutoff,true,true,false,false,false,Y));
     TestTrue(TEXT("Only the last valid contact wins"),
      T.Touch(K,Time,!Magic,Magic,false,false,false,Y)==(J+1==Length));
    }
    TestTrue(TEXT("One award per event"),T.Plan.Actions()==Before+1&&T.Plan.Step[I]==J+1);
   }
   TestTrue(TEXT("Reward window survives the attack deadline"),T.Armor(At+6.)==1.5f);
   TestFalse(TEXT("Solved attack stays canceled"),T.Deadline(I,At+Cutoff));
   TestTrue(TEXT("Emblem resolves at the last target"),Target(T.Next(I)));
  }
  TestTrue(TEXT("Perfect performance and score"),T.Stops()==5&&T.Plan.Longest==5&&T.Plan.Quick==5&&
   T.Medal()==4&&T.Plan.Actions()==Judge::Total(Course)&&T.Points()==700+10*Judge::Total(Course));
  TestTrue(TEXT("No post-run armor bonus"),T.Armor(Duration)==1.f&&T.Index(Duration)==-1);
  Judge::FRecord Best;
  TestTrue(TEXT("Session record"),Best.Submit(T.Plan,T.Stops(),T.Lost)&&Best.Medal==4&&Best.Best==T.Points());
  T.Lost=.1;
  TestTrue(TEXT("Taking damage rules out Master"),T.Medal()==3);
  TestFalse(TEXT("Replay cannot lower a record"),Best.Submit(T.Plan,T.Stops(),T.Lost));
  TestTrue(TEXT("Two attempts retained"),Best.Attempts==2&&Best.Medal==4&&Best.Best==T.Points()+50);
  for(int Hz:{20,30,60,120,240}){
   FTrack Miss;Miss.Study=Veteran;Miss.Plan.Course=Course;
   int Fired=0;
   for(int Tick=0;Tick<=35*Hz;++Tick){
    const double Time=double(Tick)/Hz;
    for(int I=0;I<Beats;++I)Fired+=Miss.Deadline(I,Time);
   }
   TestTrue(TEXT("Deterministic unanswered attacks"),Fired==5&&Miss.Fired==31&&Miss.Medal()==0&&Miss.Points()==0);
   // Two Squall cues open with a spell. Its middle spell follows a shot and a step.
   TestTrue(TEXT("Specific missed-input feedback"),Miss.Plan.LateSpell==(Course==1?2:0)&&
     Miss.Plan.LateShot+Miss.Plan.LateSpell==Beats);
  }
  for(int Tick=0;Tick<=350;++Tick){
   double LastY=-555.;
   for(int K=0;K<Plates;++K){
    const auto V=FRehearsal::Position(Veteran,K,.1*Tick,Course);
    if(V.X<950||V.X>2000||FMath::Abs(V.Y)>520||V.Z!=0||V.Y<=LastY)return false;
    LastY=V.Y;
   }
  }
 }
 FTrack Edge;Edge.Study=Veteran;
 Edge.Touch(1,.1,true,false,false,false,false,-400);
 TestTrue(TEXT("Near a rail, step inward"),Edge.Crossing(0)&&Edge.Plan.Direction==1);
 TestFalse(TEXT("Cannot step on deadline"),Edge.Cross(Cutoff,-100));
 TestTrue(TEXT("Lost crossings get distinct coaching"),Edge.Deadline(0,Cutoff)&&Edge.Plan.LateMove==1&&Edge.NearMiss==1);
 TestFalse(TEXT("Counter cannot fire twice"),Edge.Deadline(0,Cutoff));
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
// Uses only the disposable profile constructed by -FluxTrial. No access
// to real campaign slots, settings, platform devices or exit controls.
void FluxRehearsalTrial(AField& F,float Previous)
{
 if(!F.Test||!F.TrialMode||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("FluxRehearsal")))return;
 auto* PC=CastChecked<APlayerController>(F.Controller);
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 struct FTrialData {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Profile;
  TArray<uint8> Original;
  double Paused=0,First=0;
  TWeakObjectPtr<ACameraActor> Detail;
  float Until=0;
  int Count=0,Images=0;
  bool End=false;
 };
 static FTrialData J;
 if(Previous<=0||J.Owner.Get()!=&F){J=FTrialData{};J.Owner=&F;}
 if(J.End)return;
 auto& R=F.Proof;auto& E=R.Exercise;
 const float T=F.Clock;
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Check=[&](bool Good,const TCHAR* Message){
  ++J.Count;
  if(!Good){
   F.TrialFail=true;J.End=true;
   UE_LOG(LogTemp,Error,TEXT("Rehearsal FAILED %s t=%.3f desk=%d slot=%d elapsed=%.3f hits=%d casts=%d cue=%d"),
     Message,T,R.Console,R.Slot,R.Current.Elapsed,R.Current.Hits,R.Current.Casts,E.Run.Stops());
   FPlatformMisc::RequestExit(false);
  }
  return Good;
 };
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.068f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey K,float Value){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Value,T-Previous,1,FPlatformTime::Cycles64()));};
 auto Shot=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Rehearsal"))+Name+TEXT(".png")),false,false);
   ++J.Images;
  }
 };
 // The separate camera is for three close inspection frames only. It
 // never moves the shooter or changes controls, simulation or shot rays.
 auto Inspect=[&](int Target,bool Success){
  if(F.Bots.Num()!=Rehearsal::Plates)return false;
  for(int K=0;K<Rehearsal::Plates;++K)
   if(!E.Signs[K].Inspect(F.Bots[K],Target==K,Success))return false;
  return true;
 };
 if(J.Detail.IsValid()&&T>=J.Until){
  PC->SetViewTarget(&F);
  J.Detail->Destroy();J.Detail.Reset();
 }
 auto CloseView=[&](const TCHAR* Name,int K){
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return true;
  if(!F.Bots.IsValidIndex(K))return false;
  auto* Cam=F.GetWorld()->SpawnActor<ACameraActor>();
  if(!Cam)return false;
  J.Detail=Cam;J.Until=T+.076f;
  const FVector Position=F.Bots[K].Pos+FVector(-350,-13,166);
  Cam->SetActorLocationAndRotation(Position,(F.Bots[K].At(193)-Position).Rotation());
  Cam->GetCameraComponent()->SetFieldOfView(50.f);
  PC->SetViewTarget(Cam);
  Shot(Name);
  return true;
 };
 auto Bytes=[](UFluxSave* P){TArray<uint8> B;if(P)UGameplayStatics::SaveGameToMemory(P,B);return B;};
 if(At(.10f)){
  if(!Check(!F.Ready&&!F.Practice&&!F.Story,TEXT("start at synthetic title")))return;
  J.Profile=F.P.Get();J.Original=Bytes(F.P.Get());
 }
 Key(.25f,EKeys::Gamepad_FaceButton_Left);
 Key(.53f,EKeys::Gamepad_FaceButton_Top);
 if(At(.77f)&&!Check(R.Picker&&!E.Enabled&&!R.Active&&Bytes(F.P.Get())==J.Original,TEXT("regular title excludes exercise")))return;
 Key(.86f,EKeys::Gamepad_FaceButton_Right);
 if(At(1.15f)){
  if(!Check(!R.Picker&&!F.Ready&&!F.Practice,TEXT("cancel cleanly")))return;
  F.P->JourneyId=1;F.P->Equipped=0;F.P->Wave=5;F.P->TrekPaid=1;F.P->LoomCode=1;
  F.P->WakeStudy.Init(7,3);F.P->WakeWorn=2;
  F.P->EquipSpell(0,0);
  J.Original=Bytes(F.P.Get());
  if(!Check(!J.Original.IsEmpty(),TEXT("snapshot campaign")))return;
 }
 Key(1.35f,EKeys::Gamepad_FaceButton_Left);
 if(At(1.60f))Shot(TEXT("Entry"));
 Key(1.90f,EKeys::Gamepad_FaceButton_Top);
 if(At(2.16f)){
  if(!Check(E.Isolated(F)&&R.Console&&F.Menu&&F.Story.Get()==J.Profile.Get()&&F.Bots.Num()==3&&
    ProofroomOwner(F.GetWorld())&&F.Loom.Clock.Code==1,TEXT("private Expedition kit")))return;
  Shot(TEXT("Desk"));
 }
 Key(2.43f,EKeys::Gamepad_DPad_Left);
 if(At(2.52f)&&!Check(E.Study==Rehearsal::Veteran&&R.Console,TEXT("wrap to Tide Judge")))return;
 Key(2.56f,EKeys::Left);
 if(At(2.71f)&&!Check(E.Study==2&&R.Console,TEXT("back to seal")))return;
 Key(2.79f,EKeys::Gamepad_FaceButton_Bottom);
 const bool FireA=T>=4.16f&&T<4.64f;
 const bool FireB=T>=40.95f&&T<41.48f;
 const bool Relay=(T>=77.65f&&T<77.94f)||(T>=78.47f&&T<78.81f);
 const bool JudgeFire=(T>=85.23f&&T<85.66f)||(T>=87.02f&&T<87.39f);
 const bool AimAt=R.Active&&F.Bots.Num()==3&&!F.Menu;
 if(AimAt){
  const int K=(T>=78.25f&&T<79.1f)?2:(T>=86.80f&&T<87.70f)?0:1;
  PC->SetControlRotation((F.Bots[K].At(102)-F.Eye->GetComponentLocation()).Rotation());
 }
 Axis(EKeys::Gamepad_RightTriggerAxis,(T>=2.61f&&T<3.13f)||FireA||FireB||Relay||JudgeFire?1.f:0.f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,T>=3.36f&&T<3.78f?1.f:0.f);
 if(T>=84.f)Axis(EKeys::Gamepad_LeftX,T>=85.90f&&T<86.70f?-1.f:0.f);
 if(At(3.08f)&&!Check(R.Current.Live()&&!R.Current.Shots&&!F.Menu,TEXT("held RT blocked on entry")))return;
 Key(3.51f,EKeys::Gamepad_LeftShoulder);
 if(At(3.92f)){
  if(!Check(R.Current.Casts==1&&R.Current.Spells>0&&E.Run.Magic&&F.Loom.Triggers==1,TEXT("real spell primes seal and Loom")))return;
  if(!Check(Inspect(1,false),TEXT("seal alone active")))return;
  Shot(TEXT("Seal"));
 }
 if(At(4.81f)&&!Check(R.Current.Hits>0&&E.Run.Stops()==1&&F.Loom.Pulses==1,TEXT("RT direct contact and Loom")))return;
 if(At(4.82f)&&!Check(Inspect(1,true)&&CloseView(TEXT("SealSnap"),1),TEXT("seal mint release")))return;
 Key(5.01f,EKeys::Gamepad_DPad_Right);
 if(At(5.23f)){
  if(!Check(R.Console&&F.Menu&&R.Current.Live(),TEXT("pause keeps clock live")))return;
  if(!Check(Inspect(-1,false),TEXT("bench hides semaphore")))return;
  J.Paused=R.Current.Elapsed;
 }
 if(At(5.72f)&&!Check(J.Paused==R.Current.Elapsed,TEXT("pause freezes elapsed")))return;
 Key(5.94f,EKeys::Gamepad_FaceButton_Right);
 if(At(6.32f)&&!Check(!R.Console&&!F.Menu&&F.DashCD<=0&&R.Current.Elapsed>J.Paused,TEXT("B resumes without dash")))return;
 if(At(15.40f))Shot(TEXT("Counter"));
 if(At(39.37f)){
  if(!Check(R.Console&&E.Scores[0].Done&&R.Current.Elapsed==35&&E.Scores[0].Stops()==1&&E.Scores[0].Lost>0&&
   R.Runs[0].Score.Damage>0&&R.Runs[0].Score.Rate()==R.Current.Damage/35.&&F.ProofKits.Num()==2&&F.ProofKits[0]&&
   F.ProofKits[0]!=F.P&&Bytes(F.Story.Get())==J.Original,TEXT("real incoming damage and independent slot A")))return;
  J.First=R.Current.Damage;
 }
 Key(39.55f,EKeys::Gamepad_FaceButton_Left);
 Key(39.78f,EKeys::Gamepad_RightShoulder);
 Key(40.01f,EKeys::SpaceBar);
 if(At(40.40f)&&!Check(R.Slot==1&&R.Current.Live()&&F.P->Equipped==1&&F.ProofKits[0]->Equipped==0,TEXT("family change starts B independently")))return;
 Key(40.62f,EKeys::One);
 if(At(41.75f)&&!Check(R.Current.Casts==1&&R.Current.Hits>0&&E.Run.Stops()==1,TEXT("keyboard spell and fresh trigger")))return;
 if(At(75.67f)){
  if(!Check(R.Console&&E.Scores[1].Done&&E.Scores[0].Study==E.Scores[1].Study&&R.Runs[0].Score.Damage==J.First&&
    F.ProofKits[1]&&F.ProofKits[1]!=F.ProofKits[0]&&Bytes(F.Story.Get())==J.Original,TEXT("matched slots and stable bytes")))return;
  Shot(TEXT("Compare"));
 }
 Key(76.03f,EKeys::X);
 Key(76.29f,EKeys::R);
 if(At(76.59f)&&!Check(R.Slot==0&&R.Current.Live()&&F.P->Equipped==0&&F.P!=F.ProofKits[0]&&R.Current.Shots==0,TEXT("replay immutable snapshot")))return;
 Key(76.68f,EKeys::M);
 Key(76.96f,EKeys::Left);
 Key(77.21f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(78.16f)){
  if(!Check(E.Run.Study==1&&E.Run.Next(0)==2&&!E.Run.Stops(),TEXT("first direct hit follows cue")))return;
  if(!Check(Inspect(2,false),TEXT("crossfire signal transfers")))return;
  Shot(TEXT("Crossfire"));
 }
 if(At(78.97f)&&!Check(E.Run.Stops()==1,TEXT("new trigger hits second target")))return;
 if(At(78.94f)&&!Check(Inspect(2,true)&&CloseView(TEXT("Arrows"),2),TEXT("crossfire release")))return;
 Key(79.08f,EKeys::M);
 Key(79.35f,EKeys::Left);
 Key(79.58f,EKeys::SpaceBar);
 if(At(80.08f)){
  if(!Check(E.Run.Study==0&&R.Current.Live()&&R.Runs[0].Score.Damage==J.First,TEXT("partial run preserves both slots")))return;
  Shot(TEXT("Repair"));
 }
 if(At(80.18f)&&!Check(Inspect(1,false)&&CloseView(TEXT("Chain"),1),TEXT("repair semaphore")))return;
 Key(80.42f,EKeys::Gamepad_DPad_Right);
 Key(80.67f,EKeys::Gamepad_Special_Right);
 if(At(80.86f)&&!Check(F.Menu&&!R.Console&&F.Bots.Num()==3&&!R.Current.Started,TEXT("edit cancels timed sample")))return;
 Key(81.02f,EKeys::Gamepad_FaceButton_Right);
 if(At(81.36f)&&!Check(F.Menu&&R.Console&&!R.Current.Started&&E.Aborted,TEXT("close editor to bench")))return;
 Key(81.53f,EKeys::Gamepad_RightThumbstick);
 Key(81.74f,EKeys::Gamepad_DPad_Left);
 Key(81.95f,EKeys::Gamepad_FaceButton_Top);
 Key(82.16f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(82.39f)){
  if(!Check(F.Loom.Board.Active&&F.Loom.Board.Draft==27&&F.P->LoomCode==1&&!F.Loom.Note.IsEmpty(),
    TEXT("locked pieces stay locked in the lab")))return;
  Shot(TEXT("Loom"));
 }
 Key(82.56f,EKeys::Gamepad_FaceButton_Left);
 Key(82.82f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(83.06f)&&!Check(!F.Loom.Board.Active&&!F.P->LoomCode&&F.Story&&F.Story->LoomCode==1&&
    !R.Pending&&Bytes(F.Story.Get())==J.Original,TEXT("temporary clear leaves earned set intact")))return;
 Key(83.25f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(83.56f)){
  if(!Check(R.Current.Live()&&!F.Loom.Clock.Code,TEXT("fresh kit uses temporary set")))return;
  F.HP=-100000.f;
 }
 if(At(83.88f)&&!Check(R.Console&&E.Aborted&&R.Runs[0].Score.Damage==J.First&&
   F.HP>0&&F.Story&&Bytes(F.Story.Get())==J.Original,TEXT("failure restores without reward or save")))return;
 // Take the fourth drill through a real direct release, lateral input, a
 // different plate and a full set of counters. No direct score edits.
 Key(84.02f,EKeys::Gamepad_DPad_Left);
 if(At(84.20f)){
  if(!Check(E.Study==Rehearsal::Veteran&&E.Course==0&&R.Console,TEXT("veteran desk")))return;
  Shot(TEXT("JudgeDesk"));
 }
 Key(84.28f,EKeys::Gamepad_DPad_Down);
 if(At(84.43f)&&!Check(E.Course==1,TEXT("pad picks Squall")))return;
 Key(84.52f,EKeys::Up);
 Key(84.82f,EKeys::Gamepad_FaceButton_Bottom);
 if(At(85.12f)&&!Check(R.Current.Live()&&E.Run.Advanced()&&E.Run.Plan.Course==0&&
    E.Run.Armor(R.Current.Elapsed)==.35f&&Inspect(1,false),TEXT("armored center forecast")))return;
 if(At(85.79f)){
  if(!Check(E.Run.Crossing(0)&&E.Run.Plan.Direction==-1&&E.Run.Plan.Hits==1&&
    E.Run.Plan.Crossings==0&&F.Zones.Num()>0&&Inspect(-1,false),TEXT("direct hit locks shift marker")))return;
  Shot(TEXT("JudgeStep"));
 }
 if(At(86.91f)&&!Check(E.Run.Plan.Crossings==1&&E.Run.Next(0)==0&&!E.Run.Stops()&&
   F.GetActorLocation().Y<=E.ShiftOrigin.Y-180.&&Inspect(0,false),TEXT("left stick crosses the circle, next plate armed")))return;
 if(At(87.61f)){
  if(!Check(E.Run.Stops()==1&&E.Run.Plan.Actions()==3&&E.Run.Plan.Quick==1&&E.Run.Plan.Longest==1&&
    E.Run.Armor(R.Current.Elapsed)==1.5f&&E.Run.Points()==160&&Inspect(0,true),TEXT("followup opens a damage window")))return;
  Shot(TEXT("JudgeOpen"));
 }
 if(At(97.34f)&&!Check(E.Run.FiredAt(1)&&E.Run.Plan.Streak==0&&E.Run.Plan.Longest==1&&
    F.Zones.Num()>0,TEXT("ring counter breaks the streak")))return;
 if(At(104.48f)&&!Check(E.Run.FiredAt(2)&&F.Zones.Num()>=2,TEXT("fork marks both sides")))return;
 if(At(118.45f)&&!Check(E.Run.FiredAt(4)&&F.Zones.Num()>=2,TEXT("last phase marks the lane")))return;
 if(At(120.22f)){
  if(!Check(R.Console&&E.Scores[0].Done&&E.Scores[0].Advanced()&&E.Scores[0].Plan.Course==0&&
    E.Scores[0].Fired==30&&E.Scores[0].Points()==160&&E.Scores[0].Lost>0&&
    E.Records[0].Best==160&&E.Records[0].Attempts==1&&E.BestSlot==0&&E.Course==1&&
    !E.Scores[0].Matched(E.Scores[1])&&!F.ProofPending&&Bytes(F.Story.Get())==J.Original,
    TEXT("rotates after finish, preserves the other sample and parked profile")))return;
  Shot(TEXT("JudgeScore"));
 }
 Key(120.39f,EKeys::Gamepad_FaceButton_Left);
 if(At(120.58f)&&!Check(E.Side==1&&E.Course==0,TEXT("X offers the same course for B")))return;
 Key(120.69f,EKeys::Down);
 Key(121.03f,EKeys::Enter);
 if(At(121.32f)&&!Check(R.Current.Live()&&E.Run.Plan.Course==1&&E.Run.Plan.Need(0)=='c',
    TEXT("Squall opens on spell damage")))return;
 Key(121.48f,EKeys::One);
 if(At(122.06f)){
  if(!Check(E.Run.Plan.Spells==1&&E.Run.Crossing(0)&&E.Run.Plan.Direction==1&&R.Current.Casts==1&&
     E.Scores[1].Study==2&&!E.Records[1].Attempts,TEXT("real spell primes the crossing without replacing B")))return;
  Shot(TEXT("JudgeSpell"));
 }
 Key(122.20f,EKeys::Gamepad_DPad_Right);
 Key(122.47f,EKeys::Gamepad_DPad_Down);
 Key(122.78f,EKeys::SpaceBar);
 if(At(123.08f)&&!Check(R.Current.Live()&&E.Run.Plan.Course==2&&E.Scores[1].Study==2&&
   E.Run.Plan.Need(0)=='C'&&E.Run.Plan.Need(0,1)=='>',TEXT("third pattern and pending slot isolation")))return;
 Key(123.23f,EKeys::M);
 Key(123.48f,EKeys::X);
 Key(123.75f,EKeys::Gamepad_FaceButton_Top);
 if(At(124.05f)&&!Check(R.Current.Live()&&R.Slot==0&&E.Run.Plan.Course==0&&E.Run.Matched(E.Scores[0])&&
    E.Run.Plan.Actions()==0&&E.Records[0].Attempts==1&&F.P!=F.ProofKits[0]&&Bytes(F.Story.Get())==J.Original,
    TEXT("exact replay restores course and independent kit")))return;
 Key(124.18f,EKeys::Gamepad_DPad_Right);
 Key(124.54f,EKeys::Gamepad_Special_Left);
 if(At(124.93f)){
  if(!Check(!F.Ready&&!F.Practice&&!R.Active&&!F.Story&&F.P.Get()==J.Profile.Get()&&!F.ProofKits.Num()&&
   !F.ProofPending&&Bytes(F.P.Get())==J.Original,TEXT("restore original title and bytes")))return;
  J.End=true;
  UE_LOG(LogTemp,Display,TEXT("Rehearsal complete PASS checks=%d views=%d"),J.Count,J.Images);
  FPlatformMisc::RequestExit(false);
 }
}
#endif
