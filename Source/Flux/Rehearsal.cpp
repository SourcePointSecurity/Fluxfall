#include "Rehearsal.h"
#include "Field.h"
#include "ProofDummy.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Components/PointLightComponent.h"

namespace StudyRoom
{
 static void Pause(AField& F)
 {
  for(auto& Sign:F.Proof.Exercise.Signs)Sign.Hide();
  F.Menu=F.Proof.Console=true;
  F.Proof.Exercise.Ready=false;
  F.Proof.Exercise.Centered=false;
  F.Proof.MouseLatch=F.BlockTrigger=F.BindTrigger=true;
  F.Firing=false;
  F.GetCharacterMovement()->StopMovementImmediately();
  F.FlashLight->SetIntensity(0);
 }
 static bool Clear(const AField& F,FVector From,FVector To)
 {
  return !F.GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
 // Each exercise uses the same visible metronome above the marked target.
 // It consists of four shrinking corner chevrons and a bright center pip.
 static void Pin(AField& F,FVector At,float Part,bool Release,bool First)
 {
  const int Tint=Release?1:3;
  const FVector Up(0,0,1);
  FVector Side=(F.GetActorLocation()-At).GetSafeNormal2D();
  Side=FVector::CrossProduct(Side,Up);
  const float R=Release?24.f:22.f+25.f*Part;
  for(int I:{-1,1}){
   const FVector Top=At+I*R*Side;
   F.TraceLight(Top+Up*13.,Top, Tint,3.f,.145f);
   F.TraceLight(Top,Top-I*Side*13.,Tint,3.f,.145f);
  }
  F.TraceLight(At+Up*11.,At-Up*4.,Tint,5.f,.145f);
  if(First)F.Flare(At,Release?FLinearColor(.09f,1.f,.71f):FLinearColor(1.5f,.45f,.13f),64.f,.18f,2);
 }
}

bool FRehearsal::Isolated(const AField& F)const
{
 return Enabled&&F.Proof.Active&&!F.Proof.Leaving&&!F.Proof.Loan&&F.Practice&&F.Story&&
   F.P&&F.P!=F.Story&&F.P->JourneyId==1;
}

FVector FRehearsal::Position(int K,int I,double T)
{
 // All trajectories stay inside the clear central deck. A and B use
 // identical positions, independent of frame count, HUD and random state.
 const double Wing=I-1.;
 if(K==1)return FVector(1420.+185.*Wing,355.*Wing+146.*FMath::Sin(T*1.5+Wing*.5),0);
 if(K==2)return FVector(1270.-130.*FMath::Abs(Wing),305.*Wing,0);
 return FVector(1400.+200.*FMath::Abs(Wing),315.*Wing,0);
}

void FRehearsal::Arm(AField& F)
{
 if(!Isolated(F))return;
 Run={};Run.Study=Study;Seen=-1;Paint=Glow=0;
 F.Proof.Current.Limit=Rehearsal::Duration;
 F.Trek.Wake.Bind(*F.P);
 F.Loom.Change(F);
 for(int I=0;I<Rehearsal::Plates;++I){
  auto& B=F.Bots.AddDefaulted_GetRef();
  B.Type=0;B.Scale=1.f;B.Max=B.HP=Rehearsal::Durability(F.P->Level);
  B.Pos=B.Prev=Position(Study,I,0.);
  ProofDummy::Create(F,B);
  Signs[I].Bind(B,Study);
 }
}
void FRehearsal::Start(AField& F)
{
 if(!Isolated(F)||!Rehearsal::Valid(Study)||!F.ProofKits.IsValidIndex(Side))return;
 F.Proof.Slot=Side;
 F.Proof.Restart(F);
 F.ProofPending=DuplicateObject<UFluxSave>(F.P.Get(),GetTransientPackage());
 if(!F.ProofPending){Aborted=true;StudyRoom::Pause(F);return;}
 F.Proof.Current.Started=true;Aborted=false;
 FluxSoundAtGain(F.GetWorld(),13,.53f);
}
void FRehearsal::Complete(AField& F)
{
 auto& R=F.Proof;
 if(!Isolated(F)||!F.ProofPending||!F.ProofKits.IsValidIndex(R.Slot)||
    !R.Current.Started||R.Current.Done||R.Current.Interrupted||R.Current.Elapsed<Rehearsal::Duration)return;
 R.Current.Done=true;
 Run.Done=true;
 Run.EchoHits=F.Loom.Pulses;
 Scores[R.Slot]=Run;R.Runs[R.Slot].Score=R.Current;
 F.ProofKits[R.Slot]=F.ProofPending;F.ProofPending=nullptr;
 Side=R.Slot;Study=Run.Study;
 StudyRoom::Pause(F);
 FluxSoundAtGain(F.GetWorld(),17,.70f);
}

bool FRehearsal::Input(AField& F,APlayerController& PC,bool Accept)
{
 auto& R=F.Proof;
 if(!Isolated(F)){if(F.Story)R.Leave(F);return true;}
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 if(!R.Console){
  if(F.Menu)return false;
  if(R.Pending||ResumeAfterEdit){
   Aborted|=R.Current.Started&&!R.Current.Done;
   ResumeAfterEdit=false;
   R.Restart(F);StudyRoom::Pause(F);return true;
  }
  if(!Tap(EKeys::Gamepad_DPad_Right,EKeys::M))return false;
  R.Preview=F.P->Equipped;Study=Run.Study;Side=R.Slot;
  StudyRoom::Pause(F);return true;
 }
 if(F.Loom.Board.Active){
  F.Loom.Input(F,PC,Accept);
  if(!F.Loom.Board.Active){Ready=false;Centered=false;}
  return true;
 }
 const bool Back=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
 const bool Edit=Tap(EKeys::Gamepad_Special_Right,EKeys::Tab);
 const bool Leave=Tap(EKeys::Gamepad_Special_Left,EKeys::BackSpace);
 if(!Ready){
  Ready=true;
  for(const auto& K:{EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Top,
       EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_Special_Left,EKeys::Gamepad_Special_Right,EKeys::Enter,EKeys::SpaceBar,
       EKeys::Tab,EKeys::R,EKeys::Escape,EKeys::BackSpace,EKeys::X})
   if(PC.IsInputKeyDown(K)){Ready=false;break;}
  return true;
 }
 if(Leave){R.Leave(F);return true;}
 if(Back){
  if(!R.Current.Live())R.Restart(F);
  R.Console=F.Menu=false;R.MouseLatch=F.BlockTrigger=F.BindTrigger=true;
  return true;
 }
 if(Tap(EKeys::Gamepad_RightThumbstick,EKeys::G)){
  if(!R.Current.Live()){
   F.Loom.Board.Open(SpellLoom::Worn(*F.P));F.Loom.Note.Reset();
   FluxSoundAtGain(F.GetWorld(),13,.40f);
  }
  return true;
 }
 if(Edit){
  Aborted|=R.Current.Started&&!R.Current.Done;
  R.Restart(F);ResumeAfterEdit=true;
  R.Console=false;F.Menu=true;F.LootFilter=0;F.ArmoryDesk.Restore(F);
  return true;
 }
 const float Stick=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 if(FMath::Abs(Stick)<.30f)Centered=true;
 const int Axis=Centered&&FMath::Abs(Stick)>.68f?(Stick>0?1:-1):0;
 const int Move=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left));
 if(Move||Axis){
  Study=(Study+Rehearsal::Studies+(Move?Move:Axis))%Rehearsal::Studies;
  Centered=false;FluxSoundAtGain(F.GetWorld(),13,.34f);return true;
 }
 if(Tap(EKeys::Gamepad_FaceButton_Left,EKeys::X)){
  Side=1-Side;FluxSoundAtGain(F.GetWorld(),13,.34f);return true;
 }
 if(Tap(EKeys::Gamepad_FaceButton_Top,EKeys::R)){
  if(F.ProofKits.IsValidIndex(Side)&&F.ProofKits[Side]&&Scores[Side].Done){
   F.P=DuplicateObject<UFluxSave>(F.ProofKits[Side].Get(),GetTransientPackage());
   Study=Scores[Side].Study;
   Start(F);
  }
  return true;
 }
 const int Family=int(Tap(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 if(Family){
  const int Base=F.P->Gun(R.Preview).Model;
  for(int I=1;I<57;++I){
   const int Model=(Base+I*Family+57)%57;
   if(const int* Other=F.P->Owned.FindByPredicate([&](int Gun){return F.P->Gun(Gun).Model==Model;})){
    R.Preview=*Other;FluxSoundAtGain(F.GetWorld(),13,.30f);break;
   }
  }
  return true;
 }
 if(Accept){
  if(F.P->Owned.Contains(R.Preview))F.P->Equip(R.Preview);
  Start(F);
 }
 return true;
}

void FRehearsal::BreakCue(AField& F,int Index)
{
 Glow=.84f;
 if(F.Bots.IsValidIndex(Index)){
  const FVector At=F.Bots[Index].At(163);
  F.Flare(At,FLinearColor(.10f,2.f,1.13f),85.f,.27f,1);
  F.Burst(At,7,true);
 }
 FluxSoundAtGain(F.GetWorld(),17,.58f);
}
void FRehearsal::Mark(AField& F,FHostile& B)
{
 if(!F.Proof.Current.Live()||!Isolated(F)||Run.Study==0)return;
 const int K=F.Bots.IndexOfByPredicate([&](const FHostile& Candidate){return &Candidate==&B;});
 if(Run.Touch(K,F.Proof.Current.Elapsed,true,false,false,false,false))BreakCue(F,K);
}
float FRehearsal::Damage(AField& F,int Index,float Power,bool Crit,bool Spell)
{
 if(!Isolated(F)||Power<=0||!FMath::IsFinite(Power)||!F.Bots.IsValidIndex(Index))return 0;
 auto& B=F.Bots[Index];
 auto& S=F.Proof.Current;
 const bool Tagged=S.Live()&&Run.Shield(Index,S.Elapsed);
 if(S.Live()&&Spell&&Run.Touch(Index,S.Elapsed,false,true,false,false,false))BreakCue(F,Index);
 const float Actual=FMath::Min(B.HP,Tagged&&Run.Shield(Index,S.Elapsed)?Power*.25f:Power);
 B.HP-=Actual;
 if(S.Live()){
  S.Hit(Actual,Spell);
  if(Run.Study==0&&Run.Touch(Index,S.Elapsed,false,false,Crit,B.Stun>0,B.HP<=0))BreakCue(F,Index);
 }
 // Instant replacement is a fresh plate, never a death, grant or respawn.
 if(B.HP<=0){
  B.HP=B.Max;
  if(S.Live())++Run.Shattered;
  F.Burst(B.At(115),4,true);
 }
 return Actual;
}
void FRehearsal::Tick(AField& F,float Dt)
{
 if(!Isolated(F))return;
 auto& R=F.Proof;
 if(F.GetActorLocation().Z< -270||F.HP<=0){
  Aborted=true;R.Restart(F);StudyRoom::Pause(F);return;
 }
 const bool Live=R.Current.Live();
 const double T=R.Current.Elapsed;
 const int I=Run.Index(T);
 for(int K=0;K<F.Bots.Num();++K){
  auto& B=F.Bots[K];
  B.Prev=B.Pos;B.Pos=Position(Run.Study,K,T);
  if(Live&&Run.Study==0&&B.Stun>0&&Run.Touch(K,T,false,false,false,true,false))BreakCue(F,K);
  B.Flash=FMath::Max(0.f,B.Flash-Dt);
  B.Stun=FMath::Max(0.f,B.Stun-Dt);
  B.Disrupt=FMath::Max(0.f,B.Disrupt-Dt);
  ProofDummy::Pose(B,Dt);
 }
 if(!Live){for(auto& Sign:Signs)Sign.Hide();Complete(F);return;}
 const int K=Run.Next(I);
 if(!F.Bots.IsValidIndex(K)||F.Bots.Num()!=Rehearsal::Plates){
  for(auto& Sign:Signs)Sign.Hide();
  return;
 }
 const bool New=I!=Seen;
 if(New){
  Seen=I;Paint=0;
  FluxSoundAtGain(F.GetWorld(),13,.42f);
 }
 auto& B=F.Bots[K];
 const double Age=T-I*Rehearsal::Period;
 Glow=FMath::Max(0.f,Glow-Dt);
 Paint-=Dt;
 if(Run.Deadline(I,T)){
  // Equal unmitigated pressure across profiles. Real defenses and
  // invulnerability, not a second simulation, handle the incoming hits.
  const float Raw=.13f*F.P->MaxHP()/Rehearsal::Incoming(F.P->Wave);
  const FVector From=B.At(131),To=F.GetActorLocation();
  const bool Clear=StudyRoom::Clear(F,From,To);
  if(Run.Study==0){
   auto& Patient=F.Bots[(K+1)%3];
   Patient.HP=Patient.Max;
   F.Flare(Patient.At(119),FLinearColor(.12f,1.72f,.60f),93.f,.46f,2);
   if(Clear)F.Bolt(From,To,1180.f,Raw);
  }else if(Clear)F.Zone(To,Run.Study==1?224.f:315.f,Raw,1.10f);
  FluxSoundAtGain(F.GetWorld(),11,.45f);
 }
 // Evaluate after Deadline so a missed window cannot flash one more amber frame.
 const auto Cue=BrassSign::Show(Run,Live,T,Glow);
 for(int N=0;N<Rehearsal::Plates;++N)if(N!=Cue.Target)Signs[N].Hide();
 const bool Brass=Cue.Target==K&&Signs[K].Pose(Cue);
 if(Paint<=0&&Run.Won(I)&&Glow>0){
  Paint=.103f;
  if(!Brass)StudyRoom::Pin(F,B.At(228),0.f,true,false);
 }
 if(Paint<=0&&Run.Open(I)){
  Paint=.103f;
  if(!Brass)StudyRoom::Pin(F,B.At(228),float(1.-Age/Rehearsal::Cutoff),false,New);
  else if(New)F.Flare(B.At(228),FLinearColor(1.5f,.45f,.13f),64.f,.18f,2);
  if(Run.Study<2){
   const int Next=Run.Study==0?(K+1)%3:Rehearsal::Echoes[I];
   if(K!=Next)F.TraceLight(B.At(90),F.Bots[Next].At(90),Run.Study==0?1:3,3.6f,.145f);
  }else{
   const FVector Pos=B.At(96);
   for(int Sideways:{-1,1}){
    const FVector Leg(0,Sideways*62.,0);
    F.TraceLight(Pos+Leg-FVector(0,0,58),Pos+Leg+FVector(0,0,58),1,6.f,.15f);
   }
  }
 }
}
