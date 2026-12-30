#include "Proofroom.h"
#include "Glasswing.h"
#include "Field.h"
#include "ProofroomArena.h"
#include "RangeHouseDesk.h"
#include "AudioFX.h"
#include "ProofDummy.h"
#include "Hero.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"

const TCHAR* FProofSetup::Name() const
{
 if(Glasswing::Kind(Wing))return Wing==Glasswing::Glass?TEXT("Glasswing"):TEXT("Bellwing");
 static constexpr const TCHAR* Names[]={TEXT("Single"),TEXT("Strafe"),TEXT("Pierce"),TEXT("Cluster"),
    TEXT("Reflex"),TEXT("Headshot"),TEXT("Pursuit"),TEXT("Horde"),TEXT("Close")};
 static_assert(UE_ARRAY_COUNT(Names)==RangeHouse::Lanes);
 return Names[FMath::Clamp(Lane,0,RangeHouse::Lanes-1)];
}
const TCHAR* FProofSetup::Tip() const
{
 if(Glasswing::Kind(Wing))return TEXT("Hit the bright iris as the wings open. Interrupt three harmless attacks in 10 s.");
 static constexpr const TCHAR* Tips[]={
  TEXT("Check recoil on one plate. Turn around and shoot it once from each step."),
  TEXT("Keep the reticle on a moving target. Aim ahead with slow projectiles."),
  TEXT("Line up three plates. Try a piercing rifle and compare damage."),
  TEXT("Three targets in a fan. Try splash rounds, spells and chained attacks."),
  TEXT("Hit 16 pop-ups before they vanish. Each window gets shorter."),
  TEXT("Score 10 headshots on swaying plates. Body shots do not score."),
  TEXT("Track the amber marker. One hit per half-second earns a point."),
  TEXT("Five rushes. Tag each advancing plate once before it crosses your line."),
  TEXT("Strike 10 close targets at two metres. Use R3 or X for melee.")};
 static_assert(UE_ARRAY_COUNT(Tips)==RangeHouse::Lanes);
 return Tips[FMath::Clamp(Lane,0,RangeHouse::Lanes-1)];
}
FVector FProofSetup::Location(int32 I,double Time)const
{
 if(Drill()){
  const auto P=RangeHouse::Location(Lane,I,Time,Meters());
  return {P.X,P.Y,0.};
 }
 const double D=Meters()*100.;
 if(Lane==1)return FVector(D,280.*FMath::Sin(Time*1.8),0);
 if(Lane==2)return FVector(D+(I-1)*360.,0,0);
 if(Lane==3)return FVector(D+(I-1)*135.,(I-1)*310.,0);
 return FVector(D,0,0);
}

namespace ProofLab
{
 static UFluxSave* Copy(UFluxSave* P)
 {
  auto* Out=DuplicateObject<UFluxSave>(P,GetTransientPackage());
  // The flag is transient and is not part of a saved fitting. Retain it
  // when a range comparison or practice editor clones a loan profile.
  Out->Bench.Loan=P->Bench.Loan;
  // Range XP and loadouts must never complete the parked profile's goal.
  Out->TrainingGoal=FIntVector::ZeroValue;
  return Out;
 }
 static FString Spells(const UFluxSave* P)
 {
  const int32 A=P->SpellSlot(0),B=P->SpellSlot(1);
  return FString::Printf(TEXT("%s  /  %s"),P->SpellName(A),P->SpellName(B));
 }
}

UFluxSave* FProofRoom::MakeLoan()
{
  auto* P=NewObject<UFluxSave>();
  P->CampaignSeed=78143;P->PrismMask=255;P->Level=100;P->Alloy=100000;P->StyleBits=4095;P->Shards=9;
  for(int32 Id=0;Id<P->GunCount();++Id){
   P->Owned.AddUnique(Id);P->GunXP[Id]=180;
   auto& R=P->Rolls[Id];R.Quality=2;R.ItemLevel=100;
  }
  P->SigilKnown=P->SigilEtched=VanguardInk::Mask;
  for(int32 I=0;I<P->Spellbooks.Num();++I){
   auto& B=P->Spellbooks[I];B.Experience=1540;B.Grade=3;B.BookRank=1;
   B.CatalystMask=31;
   if(I!=3)B.HuntSteps=4;
  }
  P->Normalize();
  P->Bench.Range();
  P->Attire.Range();
  P->Edges.Stock.Init(1,EdgeLaw::Count);
  P->Edges.XP.Init(EdgeLaw::Ranks[EdgeLaw::LastRank-1],EdgeLaw::Families);
  P->ProfileSlot=INDEX_NONE;
  return P;
}

UFluxSave* FProofRoom::SavedBuild(const AField& F)const
{
 // The title keeps the selected slot in SlotFiles. It can be inspected
 // without moving the active checkpoint or saving the parked character.
 return Visitor.IsValid()?Visitor.Get():F.Story.Get();
}
void FProofRoom::Enter(AField& F,bool UseLoan,bool Drills,UFluxSave* CopySlot)
{
 if(Active||F.Practice||!F.P||F.Story)return;
 if(CopySlot&&(!F.GateEnabled||F.GatePage<=0||F.Ready||Drills||UseLoan||CopySlot->ReadOnly()||
    !CopySlot->CampaignSeed||CopySlot->JourneyId!=F.GateMode||CopySlot->ProfileSlot!=F.GateSlot||
    F.PreviewSlot(F.GateMode,F.GateSlot)!=CopySlot))return;
 *this=FProofRoom{};
 Visitor=CopySlot;
 HomePage=F.GatePage;HomePending=F.SavePending;
 Active=true;Loan=UseLoan;
 FromHome=F.GateEnabled&&!F.Ready&&((F.GatePage==0&&UseLoan)||CopySlot!=nullptr);
 if(FromHome){F.GateEnabled=false;Setup.Lane=RangeHouse::Reflex;}
 Exercise.Enabled=Drills&&!UseLoan&&F.P->JourneyId==1;
 for(int32 I=0;I<8;++I)Tune[I]=F.Tune[I];
 SavedPad=F.PadFeel.Config;
 F.OutputCab.BeforeRange=F.OutputCab.Applied;
 F.Story=F.P;F.Practice=true;F.Ready=true;
 F.ProofKits.Reset();F.ProofKits.SetNum(2);
 F.P=Loan?MakeLoan():ProofLab::Copy(SavedBuild(F));
 F.Seed=F.P->CampaignSeed;
 Restart(F);
 Console=F.Menu=true;
}
void FProofRoom::Leave(AField& F)
{
 if(!Active||!F.Story)return;
 // Sector builds the title scene and repairs campaign stamps. Run that work
 // on another transient duplicate, never on the parked campaign object.
 Active=Console=Picker=false;Leaving=true;
 F.P=ProofLab::Copy(F.Story.Get());F.Seed=F.P->CampaignSeed;
 F.Practice=false;F.Ready=false;F.Node=F.Cursor=0;
 for(int32 I=0;I<8;++I)F.Tune[I]=Tune[I];
 F.PadFeel.Config=SavedPad;
 F.OutputCab.Restore(F);
 F.Sector();
 F.P=F.Story;F.Story=nullptr;F.WearFocus();
 F.ProofKits.Reset();F.ProofPending=nullptr;F.SavePending=false;
 if(FromHome){
  F.GateEnabled=true;F.GatePage=HomePage;F.Journey.StickReady=false;
  F.Journey.DeletePrompt=false;F.Journey.GateDirection=0;
  F.SavePending=HomePending;
  if(HomePage)F.Journey.Notice=TEXT("Range closed. Your saved operator is unchanged.");
 }
 const bool Latch=!FromHome;
 *this=FProofRoom{};TitleLatch=Latch;
}
void FProofRoom::ToggleGarden(AField& F)
{
 if(!Active||!Console||!Loan||Exercise.Enabled||Lab.Active||Leaving||!F.P||F.P==F.Story)return;
 if(GardenActive()){
  if(!F.ProofKits.IsValidIndex(2)||!F.ProofKits[2]){Leave(F);return;}
  // Restore the exact parked loan. Comparison snapshots A and B never
  // receive the high-bond copy or an unscored result.
  F.P=F.ProofKits[2];F.ProofKits.SetNum(2);
  Setup=Parked;Garden={};
 }else{
  if(F.ProofKits.Num()!=2)return;
  F.ProofKits.Add(F.P);
  F.P=ProofLab::Copy(F.P.Get());
  Parked=Setup;Setup={3,0};Garden={};Garden.Active=true;
  auto& P=*F.P;
  P.ProfileSlot=INDEX_NONE;
  SpellGarden::Prepare(P);
  FieldPet::Repair(P);
  for(int I=0;I<FieldPet::Count;++I){
   P.PetXP[I]=FieldPet::MaxXP;
   P.PetTrees[I]=SpellGarden::Tree();
  }
  P.PetSlot=FieldPet::Nori;
  Garden.Queue(P.SpellSlot(0),P.SpellSlot(1),P.PetSlot);
  Garden.Using=Garden.Draft;
 }
 F.BenchDesk={};F.PetDesk={};
 Restart(F);Console=F.Menu=true;
}
void FProofRoom::PlantGarden(AField& F)
{
 if(!GardenActive()||!Garden.Draft.Valid()||!F.P||F.P==F.Story||F.ProofKits.Num()!=3||F.P==F.ProofKits[2])return;
 Garden.Using=Garden.Draft;
 F.P->EquipSpell(0,Garden.Using.Left);
 F.P->EquipSpell(1,Garden.Using.Right);
 F.P->PetSlot=Garden.Using.Pet;
 Restart(F);
}
void FProofRoom::ToggleClassLab(AField& F)
{
 if(!Active||!Console||Garden.Active||Exercise.Enabled||Leaving||!F.P||!F.Story||F.P==F.Story)return;
 if(ClassLabActive()){
  if(!F.ProofKits.IsValidIndex(2)||!F.ProofKits[2]){Leave(F);return;}
  F.P=F.ProofKits[2];F.ProofKits.SetNum(2);
  Setup=Parked;Lab={};F.Seed=F.P->CampaignSeed;
  F.BenchDesk={};F.PetDesk={};
  Restart(F);Console=F.Menu=true;
  return;
 }
 if(F.ProofKits.Num()!=2)return;
 // Indices 0,1 stay untouched. Index 2 parks the selected kit. The last
 // four references keep a disposable loan and player kit for each sample.
 F.ProofKits.Add(F.P);
 Lab={};Lab.Active=true;Parked=Setup;Setup={0,0};
 for(int I=0;I<FluxClassLab::Seats*FluxClassLab::Sources;++I){
  const bool Stock=I%2==0;
  UFluxSave* Training=Stock?(Loan?ProofLab::Copy(F.P.Get()):MakeLoan()):ProofLab::Copy(SavedBuild(F));
  Training->Bench.Loan=Stock;
  F.ProofKits.Add(Training);
  auto& Pick=Lab.Desk.Cards[I];
  Pick.Hero=Crew::Valid(Training->Hero)?Training->Hero:0;
  Pick.Role=Training->Calling();
  for(int J=0;J<FluxClasses::Count;++J){
   Pick.Manual[J]=Training->Vocation.Code(J);
   Pick.Pins[J]=Training->Vocation.FocusOf(J);
  }
  Pick.Branch=FluxClassLab::Custom;
  if(Stock){
   if(!Training->CallingBuild()){
    if(Pick.Role==FluxClasses::Gunner)Pick.Role=FluxClasses::Sorcerer;
    Pick.Branch=I?1:0;
   }
   SpellGarden::Prepare(*Training);
   FieldPet::Repair(*Training);
   Training->PetXP.Init(FieldPet::MaxXP,FieldPet::Count);
   if(!FieldPet::Valid(Training->PetSlot))Training->PetSlot=FieldPet::Nori;
  }
 }
 F.BenchDesk={};F.PetDesk={};
 ClassLoad(F,true);
}
void FProofRoom::ClassLoad(AField& F,bool Desk)
{
 if(!ClassLabActive())return;
 const int K=Lab.Desk.Index()+3;
 const auto& Pick=Lab.Desk.Current();
 if(!Pick.Valid()||!F.ProofKits.IsValidIndex(K)||!F.ProofKits[K]||F.ProofKits[K]==F.Story||
   F.ProofKits[K]==F.ProofKits[2]){Leave(F);return;}
 F.P=F.ProofKits[K];F.Seed=F.P->CampaignSeed;
 const int Limit=F.P->ClassPoints(Pick.Role);
 if(!F.P->ChooseCalling(Pick.Role,Pick.Build(Limit),Pick.Focus(Limit))){Leave(F);return;}
 F.P->Hero=Pick.Hero;
 Lab.Running=Pick;
 Restart(F);Console=F.Menu=Desk;
}
// The training gallery or armory may have changed an equipped class.
// Read the edited transient profile without losing other hand-built routes.
void FProofRoom::ClassReadback(AField& F)
{
 if(!ClassLabActive()||!F.P||F.P==F.Story)return;
 auto& Pick=Lab.Desk.Current();
 const int Role=F.P->Calling();
 if(Pick.Role!=Role||F.P->CallingBuild()!=Pick.Build(F.P->ClassPoints(Role))){
  Pick.Role=Role;Pick.Manual[Role]=F.P->CallingBuild();Pick.Branch=FluxClassLab::Custom;
 }
 const int Pin=F.P->Vocation.FocusOf(Role);
 if(Pin!=Pick.Focus(F.P->ClassPoints(Role)))Pick.Pins[Role]=Pin;
 Pick.Hero=F.P->Hero;
 Lab.Running=Pick;
}
void FProofRoom::Talent(unsigned Mask)
{
 if(ClassLabActive()&&Current.Live())Lab.Round.Feedback.Award(Mask,Current.Elapsed);
}
void FProofRoom::Plate(AField& F,int32 Target,float Amount,bool)
{
 if(!ClassLabActive()||!Current.Live()||F.Calling.Resolving||!F.Bots.IsValidIndex(Target)||
    !Lab.Round.Hit(Target,Amount,Current.Elapsed))return;
 TGuardValue<bool> Lock(Lab.Round.Dispatching,true);
 auto& Dummy=F.Bots[Target];
 F.Burst(Dummy.At(134),5,true);
 F.Calling.LabBreak(F,Dummy);
}
void FProofRoom::ClassFinish(AField& F)
{
 if(!ClassLabActive()||!Current.Started||Current.Done||Current.Interrupted||Current.Elapsed<Current.Limit)return;
 Current.Done=true;
 auto& Out=Lab.Results[Lab.Desk.Seat];
 Out.Score=Current;Out.Feedback=Lab.Round.Feedback;
 Out.Role=F.P->Calling();Out.Hero=F.P->Hero;Out.Grade=F.P->ClassRank();
 Out.Tree=F.P->CallingBuild();Out.Focus=F.P->Vocation.FocusOf(Out.Role);
 Out.Points=FluxClasses::Spent(Out.Tree);
 Out.Branch=Lab.Running.Branch;Out.Pattern=Lab.Running.Layout;Out.Loan=Lab.Desk.Loan();
 FluxSoundAtGain(F.GetWorld(),1090,.52f);
}
void FProofRoom::Build(AField& F)
{
 if(!Built){BuildProofroom(F.GetWorld());Built=true;}
 F.District=TEXT("Proofroom");F.BiomeLabel=TEXT("Proofroom");
 F.HasBoss=F.BossPending=false;F.Anomaly=0;F.Left=0;
 F.GetCharacterMovement()->GravityScale=1.f;
 F.GetCharacterMovement()->JumpZVelocity=480;
}
void FProofRoom::Restart(AField& F)
{
 if(!Active)return;
 NextHitCue=0;LastHitCritical=false;
 Console=Pending=false;Current=FProofScore{};F.ProofPending=nullptr;
 Spread.Initialize(16759);
 F.Sector();
}
void FProofRoom::Arm(AField& F)
{
 F.Spawn=999;F.Left=0;F.Node=0;F.Cursor=F.P->Owned.IndexOfByKey(F.P->Equipped);
 F.SavePending=false;F.Firing=false;F.Fire=F.Swap=F.Kick=F.Energy=0;
 F.Bind=F.Turbo=F.Walk=F.Slide=F.ToastTime=0;
 F.GetCharacterMovement()->StopMovementImmediately();
 F.GetCharacterMovement()->ClearAccumulatedForces();
 F.StopJumping();
 F.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 F.GetCharacterMovement()->AirControl=.55f;
 F.LastZ=0;
 F.Hit=F.Hurt=F.Shock=F.Landing=0;
 F.ConfirmKill=F.ConfirmCrit=0;
 F.BlockTrigger=F.BindTrigger=MouseLatch=true;
 Preview=F.P->Equipped;Next=Setup;LaneClock=0;
 Marks={};LastTarget=-1;MarkTime=-1;CueTime=0;Note.Reset();Warned=false;
 for(int I=0;I<RangeHouse::MaxBots;++I){Shown[I]=-1;Signs[I]={};}
 F.Eye->SetRelativeLocation(FVector(0,0,68));
 const bool Plot=GardenActive(),Training=ClassLabActive();
 const double Range=Training?FluxClassLab::Place(Lab.Running.Layout,0,0.).X:
  Plot?SpellGarden::Place(Garden.Using.Layout,0,0.).X:Setup.Meters()*100.;
 if(auto* Control=F.GetController())Control->SetControlRotation(FVector(Range,0,-45).Rotation());
 F.WearFocus();
 if(Exercise.Enabled){Exercise.Arm(F);return;}
 if(!Plot&&!Training)F.SkySteps.Range(F);
 if(Setup.Drill())Current.Limit=RangeHouse::Duration;
 if(Training){
  Current.Limit=FluxClassLab::Duration;
  Lab.Round={};
  Lab.Round.Threshold=FMath::Max(20.,2.5*F.P->Damage()*F.P->Gun(F.P->Equipped).Pellets);
 }
 if(Plot||Training){
  F.Pets.Sync(F);
  if(Plot)F.Pets.Art.Meter.Points=FieldPet::Arts::Capacity-1;
  F.HP=.72f*F.P->MaxHP();
 }
 const int Dummies=Training?FluxClassLab::Count(Lab.Running.Layout):Plot?SpellGarden::Targets:Setup.Count();
 for(int32 I=0;I<Dummies;++I){
  auto& B=F.Bots.AddDefaulted_GetRef();B.Type=0;B.Max=B.HP=100000.f;B.Scale=1;
  const auto At=SpellGarden::Place(Garden.Using.Layout,I,0.);
  B.Pos=B.Prev=Plot?FVector(At.X,At.Y,0):Setup.Location(I,0);
  if(Training){
   const auto PlatePos=FluxClassLab::Place(Lab.Running.Layout,I,0.);
   B.Pos=B.Prev=FVector(PlatePos.X,PlatePos.Y,0);
  }
  if(!Plot&&!Training&&Setup.Lane==0&&Glasswing::Kind(Setup.Wing)){
   if(Glasswing::Practice(F,B,Setup.Wing))continue;
   Setup.Wing=Next.Wing=0;
  }
  ProofDummy::Create(F,B);
  if(Setup.Drill())Signs[I].Bind(B,Setup.Lane==RangeHouse::Headshot?2:Setup.Lane==RangeHouse::Pursuit?1:0);
 }
 if(Setup.Drill())PracticeTargets(F,0);
}
void FProofRoom::Start(AField& F)
{
 if(Exercise.Enabled||GardenActive()||!Active||Current.Started||Pending||Console||F.Menu||F.P==F.Story)return;
 Current.Started=true;
 if(ClassLabActive())return;
 F.ProofPending=ProofLab::Copy(F.P.Get());
 if(Setup.Drill())FluxSound(F.GetWorld(),1084);
}
void FProofRoom::Edit(AField& F)
{
 if(!Active)return;
 // An edit must not mix two builds inside a measured run or overwrite a saved result.
 Pending=true;Current.Interrupted=Current.Started&&!Current.Done;F.ProofPending=nullptr;
}
void FProofRoom::Complete(AField& F)
{
 if(ClassLabActive()){ClassFinish(F);return;}
 if(!Active||GardenActive()||Current.Done||Current.Interrupted||Current.Elapsed<Current.Limit||!F.ProofPending)return;
 Current.Done=true;
 if(Setup.Drill()){
  Marks.Settle(Setup.Lane,Current.Limit);
  FluxSound(F.GetWorld(),Marks.Perfect(Setup.Lane)?1091:1090);
 }
 F.ProofKits[Slot]=F.ProofPending;F.ProofPending=nullptr;
 auto& Out=Runs[Slot];Out.Score=Current;Out.Setup=Setup;Out.Marks=Marks;
 auto* P=F.ProofKits[Slot].Get();
 Out.Gun=P->Equipped;Out.Hero=P->Hero;Out.Book=ProofLab::Spells(P);
}
void FProofRoom::Position(AField& F,float Dt)
{
 if(Setup.Drill()){PracticeTargets(F,Dt);return;}
 const bool Plot=GardenActive(),Training=ClassLabActive();
 if(Current.Started||Plot)LaneClock+=Dt;
 for(int32 I=0;I<F.Bots.Num();++I){
  auto& B=F.Bots[I];
  B.Prev=B.Pos;
  if(Training){
   const auto Pos=FluxClassLab::Place(Lab.Running.Layout,I,LaneClock);
   B.Pos=FVector(Pos.X,Pos.Y,0);
  }else if(Plot){
   const auto Pos=SpellGarden::Place(Garden.Using.Layout,I,LaneClock);
   B.Pos=FVector(Pos.X,Pos.Y,0);
  }else B.Pos=Setup.Location(I,LaneClock);
  B.Flash=FMath::Max(0.f,B.Flash-Dt);B.Stun=FMath::Max(0.f,B.Stun-Dt);
  B.Disrupt=FMath::Max(0.f,B.Disrupt-Dt);
  if(B.Shell&&Glasswing::Kind(Setup.Wing))Glasswing::Drill(F,B,Dt,LaneClock);
  else ProofDummy::Pose(B,Dt);
 }
}
void FProofRoom::Tick(AField& F,float Dt)
{
 if(Exercise.Enabled){Exercise.Tick(F,Dt);return;}
 Complete(F);
 if(ClassLabActive()&&Current.Live()&&Lab.Round.Counter(Lab.Running.Layout,Current.Elapsed)){
  TGuardValue<bool> Lock(Lab.Round.Dispatching,true);
  F.Calling.LabHit(F,.08f*float(F.P->MaxHP()));
  FluxSoundAtGain(F.GetWorld(),62,.32f);
 }
 Position(F,Dt);
 if(F.GetActorLocation().Z< -270 || F.HP<=0){Restart(F);return;}
}
bool FProofRoom::Input(AField& F,APlayerController& PC,bool Accept,bool SpellChord)
{
 if(!Active&&(F.Ready||F.Settings||F.ConfirmQuit||F.Practice))return false;
 if(TitleLatch){
  if(PC.IsInputKeyDown(EKeys::LeftMouseButton)||PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.2f)return true;
  TitleLatch=false;
 }
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 const bool Back=Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 const int32 DX=int32(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int32(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
 const int32 DY=int32(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int32(Press(EKeys::Gamepad_DPad_Up,EKeys::Up));
 if(!Active){
  if(!Picker){
   if(!Press(EKeys::Gamepad_FaceButton_Left,EKeys::T)&&!F.Pointer.Click(FluxTitle::EAction::Range))return false;
   Picker=true;Loan=true;return true;
  }
  if(Back||F.Pointer.Hit(902,495,213,52)){Picker=false;TitleLatch=true;}
  else if(F.P&&F.P->JourneyId==1&&(Press(EKeys::Gamepad_FaceButton_Top,EKeys::R)||F.Pointer.Hit(180,465,908,29)))Enter(F,false,true);
  else if(F.Pointer.Hit(184,286,440,172))Loan=true;
  else if(F.Pointer.Hit(652,286,440,172))Loan=false;
  else if(DX||DY)Loan=!Loan;
  else if(Accept||F.Pointer.Hit(522,495,293,52))Enter(F,Loan);
  return true;
 }
 if(!PC.IsInputKeyDown(EKeys::LeftMouseButton))MouseLatch=false;
 else if(F.Menu)MouseLatch=true;
 const bool WingTrigger=PC.IsInputKeyDown(EKeys::Gamepad_RightTrigger)||
    PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>(WingHeld?.18f:.56f);
 // Fire may already be down when Start wins focus. A desk selection
 // requires a complete trigger tap on the desk, with no other action.
 const bool WingInput=Console&&!Exercise.Enabled&&!GardenActive()&&!ClassLabActive()&&
    !F.Rejoin.BlockPad&&!F.PadFeel.BlockRight&&!Accept&&!Back&&!F.Pointer.Pressed;
 if(!WingInput)WingSince=-1.f;
 else if(WingTrigger&&!WingHeld)WingSince=F.Clock;
 const bool CycleWing=WingInput&&!WingTrigger&&WingHeld&&WingSince>=0&&
    F.Clock>=WingSince&&F.Clock-WingSince<=.55f;
 if(!WingTrigger)WingSince=-1.f;
 WingHeld=WingTrigger;
 if(Exercise.Enabled)return Exercise.Input(F,PC,Accept);
 if(!Console){
  if(F.Menu)return false;
  if(Pending){if(ClassLabActive())ClassReadback(F);Restart(F);return true;}
  if(!Press(EKeys::Gamepad_DPad_Right,EKeys::M))return false;
  // Range exit and Gunsmith share the exact filtered trigger. A lightly
  // held or reconnect-latched trigger should leave the desk accessible.
  if(!PC.WasInputKeyJustPressed(EKeys::M)&&SpellChord)return false;
  F.Menu=Console=true;F.GetCharacterMovement()->StopMovementImmediately();
  F.FlashLight->SetIntensity(0);Preview=F.P->Equipped;Next=Setup;StickArmed=false;
  if(GardenActive())Garden.Queue(F.P->SpellSlot(0),F.P->SpellSlot(1),F.P->PetSlot);
  if(ClassLabActive())Lab.Desk.Current()=Lab.Running;
  return true;
 }
 auto Click=[&](FluxTitle::FRect R){return RangeDesk::Hit(F.Pointer,R);};
 auto Fence=[&](){
  F.Quick.Fence(F,PC);MouseLatch=F.BindTrigger=F.BlockTrigger=true;
  if(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.15f)F.PadFeel.BlockRight=true;
 };
 if(Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||Click(RangeDesk::Leave)){
  Fence();Leave(F);return true;
 }
 if(ClassLabActive()&&Lab.Editing){
  Lab.Editing=false;
  ClassReadback(F);ClassLoad(F,true);Fence();return true;
 }
 if(!GardenActive()&&(Press(EKeys::Gamepad_Special_Right,EKeys::C)||Click(RangeDesk::ClassLab))){
  Fence();ToggleClassLab(F);FluxSoundAtGain(F.GetWorld(),13,.38f);return true;
 }
 if(!ClassLabActive()&&Loan&&(Press(EKeys::Gamepad_RightThumbstick,EKeys::G)||Click(RangeDesk::Garden))){
  Fence();ToggleGarden(F);FluxSoundAtGain(F.GetWorld(),13,.38f);return true;
 }
 if(Back||PC.WasInputKeyJustPressed(EKeys::M)||Click(RangeDesk::Resume)){
  if(ClassLabActive())Lab.Desk.Current()=Lab.Running;
  Fence();Console=F.Menu=false;return true;
 }
 int Step=int(Press(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Press(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 const float StickX=F.PadFeel.MoveRaw.X,StickY=F.PadFeel.MoveRaw.Y;
 int Rows=DY;
 if(FMath::Max(FMath::Abs(StickX),FMath::Abs(StickY))<.34f)StickArmed=true;
 else if(StickArmed&&FMath::Max(FMath::Abs(StickX),FMath::Abs(StickY))>.72f){
  if(FMath::Abs(StickX)>FMath::Abs(StickY))Step=StickX>0?8:-8;
  else Rows=StickY>0?-1:1;
  StickArmed=false;
 }
 if(PC.WasInputKeyJustPressed(EKeys::PageUp))Step=-8;
 if(PC.WasInputKeyJustPressed(EKeys::PageDown))Step=8;
 if(ClassLabActive()){
  auto& Desk=Lab.Desk;
  int Cycle=DX?DX:Step;
  for(int Row=0;Row<FluxClassLab::Rows;++Row)for(int Side=0;Side<2;++Side)
   if(Click(RangeDesk::LabArrow(Row,Side))){Desk.Cursor=Row;Cycle=Side?1:-1;}
  if(Rows)Desk.Cursor=FluxClassLab::Cycle(Desk.Cursor,Rows,FluxClassLab::Rows);
  else if(Cycle){
   if(Desk.Cursor!=1&&Desk.Cursor!=2)Cycle=Cycle<0?-1:1;
   Desk.Pick(Desk.Cursor,Cycle);
   if(!Desk.Cursor){Fence();ClassLoad(F,true);}
  }else if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::X)||Click(RangeDesk::Switch)){
   Desk.Switch();Fence();ClassLoad(F,true);
  }else if(Press(EKeys::Gamepad_FaceButton_Top,EKeys::R)||Click(RangeDesk::Again)){
   Fence();ClassLoad(F,true);
   if(ClassLabActive()){
    F.Classes.Open(F);
    Lab.Editing=F.Classes.Active;
   }
  }else if(Accept||Click(RangeDesk::Begin)){Fence();ClassLoad(F,false);}
  else return true;
  FluxSoundAtGain(F.GetWorld(),13,.38f);return true;
 }
 if(GardenActive()){
  int Cycle=DX?DX:Step<0?-1:Step>0?1:0;
  for(int Row=0;Row<SpellGarden::Rows;++Row)for(int Side=0;Side<2;++Side)
   if(Click(RangeDesk::Plot(Row,Side))){Garden.Cursor=Row;Cycle=Side?1:-1;}
  if(Rows)Garden.Cursor=SpellGarden::Cycle(Garden.Cursor,Rows,SpellGarden::Rows);
  else if(Cycle)Garden.Draft.Pick(Garden.Cursor,Cycle);
  else if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::X)||Click(RangeDesk::Switch))Garden.Draft.Swap();
  else if(Press(EKeys::Gamepad_FaceButton_Top,EKeys::R)||Click(RangeDesk::Again))Garden.Draft={};
  else if(Accept||Click(RangeDesk::Begin)){Fence();PlantGarden(F);}
  else return true;
  FluxSoundAtGain(F.GetWorld(),13,.38f);
  return true;
 }
 for(int I=0;I<4;++I)if(Click(RangeDesk::Model(I))){constexpr int Jump[]={-8,-1,1,8};Step=Jump[I];}
 if(CycleWing||PC.WasInputKeyJustPressed(EKeys::H)||Click(RangeDesk::Wings)){
  Next.Wing=Glasswing::Choice(Next.Wing);Next.Lane=0;
  Fence();FluxSoundAtGain(F.GetWorld(),13,.38f);return true;
 }
 int Variant=Press(EKeys::Gamepad_LeftThumbstick,EKeys::V)||Click(RangeDesk::Variant(1))?1:0;
 if(Click(RangeDesk::Variant(0))||PC.WasInputKeyJustPressed(EKeys::Z))Variant=-1;
 int Picked=INDEX_NONE,Distance=INDEX_NONE;
 for(int I=0;I<RangeHouse::Lanes;++I)if(Click(RangeDesk::Lane(I)))Picked=I;
 for(int I=0;I<3;++I)if(Click(RangeDesk::Distance(I)))Distance=I;
 if(Step||Variant){
  BrowseWeapon(*F.P,Step,Variant);
 }else if(DX||Rows||Picked>=0||Distance>=0){
  if(Picked>=0||Rows)Next.Wing=0;
  Next.Lane=Picked>=0?Picked:(Next.Lane+Rows+RangeHouse::Lanes)%RangeHouse::Lanes;
  if(Next.Lane!=RangeHouse::Close)Next.Distance=Distance>=0?Distance:(Next.Distance+DX+3)%3;
 }else if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::X)||Click(RangeDesk::Switch)){
  Slot=1-Slot;
  if(F.ProofKits[Slot]){
   F.P=ProofLab::Copy(F.ProofKits[Slot].Get());Setup=Runs[Slot].Setup;
  }else F.P=ProofLab::Copy(F.P.Get());
  Restart(F);Console=F.Menu=true;
 }else if(Press(EKeys::Gamepad_FaceButton_Top,EKeys::R)||Click(RangeDesk::Again)){
  if(F.ProofKits[Slot]){
   Fence();
   F.P=ProofLab::Copy(F.ProofKits[Slot].Get());Setup=Runs[Slot].Setup;Restart(F);
  }
 }else if(Accept||Click(RangeDesk::Begin)){
  Fence();
  F.P->Equip(Preview);Setup=Next;Restart(F);
 }else return true;
 FluxSoundAtGain(F.GetWorld(),13,.38f);
 return true;
}
