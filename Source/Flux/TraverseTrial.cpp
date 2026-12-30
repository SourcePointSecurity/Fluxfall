#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Campaign.h"
#include "Wildhunt.h"
#include "FoldedCourt.h"
#include "PetLaurel.h"
#include "WardenCrest.h"
#include "CrewRules.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMemory.h"
#include "UnrealClient.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "UObject/StrongObjectPtr.h"

// Controller-only endurance pilot. No save files, direct aim, spawn overrides,
// damage injections, point edits or teleports. A longer run can be requested
// with -TraverseCount=24. This fixture is excluded from Shipping builds.
namespace Traverse
{
 struct FTiming
 {
  TArray<float> Samples;
  int Hitches=0,Major=0,Frames=0;
  double Sum=0;
  float High=0;
  void Add(double Elapsed){
   if(Elapsed<=0)return;
   const float Ms=float(Elapsed*1000);
   Samples.Add(Ms);++Frames;Sum+=Ms;High=FMath::Max(Ms,High);
   Hitches+=Ms>50;Major+=Ms>100;
  }
  void Log(int Wave){
   if(!Samples.Num())return;
   Samples.Sort();
   auto Quantile=[&](int Q){return Samples[(Samples.Num()-1)*Q/100];};
   UE_LOG(LogTemp,Display,TEXT("Traverse timings wave=%d frames=%d mean=%.3f p50=%.3f p95=%.3f p99=%.3f peak=%.3f over50=%d over100=%d"),
     Wave,Frames,Sum/Frames,Quantile(50),Quantile(95),Quantile(99),High,Hitches,Major);
  }
 };
 // Full inventories are only copied when an enemy downs the player. Check
 // the serialized roll fields too, since the item and its count can survive
 // while a favorite, engraving, spell catalyst or rolled bonus is lost.
 struct FRecovery
 {
  TStrongObjectPtr<UFluxSave> Snapshot;
  int Books=0,Sparks=0;

  void Take(UFluxSave& P){
   Snapshot.Reset(DuplicateObject<UFluxSave>(&P,GetTransientPackage()));
  }
  const TCHAR* Error(const UFluxSave& P){
   if(!Snapshot.IsValid())return TEXT("missing recovery snapshot");
   for(const TCHAR* Key:{TEXT("Owned"),TEXT("Rolls"),TEXT("GunXP"),TEXT("Spellbooks"),TEXT("EquippedSpells"),
     TEXT("MasteryPaths"),
     TEXT("TrainingGoal"),
     TEXT("Sparks"),TEXT("Alloy"),TEXT("TrekHall"),TEXT("TrekLane"),TEXT("TrekGun"),TEXT("TrekReserve"),TEXT("TrekFreshOpening"),
     TEXT("WardenCrests"),TEXT("CrestThrough"),TEXT("Equipped"),TEXT("Plate"),TEXT("PlateStock"),
     TEXT("Lining"),TEXT("PlateOrder"),TEXT("PlatePhase"),TEXT("PetSlot"),TEXT("PetXP"),TEXT("PetMedals"),
     TEXT("PetTrees"),TEXT("ClassTraining"),TEXT("WeaponTraining"),TEXT("OperatorTraining"),TEXT("SpellTraining"),
    TEXT("ArmorTraining"),TEXT("SkillRanks"),TEXT("PlateWave"),TEXT("Spec"),TEXT("Hero"),
    TEXT("HeroRanks"),TEXT("HeroPaths"),TEXT("HeroChoices"),TEXT("OutfitIds"),TEXT("Skins"),
    TEXT("StyleBits"),TEXT("WeaponRanks")}){
    const auto* Property=FindFProperty<FProperty>(UFluxSave::StaticClass(),Key);
    if(!Property||!Property->HasAnyPropertyFlags(CPF_SaveGame)||!Property->Identical_InContainer(Snapshot.Get(),&P))return Key;
   }
   // Compare only the persistent members of the newer equipment records.
   // A range loan, the active power and derived armor benefits are session state.
   auto Retained=[&](const TCHAR* Key,int32 Required){
    const auto* Group=FindFProperty<FStructProperty>(UFluxSave::StaticClass(),Key);
    if(!Group||!Group->Struct||!Group->HasAnyPropertyFlags(CPF_SaveGame))return false;
    const void* Before=Group->ContainerPtrToValuePtr<void>(Snapshot.Get());
    const void* After=Group->ContainerPtrToValuePtr<void>(&P);
    int32 Compared=0;
    for(TFieldIterator<FProperty> Member(Group->Struct);Member;++Member){
     if(!Member->HasAnyPropertyFlags(CPF_SaveGame)||Member->HasAnyPropertyFlags(CPF_Transient))continue;
     if(!Member->Identical_InContainer(Before,After))return false;
     ++Compared;
    }
    return Compared>=Required;
   };
   if(!Retained(TEXT("Vocation"),4))return TEXT("Vocation");
   if(!Retained(TEXT("Bench"),8))return TEXT("Bench");
   if(!Retained(TEXT("Attire"),6))return TEXT("Attire");
   if(!Retained(TEXT("Edges"),7))return TEXT("Edges");
   if(!Retained(TEXT("Kits"),3))return TEXT("Kits");
   const auto* Array=FindFProperty<FArrayProperty>(UFluxSave::StaticClass(),TEXT("Spellbooks"));
   const auto* Stock=FindFProperty<FIntProperty>(UFluxSave::StaticClass(),TEXT("Sparks"));
   if(!Array||!Stock)return TEXT("changed profile layout");
   Books=FScriptArrayHelper(Array,Array->ContainerPtrToValuePtr<void>(&P)).Num();
   Sparks=Stock->GetPropertyValue_InContainer(&P);
   Snapshot.Reset();
   return nullptr;
  }
 };
 // A capsule can walk into a gap smaller than the navigation grid's margin.
 // If the chase points through a wall, walk back out on a measured free line.
 // No pawn movement calls here. The normal left-stick path follows Steering.
 struct FDetour
 {
  FVector Anchor=FVector::ZeroVector,Origin=FVector::ZeroVector,Steering=FVector::ZeroVector;
  float StillSince=-1,Started=0,RetryAt=0,ReportAt=0;
  double Distance=0;
  int Tries=0;
  bool Active() const {return Distance>0;}
  bool Stuck(float T) const {return StillSince>=0&&T-StillSince>=1.6f;}
  void Finish(const AField& F,FVector Here,const TCHAR* Reason){
   UE_LOG(LogTemp,Display,TEXT("Traverse egress age=%.2f reason=%s travel=%.1f at=%s"),
    F.Age,Reason,FVector::Dist2D(Here,Origin),*Here.ToCompactString());
   Anchor=Here;StillSince=F.Clock;RetryAt=F.Clock+.65f;Distance=0;
  }
  void Step(AField& F,const FFluxNav& Nav,FVector Here,float Idle,int Chase,int Target,bool Aligned){
   const float T=F.Clock;
   if(StillSince<0||FVector::DistSquared2D(Here,Anchor)>90.*90.){Anchor=Here;StillSince=T;}
   if(Active()){
    const double Travel=(Here-Origin)|Steering;
    // Rejoin in the open, not on the first isolated cell beside a jamb.
    const FVector Side(-64.*Steering.Y,64.*Steering.X,0.);
    if(Travel>=240.&&!Nav.Walkable(Origin)&&Nav.Walkable(Here)&&
       Nav.Walkable(Here-Side)&&Nav.Walkable(Here+Side))Finish(F,Here,TEXT("grid"));
    else if(Travel>=Distance)Finish(F,Here,TEXT("clear"));
    else if(T-Started>2.4f)Finish(F,Here,TEXT("limit"));
    return;
   }
   // Do not perturb a moving pilot, a planned defeat, or an ongoing duel.
   if(Idle<5.f||T<RetryAt||!Stuck(T)||Chase<0||!F.GetCharacterMovement()->IsMovingOnGround())return;
   if(Target>=0&&(F.HasBoss||(Aligned&&Idle<12.f)))return;
   float Radius,Half;
   F.GetCapsuleComponent()->GetScaledCapsuleSize(Radius,Half);
   // Leave skin on the floor and touching walls for a tangential probe.
   const auto Shape=FCollisionShape::MakeCapsule(Radius-2.f,Half-3.f);
   const FCollisionQueryParams Query(NAME_None,false,&F);
   FVector Best=FVector::ZeroVector;
   double Score=0;
   for(int I=0;I<16;++I){
    const FVector Dir=FRotator(0,22.5*I,0).Vector();
    FHitResult Hit;
    const bool Wall=F.GetWorld()->SweepSingleByChannel(Hit,Here,Here+Dir*860.,FQuat::Identity,ECC_Pawn,Shape,Query);
    const double Run=(Wall?Hit.Distance:860.)-60.;
    if(Run<140.)continue;
    const double Value=Run+(Nav.Walkable(Here+Dir*Run)?120.:0.)-((Dir|Steering)>.87?240.:0.);
    if(Value>Score){Score=Value;Best=Dir;Distance=Run;}
   }
   ++Tries;RetryAt=T+3.f;
   if(Active()||Tries<=2||Tries%5==0){
    UE_LOG(LogTemp,Display,TEXT("Traverse detour wave=%d age=%.2f idle=%.2f still=%.2f try=%d at=%s grid=%d chase=%d target=%d aligned=%d ammo=%d move=%s cm=%.0f"),
     F.P->Wave,F.Age,Idle,T-StillSince,Tries,*Here.ToCompactString(),int(Nav.Walkable(Here)),F.Bots[Chase].Type,
     Target>=0?F.Bots[Target].Type:-1,int(Aligned),F.Ammo,*Best.ToCompactString(),Distance);
   }
   Origin=Here;Started=T;Steering=Best;
  }
 };
 struct FPilot
 {
  bool Ended=false,Down=false,Combat=false,Awaiting=false,Invert=false;
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Campaign,Journey;
  TArray<FKey> Queue;
  FKey Pressed;
  int Index=0,Goal=8,Reached=0,Room=0,Attempts=0,Deaths=0,Shots=0,Spells=0,CastCount=0;
  int Ammo=0,Keys=0,Axes=0,Hunts=0,Changed=0,Peak=0,Kills=0,Cat=0,Orders=0;
  int Guns=0,Chapters=0,Masks=0,Forms=0;
  int Partner=1,OperatorId=1,Setback=0,LastBoss=-1;
  bool Reverse=false,WaitForDefeat=false,Retried=false;
  float Next=0,Watch=0,CastAt=0,NextPath=0,Entered=0;
  double Wall=0,Travel=0;
  FVector Before=FVector::ZeroVector;
  FFluxNav Nav;
  FDetour Detour;
  TSet<int> Layouts,Species;
  TSet<FString> Areas;
  FTiming RoomTime,All;
  float WardenTime=0,WardenLife=0,Low=0,KnockTime=-1;
  int WardenShots=0,WardenSpells=0,Alerts=0;
  bool StageShot=false,Plan=false,Fitted=false,Paired=false;
  FRecovery Recovery;
  int32 LossGuns=0,LossKills=0,LossLevel=0,LossBond=0,LossPaid=0;
  int32 LossXP=0,LossTrek=0,LossLayout=0,LossBits=0,LossGunMK=0;
  void QueueKey(FKey K){Queue.Add(K);}
  void Schedule(float Start){
   Next=Start;Index=0;Queue.Reset();
  }
  void Show(AField& F,const TCHAR* Name){
   if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString::Printf(TEXT("Traverse%02d"),Room)+Name+TEXT(".png")),false,false);
  }
  void Stop(AField& F,const TCHAR* Issue=nullptr){
   if(Ended)return;
   Ended=true;
   All.Log(0);
   if(Issue||!F.P){
    F.TrialFail=true;
    UE_LOG(LogTemp,Error,TEXT("Traverse complete FAIL %s t=%.2f entered=%d cleared=%d deaths=%d enemies=%d left=%d age=%.1f hp=%.1f ready=%d menu=%d tree=%d desk=%d pets=%d pending=%d action=%d"),
     Issue?Issue:TEXT("no player"),F.Clock,Room,Reached,Deaths,F.Bots.Num(),F.Left,F.Age,F.HP,int(F.Ready),
     int(F.Menu),int(F.Tree),int(F.TalentDesk.Active),int(F.PetDesk.Active),int(F.Trek.Pending),Index);
   }else{
    const auto& P=*F.P;
    UE_LOG(LogTemp,Display,TEXT("Traverse complete PASS districts=%d layouts=%d regions=%d keeps=%d kills=%d level=%d mk=%d weapons=%d warden=%d hunts=%d forms=%d masks=%x deaths=%d skills=%d bond=%d shots=%d spells=%d travel=%.1f species=%d peak=%d buttons=%d axes=%d time=%.1f saves=0 invert=%d medals=%d paired=%d crests=%d partner=%d operator=%d setback=%d reverse=%d"),
     Reached,Layouts.Num(),Areas.Num(),P.TrekPaid,P.Kills,P.Level,P.GunLevel(0),P.Owned.Num(),P.BossKills,Hunts,Forms,Masks,
     Deaths,Changed,FieldPet::Level(FieldPet::XP(P,Partner)),Shots,Spells,Travel,Species.Num(),Peak,Keys,Axes,F.Clock,int(Invert),PetLaurel::Medals(P,Partner),int(Paired),WardenCrest::Learned(P),Partner,OperatorId,Setback,int(Reverse));
   }
   FPlatformMisc::RequestExit(false);
  }
 };
}

void FluxTraverseTrial(AField& F,float Previous)
{
 using namespace Traverse;
 static FPilot J;
 if(J.Owner.Get()!=&F||Previous<=0){J={};J.Owner=&F;}
 if(J.Ended)return;
 const double Now=FPlatformTime::Seconds(),Elapsed=Now-J.Wall;
 J.Wall=Now;
 const bool Live=J.Combat;
 J.Combat=false;
 const float T=F.Clock,Dt=T-Previous;
 const auto* Args=FCommandLine::Get();
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||!PC||!F.P||F.Automation||F.TrialFail||F.SaveFail||F.Practice||F.Story||F.Proof.Active||
    F.P->ReadOnly()||F.P->SaveRevision()||F.P->GetOuter()!=GetTransientPackage()||
    !FParse::Param(Args,TEXT("FluxTrial"))||!FParse::Param(Args,TEXT("FluxTraverse"))||
    !FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("NoGamepad"))||
     FParse::Param(Args,TEXT("FluxResume"))){J.Stop(F,TEXT("transient test profile required"));return;}
 auto& P=*F.P;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Axis=[&](FKey K,float V){
  if(V!=0)++J.Axes;
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,V,Dt,1,FPlatformTime::Cycles64()));
 };
 auto Key=[&](FKey K,bool Push){
  if(Push)++J.Keys;
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Push?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Hold=[&](FKey K,bool Push){if(PC->IsInputKeyDown(K)!=Push)Key(K,Push);};
 auto Rest=[&](){
  for(const auto& K:{EKeys::Gamepad_RightX,EKeys::Gamepad_RightY,EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,
    EKeys::Gamepad_RightTriggerAxis,EKeys::Gamepad_LeftTriggerAxis})Axis(K,0);
  for(const auto& K:{EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Right,
    EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_RightShoulder,EKeys::Gamepad_DPad_Down})Hold(K,false);
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,Y=EKeys::Gamepad_FaceButton_Top,B=EKeys::Gamepad_FaceButton_Right;
 const auto RT=EKeys::Gamepad_RightTrigger,LT=EKeys::Gamepad_LeftTrigger,RB=EKeys::Gamepad_RightShoulder;
 const auto Start=EKeys::Gamepad_Special_Right,Up=EKeys::Gamepad_DPad_Up;
 if(!J.Campaign.IsValid()){
  // The legacy FluxTrial campaign owns its extra rehearsal gun. The
  // independently created Expedition must enter with only the starter pair.
  if(F.Ready||P.JourneyId!=0||P.Kills||P.Owned.Num()!=3){J.Stop(F,TEXT("stock title"));return;}
  J.Campaign=&P;
  FParse::Value(Args,TEXT("TraverseCount="),J.Goal);
  J.Goal=FMath::Clamp(J.Goal/4,1,30)*4;
  J.Schedule(.38f);
  J.Invert=FParse::Param(Args,TEXT("TraverseInvert"));
  J.Plan=FParse::Param(Args,TEXT("TraversePairs"));
  if(J.Invert)J.QueueKey(EKeys::Gamepad_RightThumbstick);
  FParse::Value(Args,TEXT("TraversePartner="),J.Partner);
  FParse::Value(Args,TEXT("TraverseOperator="),J.OperatorId);
  FParse::Value(Args,TEXT("TraverseSetback="),J.Setback);
  J.Reverse=FParse::Param(Args,TEXT("TraverseReverse"));
  if(!FieldPet::Valid(J.Partner)||!Crew::Valid(J.OperatorId)||J.Setback<0||J.Setback>J.Goal||
      (J.Setback>0&&J.Setback%4==0)){J.Stop(F,TEXT("invalid controller route"));return;}
  for(const auto& K:{Up,EKeys::Gamepad_DPad_Right,A})J.QueueKey(K);
  for(int N=0;N<J.OperatorId;++N)J.QueueKey(RB);
  J.QueueKey(A);
 }
 if(T>J.Goal*192.f+70.f){J.Stop(F,TEXT("time budget"));return;}
 if(J.Index<J.Queue.Num()||J.Pressed.IsValid()){
  if(T<J.Next)return;
  if(J.Pressed.IsValid()){
   Key(J.Pressed,false);J.Pressed=FKey();J.Next=T+.19f;
  }else{
   J.Pressed=J.Queue[J.Index++];Key(J.Pressed,true);J.Next=T+.087f;
  }
  return;
 }
 if(T<J.Next)return;
 if(!J.Journey.IsValid()){
  if(!F.Ready||!F.Trek.Choosing(F)||P.JourneyId!=1||P.Hero!=J.OperatorId||P.Equipped!=0||P.Kills||P.Owned.Num()!=2){
   J.Stop(F,TEXT("journey signup"));return;
  }
  if(P.PetSlot!=FieldPet::Cirrus||F.Pets.Id!=FieldPet::Cirrus){
   J.Stop(F,TEXT("fresh Expedition must start with Cirrus"));return;
  }
  J.Journey=&P;
 }
 if((F.Tune[4]<0)!=J.Invert){J.Stop(F,TEXT("vertical setting lost"));return;}
 if(J.Journey.Get()!=&P||!J.Campaign.IsValid()||J.Campaign->Kills!=0||J.Campaign->Owned.Num()!=3||
    !F.Ready||F.Menu||P.Equipped!=0||P.JourneyId!=1||P.Hero!=J.OperatorId||P.Kills<J.Kills||
    P.Owned.Num()<J.Guns||P.Wave<J.Reached+1||P.Wave>J.Reached+2){
  J.Stop(F,TEXT("journey or menu drift"));return;
 }
 if(F.Dead||F.Wait>0||F.Clear){
  Rest();
  if(F.Dead&&!J.Down){
   J.Down=true;J.Deaths++;J.Recovery.Take(P);
   J.LossGuns=P.Owned.Num();J.LossKills=P.Kills;J.LossLevel=P.Level;J.LossXP=P.XP;J.LossPaid=P.TrekPaid;
   J.LossTrek=P.TrekSeals;J.LossLayout=F.LayoutSeed;J.LossBits=P.CourtBits;
   J.LossGunMK=P.GunXP[0];J.LossBond=FieldPet::XP(P,J.Partner);
   UE_LOG(LogTemp,Display,TEXT("Traverse defeat wave=%d deaths=%d age=%.1f left=%d hp=%.2f"),J.Room,J.Deaths,F.Age,F.Left,F.HP);
   if(J.Attempts>7){J.Stop(F,TEXT("repeated defeat"));return;}
  }
  if(F.Clear&&J.Reached<J.Room){
   if(P.Wave!=J.Room+1||P.TrekPaid!=J.Room/4||P.BossKills!=J.Room/4||P.CrestThrough!=J.Room/4||
      P.EliteRewardWave!=J.Room||P.Kills<=J.Cat||F.Trek.Receipt.IsEmpty()||P.Owned.Num()<=2||
      J.Orders!=J.Room||!P.PetSlot||!P.WeaponTraining[0]||!P.SpellTraining[0]||!P.SpellTraining[1]){
    J.Stop(F,TEXT("reward or encounter missing"));return;
   }
   J.Reached=J.Room;J.RoomTime.Log(J.Room);
   if(J.Room%4==0){
    const auto& Mark=F.BossPact;
    UE_LOG(LogTemp,Display,TEXT("Traverse warden wave=%d hp=%.0f player_low=%.0f duration=%.2f ammo=%d spells=%d calls=%d dodged=%d broken=%d stamps=%d duel=%.2f cracks=%d"),
     J.Room,J.WardenLife,J.Low,T-J.WardenTime,J.Shots-J.WardenShots,J.Spells-J.WardenSpells,
     Mark.Score.Placed,Mark.Score.Won-Mark.Score.Cancelled,Mark.Score.Cancelled,Mark.Prize.Press.Stamps,(J.KnockTime<0?T:J.KnockTime)-J.WardenTime,Mark.Guard.Cracks);
   }
   if(F.Pursuers.Victory){
    ++J.Hunts;
    if(F.Pursuers.Convergence)++J.Forms;
   }
   UE_LOG(LogTemp,Display,TEXT("Traverse clear wave=%d area=%s boss=%d level=%d mk=%d guns=%d kills=%d alloy=%d pet=%d hunt=%d age=%.2f elapsed=%.2f memory_mb=%.1f slots=%d"),
    J.Room,*F.District,F.BossType,P.Level,P.GunLevel(0),P.Owned.Num(),P.Kills,P.Alloy,FieldPet::XP(P,J.Partner),F.Pursuers.Kind,
    F.Age,T-J.Entered,double(FPlatformMemory::GetStats().UsedPhysical)/1048576.,F.GetWorld()->GetCurrentLevel()->Actors.Num());
   if(J.Room==J.Goal){
    const bool Pass=J.Layouts.Num()==J.Goal&&J.Areas.Num()>=J.Goal/2&&J.Hunts>=J.Goal/4&&J.Spells>=J.Goal&&
     J.Shots>=J.Goal*12&&J.Chapters==J.Goal/4&&P.TrekPaid==J.Goal/4&&J.Travel>2000&&P.Level>1&&P.GunLevel(0)>1&&
     J.Axes>600&&J.Keys>=30&&FieldPet::XP(P,J.Partner)>0&&J.Peak>3&&J.All.Frames>=200&&(!J.Plan||J.Paired)&&(!J.Setback||J.Retried);
    J.Stop(F,Pass?nullptr:TEXT("coverage below expected"));return;
   }
  }
  return;
 }

 if(F.Trek.Choosing(F)){
  Rest();
  if(!F.Trek.Neutral)return;
  if(J.Awaiting){J.Stop(F,TEXT("contract not signed"));return;}
  J.Schedule(T+.15f);
  if((Driftbound::Hall(P.Wave)%3==2)!=J.Reverse)J.QueueKey(EKeys::Gamepad_DPad_Right);
  else if(F.Trek.Find<0&&F.Trek.Reserve.Count)J.QueueKey(EKeys::Gamepad_DPad_Left);
  J.QueueKey(A);J.Awaiting=true;
  return;
 }
 if(F.AirGate.Open){
  Rest();
  J.Schedule(T+.4f);J.QueueKey(A);return;
 }
 if(J.Awaiting){
  J.Awaiting=false;
  if(!Driftbound::Signed(P)||!P.TrekFreshOpening||F.Trek.Pending||P.TrekPaid!=J.Reached/4){J.Stop(F,TEXT("invalid contract"));return;}
  // Spend earned points through the same menus that ship to the player.
  J.Schedule(T+.15f);
  if(P.Wave==1){
   for(const auto& K:{Up,A,RT})J.QueueKey(K);
   // The desk starts on the equipped partner. Y on that same card would
   // dismiss the starter, so press it only after choosing a different pet.
   int Card=FieldPet::Valid(P.PetSlot)?P.PetSlot:FieldPet::Faro;
   for(int N=0;Card!=J.Partner&&N<FieldPet::Count;++N){
    J.QueueKey(RB);Card=FieldPet::Pick(Card,1);
   }
   if(Card!=J.Partner){J.Stop(F,TEXT("partner missing from pet carousel"));return;}
   if(P.PetSlot!=J.Partner)J.QueueKey(Y);
   J.QueueKey(A);J.QueueKey(Start);
  }
  if(J.Plan&&!J.Fitted&&FieldPet::Level(FieldPet::XP(P,J.Partner))==12){
   J.Fitted=true;
   for(const auto& K:{Up,RT,EKeys::Gamepad_LeftThumbstick,A,Start})J.QueueKey(K);
  }
  for(const auto& K:{Up,LT,A})J.QueueKey(K);
  for(int N=0;N<5;++N){
   if(N)J.QueueKey(RB);
   if(N==0&&P.Level==1)continue;
   J.QueueKey(Y);J.QueueKey(RT);
  }
  J.QueueKey(Start);
  ++J.Chapters;return;
 }
 if(J.Fitted){
  if(PetLaurel::Route(FieldPet::Code(P,J.Partner))!=0){J.Stop(F,TEXT("unable to train pair"));return;}
  if(!J.Paired&&F.Pets.Pair==0&&F.Pets.Assists>0){
   J.Paired=true;
   UE_LOG(LogTemp,Display,TEXT("Traverse paired wave=%d medals=%d assists=%d"),P.Wave,PetLaurel::Medals(P,J.Partner),F.Pets.Assists);
  }
 }
 const bool ActiveRoom=F.Trek.Mode(F)&&!F.Trek.Pending&&F.Trek.Room==P.Wave&&Driftbound::Signed(P)&&!F.Aviary.Active();
 if(!ActiveRoom||P.PetSlot!=J.Partner||P.Rank(0)!=1||!P.WeaponTraining[0]||!P.OperatorTraining[J.OperatorId]||
    !P.SpellTraining[0]||!P.SpellTraining[1]||P.Owned.Num()<2){
  UE_LOG(LogTemp,Display,TEXT("Traverse loadout live=%d pet=%d core=%d gun=%d pilot=%d spells=%d/%d"),
    int(ActiveRoom),P.PetSlot,P.Rank(0),P.WeaponTraining[0],P.OperatorTraining[J.OperatorId],P.SpellTraining[0],P.SpellTraining[1]);
  J.Stop(F,TEXT("starter training or active journey"));return;
 }
 const FVector Here=F.GetActorLocation(),Eye=F.Eye->GetComponentLocation();
 if(Here.ContainsNaN()||Eye.ContainsNaN()||F.GetControlRotation().ContainsNaN()||
    !FMath::IsFinite(F.HP)||!FMath::IsFinite(F.Magic.Mana)||!FMath::IsFinite(F.Magic.Cooldown[0])||
    Here.Z<-600||F.HP<0||F.Ammo<0||F.Ammo>P.Magazine()){
  J.Stop(F,TEXT("player collision or combat value"));return;
 }
 if(J.Room!=P.Wave||J.Down){
  if(J.Down){
   if(F.LayoutSeed!=J.LossLayout||P.Owned.Num()!=J.LossGuns||P.Kills!=J.LossKills||P.Level!=J.LossLevel||
      P.XP!=J.LossXP||P.TrekSeals!=J.LossTrek||P.CourtBits!=J.LossBits||P.GunXP[0]!=J.LossGunMK||
      FieldPet::XP(P,J.Partner)!=J.LossBond||P.TrekPaid!=J.LossPaid){
    J.Stop(F,TEXT("lost progress on retry"));return;
   }
   if(const TCHAR* Problem=J.Recovery.Error(P)){J.Stop(F,Problem);return;}
   UE_LOG(LogTemp,Display,TEXT("Traverse retained wave=%d rolls=%d books=%d equipped=%d weapons=%d alloy=%d sparks=%d"),
    J.Room,P.Rolls.Num(),J.Recovery.Books,P.Equipped,P.Owned.Num(),P.Alloy,J.Recovery.Sparks);
   if(J.WaitForDefeat&&J.Room==J.Setback){J.WaitForDefeat=false;J.Retried=true;}
   J.Down=false;
  }else{
   if(J.Room+1!=P.Wave||F.HasBoss!=(P.Wave%4==0)||J.Layouts.Contains(F.LayoutSeed)){
    J.Stop(F,TEXT("repeated layout or wrong boss schedule"));return;
   }
   if(J.LastBoss==F.BossType){J.Stop(F,TEXT("boss repeated on adjacent sectors"));return;}
   J.LastBoss=F.BossType;
   J.Room=P.Wave;J.Attempts=0;J.Entered=T;J.Cat=P.Kills;J.RoomTime={};
   J.Layouts.Add(F.LayoutSeed);J.Areas.Add(F.District);
   J.Changed=FluxTalent::Spent(P.WeaponTraining[0])+FluxTalent::Spent(P.OperatorTraining[J.OperatorId])+
    FluxTalent::Spent(P.ClassTraining[P.Spec])+FluxTalent::Spent(P.SpellTraining[0])+FluxTalent::Spent(P.SpellTraining[1]);
  }
  ++J.Attempts;J.Watch=T;J.NextPath=0;J.CastAt=T;J.Ammo=F.Ammo;J.CastCount=0;
  J.Before=Here;J.Nav.Init(F.GetWorld());J.Detour={};
  J.Low=F.HP;J.WardenTime=T;J.KnockTime=-1;J.WardenShots=J.Shots;J.WardenSpells=J.Spells;J.Alerts=0;J.StageShot=false;
  J.WardenLife=F.Bots.Num()?F.Bots[0].Max:0;
  if(P.Wave>=Driftbound::ForecastStart){
   if(!P.TrekForecast||F.Anomaly!=Driftbound::Anomaly(uint32(P.CampaignSeed),P.Wave)||
      F.Contract!=Driftbound::Bounty(uint32(P.CampaignSeed),P.Wave)){
    J.Stop(F,TEXT("district conditions changed from forecast"));return;
   }
  }
  UE_LOG(LogTemp,Display,TEXT("Forecast wave=%d attempt=%d effect=%d bounty=%d"),P.Wave,J.Attempts,F.Anomaly,F.Contract);
  UE_LOG(LogTemp,Display,TEXT("Traverse start wave=%d seed=%d attempt=%d area=%s stance=%d warden=%d tier=%d training=%d loadout=%d"),
    J.Room,F.LayoutSeed,J.Attempts,*F.District,P.TrekLane,F.BossType,P.Rarity(0),J.Changed,P.PetSlot);
 }
 if(Live&&F.Age>1.f){J.RoomTime.Add(Elapsed);J.All.Add(Elapsed);}
 J.Combat=true;J.Low=FMath::Min(J.Low,F.HP);
 if(F.HasBoss){
  if(J.KnockTime<0&&F.BossPact.Defeated)J.KnockTime=T;
  if(!J.StageShot&&F.Age>2.67f){J.StageShot=true;J.Show(F,TEXT("Duel"));}
  else if(F.BossPact.Score.Live&&J.Alerts<F.BossPact.Score.Placed){
   J.Alerts=F.BossPact.Score.Placed;J.Show(F,J.Alerts==1?TEXT("Tell"):TEXT("Final"));
  }
 }
 J.Peak=FMath::Max(J.Peak,F.Bots.Num());
 if(P.Kills>J.Kills){
  if(J.Detour.Active())J.Detour.Finish(F,Here,TEXT("kill"));
  J.Detour={};J.Kills=P.Kills;J.Watch=T;
 }
 if(T-J.Watch>100){
  UE_LOG(LogTemp,Display,TEXT("Traverse no progress wave=%d at=%s age=%.1f hp=%.1f left=%d"),J.Room,*Here.ToCompactString(),F.Age,F.HP,F.Left);
  for(const auto& Enemy:F.Bots)UE_LOG(LogTemp,Display,TEXT("Traverse remaining type=%d hp=%.1f at=%s"),Enemy.Type,Enemy.HP,*Enemy.Pos.ToCompactString());
  J.Stop(F,TEXT("100 seconds without a kill"));return;
 }
 J.Guns=P.Owned.Num();
 J.Travel+=FVector::Dist2D(Here,J.Before);
 J.Before=Here;
 J.Shots+=FMath::Max(0,J.Ammo-F.Ammo);J.Ammo=F.Ammo;
 const int Count=F.Magic.Casts[0]+F.Magic.Casts[1];
 J.Spells+=FMath::Max(0,Count-J.CastCount);J.CastCount=Count;
 int Target=-1,Chase=-1,Near=0;
 double Best=1.e9,Closest=1.e9,Range=1.e9;
 FVector Aim=FVector::ZeroVector;
 for(int I=0;I<F.Bots.Num();++I){
  const auto& N=F.Bots[I];
  if(N.Pos.ContainsNaN()||!FMath::IsFinite(N.HP)){J.Stop(F,TEXT("enemy location or health"));return;}
  J.Species.Add(N.Type);
  if(N.Court.Kind)J.Masks|=1<<N.Court.Kind;
  if(N.Principal()&&J.Orders!=J.Room){
   if(N.Type!=F.BossType){J.Stop(F,TEXT("wrong physical boss"));return;}
   J.Orders=J.Room;
   if(F.HasBoss||J.Room==6||J.Room==17)J.Show(F,TEXT("Boss"));
  }
  const double D=FVector::Dist2D(Here,N.Pos);
  if(D<Closest){Closest=D;Chase=I;}
  if(D<990)++Near;
  const bool Mask=N.Court.Casting&&N.Wind>0;
  const double Score=D*(Mask?.44:N.Boss()&&D>580?.80:1.);
  if(Score>=Best||D>10600)continue;
  for(int Slot:{3,2,1}){
   const FVector Point=Slot==3&&Mask?FoldedCourt::Face(N):Slot==3&&N.Boss()?Wildhunt::Aim(N):Wildhunt::Sample(N,Slot).Center;
   if(F.GetWorld()->LineTraceTestByChannel(Eye,Point,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
   Best=Score;Target=I;Range=D;Aim=Point;break;
  }
 }
 // Let ordinary enemies defeat the player after an earned kill. Leave the
 // controller neutral until the real retry path restarts the same district.
 if(J.Setback==J.Room&&!J.Retried&&P.Kills>J.Cat){
  if(!J.WaitForDefeat)UE_LOG(LogTemp,Display,TEXT("Traverse rest wave=%d kills=%d"),J.Room,P.Kills);
  J.WaitForDefeat=true;Rest();return;
 }
 const bool Visible=Target>=0,Leader=Visible&&F.Bots[Target].Boss();
 FVector Walk=FVector::ZeroVector;
 if(!Visible&&Chase>=0){
  if(T>=J.NextPath){J.Nav.Update(F.Bots[Chase].Pos);J.NextPath=T+.32f;}
  Walk=J.Nav.Direction(Here);
  if(Walk.IsNearlyZero())Walk=(F.Bots[Chase].Pos-Here).GetSafeNormal2D();
 }
 const FRotator Look=F.GetControlRotation();
 const auto Heading=FRotator(0,Look.Yaw,0);
 bool Aligned=false;
 float Horizontal=0,Vertical=0;
 if(Visible||Chase>=0){
  const FRotator Need=Visible?(Aim-Eye).Rotation():Walk.Rotation();
  auto Steer=[&](double Error,double Rate){
   const double W=FMath::Max(3.,Rate*FMath::Max(.03,double(Dt)*1.75))*(1.-.4*F.Aim);
   if(FMath::Abs(Error)<.16)return 0.f;
   return float(FMath::Sign(Error)*(.40+.60*FMath::Min(1.,FMath::Abs(Error)/W)));
  };
  Horizontal=Steer(FRotator::NormalizeAxis(Need.Yaw-Look.Yaw),225.);
  Vertical=Steer(FRotator::NormalizeAxis(Need.Pitch-Look.Pitch),165.);
  Aligned=Visible&&(Look.Vector()|Need.Vector())>.9993;
 }
 J.Detour.Step(F,J.Nav,Here,T-J.Watch,Chase,Target,Aligned);
 if(T-J.Watch>=15.f&&T>=J.Detour.ReportAt&&(!F.HasBoss||T-J.Watch>=45.f)){
  J.Detour.ReportAt=T+20.f;
  UE_LOG(LogTemp,Display,TEXT("Traverse stall wave=%d idle=%.2f at=%s grid=%d still=%.2f chase=%d target=%d aligned=%d ammo=%d shots=%d casts=%d detours=%d"),
   J.Room,T-J.Watch,*Here.ToCompactString(),int(J.Nav.Walkable(Here)),T-J.Detour.StillSince,
   Chase>=0?F.Bots[Chase].Type:-1,Visible?F.Bots[Target].Type:-1,int(Aligned),F.Ammo,J.Shots,J.Spells,J.Detour.Tries);
 }
 const bool Retreat=J.Detour.Active();
 if(Retreat){
  Walk=J.Detour.Steering;
  if(!Visible)Horizontal=Vertical=0;
 }else if(Visible){
  const double Advance=Range<780?-.7:Range>1960?.72:.02;
  const double Side=(int(T/1.85f)%2?1.:-1.)*.87;
  Walk=Heading.RotateVector(FVector(Advance,Side,0));
  if(Here.Size2D()>3600)Walk+=-Here.GetSafeNormal2D()*.75;
 }
 Axis(EKeys::Gamepad_RightX,Horizontal);Axis(EKeys::Gamepad_RightY,J.Invert?-Vertical:Vertical);
 const auto Move=Heading.UnrotateVector(Walk.GetClampedToMaxSize(1.));
 Axis(EKeys::Gamepad_LeftY,float(Move.X));Axis(EKeys::Gamepad_LeftX,float(Move.Y));
 const bool Sweep=F.Meridian.Phase==FMeridian::EPhase::Sweep&&F.Meridian.Remaining<.82f&&
   F.Meridian.Remaining>.68f&&FVector::Dist2D(Here,F.Meridian.Origin)<FMeridian::Reach;
 const bool Jump=Sweep||(!Retreat&&!Visible&&Chase>=0&&T-J.Watch>2.4f&&
    (T-J.Watch<3.8f||!J.Detour.Stuck(T))&&FMath::Fmod(T,1.35f)<.13f);
 Hold(A,Jump);
 Axis(EKeys::Gamepad_RightTriggerAxis,Aligned?1.f:0.f);
 Hold(EKeys::Gamepad_FaceButton_Left,!Visible&&F.Ammo<P.Magazine()/2&&F.Reload<=0);
 const bool Heal=T>=J.CastAt&&F.HP<.63f*P.MaxHP()&&F.Heal<=0;
 const bool Blast=T>=J.CastAt&&!Heal&&F.Pulse<=0&&(Near>=2||Closest<460);
 const bool Cast=T>=J.CastAt&&!Heal&&!Blast&&Aligned;
 const bool Bolt=Cast&&F.Magic.Cooldown[0]<=0&&F.Magic.Mana>=P.Spell(0).Cost;
 const bool Fireball=Cast&&!Bolt&&F.Magic.Cooldown[1]<=0&&F.Magic.Mana>=P.Spell(1).Cost;
 const bool Power=Cast&&!Bolt&&!Fireball&&F.HeroCD<=0&&(Leader||Near>=2);
 Axis(EKeys::Gamepad_LeftTriggerAxis,Bolt||Fireball||(!Heal&&!Blast&&Aligned&&!Jump&&Range>850)?1.f:0.f);
 Hold(EKeys::Gamepad_LeftShoulder,Heal||Bolt);Hold(RB,Blast||Fireball);
 Hold(EKeys::Gamepad_DPad_Down,Power);
 Hold(B,!Retreat&&F.DashCD<=0&&Visible&&(Range<460||(Leader&&F.Bots[Target].Wind>.1f)));
 if(Heal||Blast||Bolt||Fireball||Power)J.CastAt=T+.37f;
}
#endif
