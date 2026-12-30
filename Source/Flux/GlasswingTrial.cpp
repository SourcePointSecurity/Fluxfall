#include "Glasswing.h"
#include "ShellBeasts.h"
#include "Field.h"
#include "StandardRules.h"
#include "StormWarden.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxGlasswing,"Flux.Arena.Glasswing",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxGlasswing::RunTest(const FString&)
{
 using namespace Glasswing;
 int Pairings=0;
 for(int Mode=0;Mode<=2;++Mode)for(unsigned Seed=0;Seed<61;++Seed)for(int Sector=1;Sector<=151;++Sector){
  int Count=0,First=0;
  for(int Round=1;Round<=11;++Round){
   const int K=Appointment(Seed,Sector,Mode,Round);
   if(!K)continue;
   if(!Kind(K)||Mode==2||Sector<6||(Round!=4&&Round!=9)||Round>FluxSiege::Waves(Sector)||
      FluxStandards::Chosen(Round,false)||ShellBeasts::Feature(Seed,Sector,Mode,Round)||
      ConvoyGiants::Slot(Mode,Round,7,24)||WakeEngines::Seat(Mode,Round,7,24))
    return TestTrue(TEXT("No overlap with existing seats"),false);
   if(Round==4)First=K;
   else if(!First||K==First||Sector<14)return TestTrue(TEXT("Opposite ninth-wave sibling"),false);
   ++Count;
  }
  if(Mode==2||Sector<6){
   if(Count)return TestTrue(TEXT("No Swarm or tutorial replacement"),false);
  }else if(!First||Count<1||Count>2)return TestTrue(TEXT("Scheduled lead"),false);
  if(Count==2)++Pairings;
 }
 if(!Pairings)return TestTrue(TEXT("Sibling visits"),false);
 for(int K:{Glass,Bell}){
  ShellBeasts::FShell Shell;
  Shell.Family=K;
  if(Earned(Shell)||Break(Shell,1.f,true,true,true))return TestTrue(TEXT("No idle counter"),false);
  Shell.Begin();
  if(Break(Shell,.12f,false,false,false)||!Break(Shell,.096f,false,false,false)||
     !Earned(Shell)||Shell.Telling||!Shell.Open||Break(Shell,.5f,true,true,true))
   return TestTrue(TEXT("One ordinary burst, one interruption"),false);
  Shell.Advance(ShellBeasts::Exposure+.01f);Shell.Begin();
  if(!Break(Shell,.12f,false,true,false))return TestTrue(TEXT("One marked burst"),false);
  Shell.Begin();
  if(!Break(Shell,0.f,false,false,true))return TestTrue(TEXT("A stun drops the shell"),false);
  Shell.Begin();
  if(!Break(Shell,.0001f,true,false,false)||Shell.Cracks!=4)return TestTrue(TEXT("Lit iris"),false);
  for(int Frames:{15,20,30,60,120}){
   FCycle C;
   C.Lock(Both);
   const float Step=1.f/Frames;
   for(float Remaining=Tell(K);Remaining>0;Remaining-=Step)C.Begin(K,Remaining);
   if(C.Pulses!=3||C.Consume()!=Both||C.Consume()||C.Shots!=2)
    return TestTrue(TEXT("All preview beats precede a single release"),false);
   for(unsigned Mask=0;Mask<4;++Mask){
    C.Lock(Both);C.Begin(K,.1f);C.Cull(Mask);C.Cull(Both);
    if(C.Consume()!=Mask)return TestTrue(TEXT("A lost lane cannot come back"),false);
   }
   C.Lock(Both);
   if(C.Consume())return TestTrue(TEXT("Never release an unannounced cast"),false);
   int Seen=-1;
   for(double T=0.;T<10.;T+=double(Step))Seen=FMath::Max(Seen,RangeIndex(T));
   if(Seen!=2)return TestTrue(TEXT("Three range opportunities"),false);
  }
 }
 FProofSetup A{0,1,Glass},B{0,1,Bell},Plain{0,1};
 return TestTrue(TEXT("Range kits distinguish both creatures and ordinary plates"),
  A.Same(A)&&!A.Same(B)&&!Plain.Same(B)&&A.Meters()==14&&A.Count()==1&&!A.Drill());
}
#endif

#if !UE_BUILD_SHIPPING
namespace GlasswingProof
{
struct FReplay
{
 TWeakObjectPtr<AField> Owner;
 TWeakObjectPtr<UFluxSave> Parked;
 TArray<uint8> Saved;
 int Stage=0,K=Glasswing::Glass,Seats=0,Counters=0,Arrivals=0,Prizes=0,Checks=0,Views=0;
 int Completed=0,Finds=0,Kills=0,Count=0;
 float Since=0,Health=0,Shield=0;
 FVector Rest{},Frozen{};
 bool Done=false;
};
static TArray<uint8> Bytes(UFluxSave* Profile)
{
 TArray<uint8> Data;
 if(Profile)UGameplayStatics::SaveGameToMemory(Profile,Data);
 return Data;
}
static void ClearActors(AField& F)
{
 for(auto& B:F.Bots){
  StormWarden::Silence(B);
  if(IsValid(B.Actor))B.Actor->Destroy();
 }
 F.Bots.Reset();F.Squad.Reset();F.Packs.Reset();F.Orders.Reset(F);
 F.ClearHazards();
}
static UBoxComponent* Block(FHostile& B,FVector Center,FVector Half)
{
 auto* Wall=NewObject<UBoxComponent>(B.Actor);
 Wall->InitBoxExtent(Half);
 Wall->SetWorldLocation(Center);
 Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
 Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
 Wall->SetCanEverAffectNavigation(false);
 Wall->SetGenerateOverlapEvents(false);
 Wall->RegisterComponent();
 return Wall;
}
static void Ready(AField& F,FHostile& B)
{
 StormWarden::Silence(B);
 B.Shell->State.Advance(ShellBeasts::Exposure+.1f);
 B.HP=B.Max;
 B.Stun=B.Strike=B.Wind=B.WindMax=B.Disrupt=B.Flash=0;
 B.Burn=B.Marked=B.ArcUntil=B.ChilledUntil=B.FresnelUntil=0;
 B.Pos=B.Prev=F.Nav.OnFloor(FVector(800,0,0));B.Door={};
 B.Lock=F.GetActorLocation();
 B.Attack=.15f;
 F.Anim(B,.1f,0.f);
}
}

// -FluxTrial -FluxGlasswing -FluxSiege -NoGamepad -RenderOffscreen
// Uses the test-only memory profile. Optional -FluxShots captures each pose.
void FluxGlasswingTrial(AField& F,float Previous)
{
 using namespace Glasswing;
 using namespace GlasswingProof;
 static FReplay T;
 if(Previous<=0||T.Owner.Get()!=&F){T=FReplay{};T.Owner=&F;}
 if(T.Done)return;
 const auto* Args=FCommandLine::Get();
 auto* PC=Cast<APlayerController>(F.GetController());
 auto* P=F.P.Get();
 auto Finish=[&](bool Good,const TCHAR* Why){
  if(T.Done)return;
  T.Done=true;
  if(!Good){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Glasswing FAILED %s stage=%d species=%d t=%.3f actors=%d zones=%d bolts=%d"),
    Why,T.Stage,T.K,F.Clock,F.Bots.Num(),F.Zones.Num(),F.Bolts.Num());
  }
  UE_LOG(LogTemp,Display,TEXT("Glasswing complete %s species=2 seats=%d parts=44 samples=48 counters=%d contacts=%d drops=%d studies=%d views=%d checks=%d"),
   Good?TEXT("PASS"):TEXT("FAIL"),T.Seats,T.Counters,T.Arrivals,T.Prizes,T.Completed,T.Views,T.Checks);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool OK,const TCHAR* Step){
  ++T.Checks;if(!OK)Finish(false,Step);return OK;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&FParse::Param(Args,TEXT("FluxSiege"))&&
    FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&PC&&P&&F.Eye&&
    F.GetWorld()&&!F.TrialFail&&!F.SaveFail&&F.Clock<86.f,TEXT("requires isolated offscreen trial")))return;
 const float E=F.Clock-T.Since;
 auto At=[&](float Time){return Previous<T.Since+Time&&E>=Time;};
 auto Key=[&](FKey Button,float Time,float Hold=.082f){
  if(At(Time)||At(Time+Hold)){
   const auto Device=FInputDeviceId::CreateFromInternalId(0);
   PC->InputKey(FInputKeyEventArgs(nullptr,Device,Button,At(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  }
 };
 auto View=[&](const TCHAR* KeyName){
  if(FParse::Param(Args,TEXT("FluxShots"))){
   const FString File=FString::Printf(TEXT("Wing%d_%s.png"),T.K,KeyName);
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
  }
  ++T.Views;
 };
 auto Next=[&](int Stage){T.Stage=Stage;T.Since=F.Clock;};
 if(!Check(E<(T.Stage==10?15.f:9.f),TEXT("phase timeout")))return;
 if(T.Stage==0){
  if(F.Clock<.29f)return;
  P->JourneyId=0;F.Seed=P->CampaignSeed=757;P->Wave=1;P->PetSlot=0;P->CacheWave=0;
  F.Ready=true;F.Menu=F.Chart=F.GateEnabled=false;
  F.Sector();
  if(!Check(F.Opening.Siege.Enabled&&F.BossPending&&!F.Practice&&!F.Proof.Active&&
            !P->Bench.Loan&&!P->SaveRevision(),TEXT("disposable ordinary sector")))return;
  F.Wait=0;F.Opening.Active=false;F.Anomaly=0;
  F.Left=100;F.Spawn=999;F.Nav.Update(FVector::ZeroVector);
  ClearActors(F);
  F.HP=P->MaxHP();F.Shield=0;F.Age=7;
  F.GetCharacterMovement()->StopMovementImmediately();
  F.GetCharacterMovement()->DisableMovement();
  F.SetActorLocation(F.Nav.OnFloor(FVector::ZeroVector)+FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  auto& Siege=F.Opening.Siege;
  const int Mode=T.K==Glass?0:1;
  const int Round=T.K==Glass?4:9;
  P->JourneyId=Mode;P->Wave=Mode?15:6;
  for(F.LayoutSeed=1;F.LayoutSeed<1000;++F.LayoutSeed)
   if(Appointment(uint32(F.LayoutSeed),P->Wave,Mode,Round)==T.K)break;
  if(!Check(F.LayoutSeed<1000,TEXT("seeded appointment")))return;
  Siege.Round=Round;F.Left=Siege.Count=FluxSiege::Squad(P->Wave,Round);
  const int Total=Siege.Count;
  int Chosen=INDEX_NONE;
  for(int Index=0;Index<Total;++Index){
   F.AddBot();
   if(!Check(F.Bots.Num()==Index+1&&F.Left==Total-Index-1,TEXT("one body per seat")))return;
   const auto& Seat=F.Bots.Last();
   if(!Seat.Shell)continue;
   if(!Check(Chosen==INDEX_NONE&&Seat.Shell->Wings&&Seat.Shell->State.Family==T.K&&
      !Seat.Boss()&&!Seat.Variant&&!Seat.Maneuver.Standard&&!Seat.Maneuver.Custom()&&
      !Seat.Patrol.Kind&&!Seat.Court.Kind&&!Seat.Caravan.Kind&&!Seat.Giant&&
      !Seat.Chorus&&!Seat.Pursuit.Kind,TEXT("one natural non-captain specialist")))return;
   Chosen=Index;
  }
  if(!Check(F.Bots.IsValidIndex(Chosen)&&F.Opening.LastShell==Round,TEXT("one appointment")))return;
  ++T.Seats;
  FHostile Keep=F.Bots[Chosen];F.Bots.RemoveAtSwap(Chosen);ClearActors(F);F.Bots.Add(Keep);
  // The test arena remains the same regardless of the seat under test.
  P->Wave=1;P->JourneyId=0;
  F.Left=20;F.BossPending=false;F.Spawn=999;
  auto& B=F.Bots[0];
  for(int I=0;I<Parts;++I){
   auto* M=B.Shell->Part[I].Get();
   if(!Check(M&&M->IsRegistered()&&M->GetNumSections()>0&&
    M->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("complete registered rig")))return;
  }
  if(!Check(B.Shell->Lamp[1].IsValid()&&Wildhunt::SampleCount(B)==Samples&&!BonusPart(F,B),TEXT("iris sockets")))return;
  Ready(F,B);
  B.Attack=.41f;
  T.Rest=Wildhunt::Aim(B);
  F.SinceHit=10;F.Aim=F.Evade=F.Fire=F.Reload=F.Swap=F.Kick=0;F.SavePending=false;
  PC->SetControlRotation(FRotator(-4,0,0));
  View(TEXT("Fold"));
  Next(1);return;
 }
 if(T.Stage>=1&&T.Stage<=6){
  if(!Check(F.Bots.Num()==1&&F.Bots[0].Shell&&F.Bots[0].Shell->Wings&&
          F.Left==20&&!F.Clear&&!F.Dead,TEXT("isolated actor")))return;
  auto& B=F.Bots[0];
  auto& Rig=*B.Shell;
  auto& W=*Rig.Wings;
  auto& State=Rig.State;
  if(T.Stage==1){
   if(!State.Telling||B.Wind>B.WindMax*.43f)return;
   if(!Check(W.Cast.Pulses>=1&&W.Cast.Lanes==Both&&B.WindMax>=Tell(T.K)&&
             B.Lift>76&&FVector::Dist(T.Rest,Wildhunt::Aim(B))>65,TEXT("natural lift and fixed threat")))return;
   int Critical=0;
   for(int I=0;I<Samples;++I){
    const auto Point=Wildhunt::Sample(B,I);
    if(!Check(!Point.Center.ContainsNaN()&&Point.Radius>=10&&
              FVector::Dist(Point.Center,B.Actor->GetActorLocation())<235,TEXT("moving contact volume")))return;
    Critical+=int(Point.Critical);
   }
   if(!Check(Critical==1&&Wildhunt::Sample(B,3).Critical&&
             FVector::Dist2D(Wildhunt::Sample(B,8).Center,Wildhunt::Sample(B,11).Center)>180,
             TEXT("left and right wing separation")))return;
   View(TEXT("Unfold"));Next(2);return;
  }
  if(T.Stage==2){
   if(E<.12f)return;
   const float Before=B.HP;const int Ammo=F.Ammo;
   PC->SetControlRotation((Wildhunt::Aim(B)-F.Eye->GetComponentLocation()).Rotation());
   F.Aim=1;F.ConfirmCrit=F.Swap=F.Kick=0;F.Shoot();F.Aim=0;
   if(!Check(B.HP<Before&&F.Ammo==Ammo-1&&F.ConfirmCrit>0&&State.Cracks==1&&
       !State.Telling&&State.Open>0&&B.Stun>0&&B.Wind<=0&&B.WarningVoice.IsValid()==false&&
       W.Cast.Lanes==0&&BonusPart(F,B)&&F.Bolts.IsEmpty()&&F.Zones.IsEmpty(),TEXT("live critical cancels both lanes")))return;
   const float After=B.HP;
   F.Damage(0,10.f);
   if(!Check(FMath::IsNearlyEqual(After-B.HP,10.f*ShellBeasts::Bonus,.03f),TEXT("open damage multiplier")))return;
   ++T.Counters;
   Next(3);return;
  }
  if(T.Stage==3){
   if(E<.44f)return;
   if(!Check(B.Lift<.1f&&!State.Telling&&State.Open>0&&W.Cast.Impact&&
        State.Releases==0&&W.Cast.Shots==0,TEXT("grounded with no phantom release")))return;
   PC->SetControlRotation(FRotator(-6,0,0));View(TEXT("Grounded"));Next(4);return;
  }
  if(T.Stage==4){
   if(E<.35f)return;
   Ready(F,B);
   auto* Roof=Block(B,B.Pos+FVector(0,0,191),FVector(180,180,8));
   ShellBeasts::Tell(F,B);
   B.Wind=.48f;Prepare(F,B,.016f);F.Anim(B,.016f,0.f);
   if(!Check(State.Telling&&W.Compact&&B.Lift<.1f&&W.Cast.Pulses>0,TEXT("low ceiling folds instead of clipping")))return;
   auto* Wall=Block(B,B.Pos+FVector(-328,0,133),FVector(14,295,190));
   B.Wind=0;F.EnemyAttack(B);
   if(!Check(!State.Telling&&State.Denied==1&&!State.Releases&&F.Bolts.IsEmpty()&&F.Zones.IsEmpty(),
       TEXT("cover after preview denies both ports")))return;
   Wall->DestroyComponent();Roof->DestroyComponent();
   Ready(F,B);ShellBeasts::Tell(F,B);
   F.Pets.MarkTime=1.f;F.Pets.Marked=B.Actor;
   F.Damage(0,B.Max*.12f);
   F.Pets.MarkTime=0;F.Pets.Marked.Reset();
   if(!Check(!State.Telling&&State.Cracks==2,TEXT("marked shell interrupt")))return;
   ++T.Counters;
   Ready(F,B);ShellBeasts::Tell(F,B);
   B.ChilledUntil=F.Age+1.f;
   F.Damage(0,B.Max*.12f);
   if(!Check(!State.Telling&&State.Cracks==3,TEXT("element interrupt")))return;
   ++T.Counters;
   Ready(F,B);ShellBeasts::Tell(F,B);
   B.Disrupt=.3f;Prepare(F,B,.016f);
   if(!Check(!State.Telling&&State.Cracks==4,TEXT("disruption cancels release")))return;
   ++T.Counters;
   Ready(F,B);F.SinceHit=10;F.HP=P->MaxHP();F.Shield=F.Evade=0;
   F.Swap=F.Kick=0;F.ToastTime=0;
   T.Count=0;T.Health=F.HP;
   PC->SetControlRotation(FRotator(0,0,0));Next(5);return;
  }
  if(T.Stage==5){
   if(State.Telling){
    if(!T.Count){T.Frozen=B.Lock;T.Count=1;}
    if(!Check(T.Frozen.Equals(B.Lock,.01),TEXT("no tracking once locked")))return;
   }
   if(State.Releases<=0)return;
   const bool Floor=T.K==Bell;
   if(!Check(T.Count&&W.Cast.Pulses==3&&W.Cast.Shots==2&&State.Releases==1&&State.Denied==1&&
          F.Bolts.Num()==(Floor?0:2)&&F.Zones.Num()==(Floor?2:0),TEXT("one announced pair")))return;
   for(const auto& Bolt:F.Bolts)if(!Check(!Bolt.BossStrike,TEXT("bolt uses regular attack scaling")))return;
   for(const auto& Mark:F.Zones)
    if(!Check(!Mark.BossStrike&&FMath::IsNearlyEqual(FVector::Dist2D(Mark.Pos,T.Frozen),94.,.12),
              TEXT("two floor marks at the original position")))return;
   PC->SetControlRotation(FRotator(Floor?-13.f:2.f,0,0));
   View(TEXT("Release"));Next(6);return;
  }
  if(T.Stage==6){
   if(F.HP>=T.Health)return;
   if(!Check(T.Health-F.HP<26&&F.HP>0&&F.SinceHit<.21f,TEXT("ordinary damage, no double hit")))return;
   ++T.Arrivals;
   const int OldFinds=F.BenchFX.Finds;
   const int Before=P->Kills;
   if(!Check(BonusPart(F,B),TEXT("counter survives recovery")))return;
   F.Damage(0,B.HP+1000.f);
   if(!Check(F.Bots.IsEmpty()&&P->Kills==Before+1&&F.BenchFX.Finds==OldFinds+1&&
     F.BenchFX.Last.Found(),TEXT("actual takedown pays once through gunsmith")))return;
   ++T.Prizes;
   F.SavePending=false;Next(7);return;
  }
 }
 if(T.Stage==7){
  if(E<.38f)return;
  if(T.K==Glass){T.K=Bell;Next(0);return;}
  T.K=Glass;T.Parked=P;T.Saved=Bytes(P);
  F.Proof.Enter(F,true);
  if(!Check(!T.Saved.IsEmpty()&&F.Proof.Active&&F.Proof.Console&&F.Practice&&F.Menu&&
            F.P!=F.Story&&F.Story.Get()==T.Parked.Get(),TEXT("isolated loan")))return;
  Next(8);return;
 }
 auto& Range=F.Proof;
 if(T.Stage==8){
  if(T.K==Glass)Key(EKeys::Gamepad_RightTrigger,.24f,.27f);
  else Key(EKeys::H,.24f);
  if(E<.64f)return;
  if(!Check(Range.Console&&Range.Next.Wing==T.K&&Range.Next.Lane==0&&!Range.Next.Drill(),
            TEXT("desk gamepad and keyboard select a creature")))return;
  View(TEXT("Desk"));Next(9);return;
 }
 if(T.Stage==9){
  Key(EKeys::Gamepad_FaceButton_Bottom,.18f);
  if(E<.58f)return;
  if(!Check(!Range.Console&&Range.Active&&Range.Setup.Wing==T.K&&!Range.Current.Started&&
     F.Bots.Num()==1&&F.Bots[0].Shell&&F.Bots[0].Shell->Wings&&
     F.Bots[0].Shell->Wings->Practice&&F.Bots[0].Shell->State.Family==T.K,TEXT("start fresh with real rig")))return;
  Range.Start(F);
  if(!Check(Range.Current.Live()&&Range.Current.Limit==10.,TEXT("ten-second study")))return;
  T.Health=F.HP;T.Shield=F.Shield;T.Finds=F.BenchFX.Finds;T.Kills=P->Kills;T.Count=0;
  Next(10);return;
 }
 if(T.Stage==10){
  if(!Check(F.Bots.Num()==1&&F.Bots[0].Shell&&F.Bots[0].Shell->Wings&&
    F.Bolts.IsEmpty()&&F.Zones.IsEmpty()&&F.HP==T.Health&&F.Shield==T.Shield&&F.BenchFX.Finds==T.Finds&&
    P->Kills==T.Kills,TEXT("harmless demonstration")))return;
  auto& B=F.Bots[0];auto& S=B.Shell->State;auto& W=*B.Shell->Wings;
  if(S.Telling&&W.PracticeIndex==0&&B.Wind<B.WindMax*.42f&&!T.Count){
   T.Count=1;View(TEXT("Study"));
  }else if(S.Telling&&W.PracticeIndex==0&&T.Count==1&&B.Wind<B.WindMax*.27f){
   F.Damage(0,17.f,true);T.Count=2;
   if(!Check(S.Cracks==1&&!BonusPart(F,B)&&B.HP==B.Max,TEXT("study critical without progression")))return;
  }else if(S.Telling&&W.PracticeIndex==2&&B.Wind<B.WindMax*.45f&&T.Count==2){
   F.Damage(0,B.Max*.12f);F.Damage(0,B.Max*.12f);T.Count=3;
   if(!Check(S.Cracks==2&&!BonusPart(F,B),TEXT("repeat body damage grounds the target")))return;
  }
  if(!Range.Current.Done)return;
  if(!Check(T.Count==3&&W.PracticeIndex==2&&S.Releases==1&&S.Cracks==2&&W.Cast.Shots==2&&
    Range.Runs[Range.Slot].Setup.Wing==T.K&&Range.Runs[Range.Slot].Score.Done&&
    T.Saved==Bytes(T.Parked.Get()),TEXT("two counters and a harmless release, profile intact")))return;
  ++T.Completed;Next(11);return;
 }
 if(T.Stage==11){
  Key(EKeys::Gamepad_DPad_Right,.15f);
  if(E<.49f)return;
  if(!Check(Range.Console&&Range.Next.Wing==T.K,TEXT("reopen range desk")))return;
  if(T.K==Glass){T.K=Bell;Next(8);return;}
  Next(12);return;
 }
 if(T.Stage==12){
  if(At(.14f)){F.Pointer.Synthetic=true;F.Pointer.Px=650;F.Pointer.Py=555;F.Pointer.Inject=true;}
  if(At(.46f)){
   if(!Check(Range.Console&&!Range.Next.Wing&&Range.Next.Lane==0,TEXT("pointer restores ordinary plates")))return;
   F.Pointer.Synthetic=false;
  }
  Key(EKeys::Gamepad_Special_Left,.64f);
  if(E<.99f)return;
  if(!Check(!Range.Active&&!F.Practice&&!F.Story&&F.P.Get()==T.Parked.Get()&&T.Saved==Bytes(F.P.Get())&&
     T.Seats==2&&T.Counters==8&&T.Arrivals==2&&T.Prizes==2&&T.Completed==2&&T.Views==12,
     TEXT("exit and report")))return;
  Finish(true,TEXT("complete"));
 }
}
#endif
