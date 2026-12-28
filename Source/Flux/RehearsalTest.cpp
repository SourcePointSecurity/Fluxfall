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
 if(At(2.65f)&&!Check(E.Study==2&&R.Console,TEXT("wrap to seal")))return;
 Key(2.79f,EKeys::Gamepad_FaceButton_Bottom);
 const bool FireA=T>=4.16f&&T<4.64f;
 const bool FireB=T>=40.95f&&T<41.48f;
 const bool Relay=(T>=77.65f&&T<77.94f)||(T>=78.47f&&T<78.81f);
 const bool AimAt=R.Active&&F.Bots.Num()==3&&!F.Menu;
 if(AimAt){
  const int K=(T>=78.25f&&T<79.1f)?2:1;
  PC->SetControlRotation((F.Bots[K].At(102)-F.Eye->GetComponentLocation()).Rotation());
 }
 Axis(EKeys::Gamepad_RightTriggerAxis,(T>=2.61f&&T<3.13f)||FireA||FireB||Relay?1.f:0.f);
 Axis(EKeys::Gamepad_LeftTriggerAxis,T>=3.36f&&T<3.78f?1.f:0.f);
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
 Key(84.02f,EKeys::Gamepad_Special_Left);
 if(At(84.43f)){
  if(!Check(!F.Ready&&!F.Practice&&!R.Active&&!F.Story&&F.P.Get()==J.Profile.Get()&&!F.ProofKits.Num()&&
   !F.ProofPending&&Bytes(F.P.Get())==J.Original,TEXT("restore original title and bytes")))return;
  J.End=true;
  UE_LOG(LogTemp,Display,TEXT("Rehearsal complete PASS checks=%d views=%d"),J.Count,J.Images);
  FPlatformMisc::RequestExit(false);
 }
}
#endif
