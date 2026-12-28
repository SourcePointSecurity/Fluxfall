#include "Proofroom.h"
#include "Field.h"
#include "ProofroomArena.h"
#include "ProofDummy.h"
#include "Hero.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"

const TCHAR* FProofSetup::Name() const
{
 static constexpr const TCHAR* Names[]={TEXT("Single"),TEXT("Strafe"),TEXT("Pierce"),TEXT("Cluster")};
 return Names[FMath::Clamp(Lane,0,3)];
}
FVector FProofSetup::Location(int32 I,double Time)const
{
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
  return DuplicateObject<UFluxSave>(P,GetTransientPackage());
 }
 static FString Spells(const UFluxSave* P)
 {
  const int32 A=P->SpellSlot(0),B=P->SpellSlot(1);
  return FString::Printf(TEXT("%s  /  %s"),P->SpellName(A),P->SpellName(B));
 }
}

void FProofRoom::Enter(AField& F,bool UseLoan,bool Drills)
{
 if(Active||F.Practice||!F.P||F.Story)return;
 *this=FProofRoom{};
 Active=true;Loan=UseLoan;
 Exercise.Enabled=Drills&&!UseLoan&&F.P->JourneyId==1;
 for(int32 I=0;I<8;++I)Tune[I]=F.Tune[I];
 SavedPad=F.PadFeel.Config;
 F.OutputCab.BeforeRange=F.OutputCab.Applied;
 F.Story=F.P;F.Practice=true;F.Ready=true;
 F.ProofKits.Reset();F.ProofKits.SetNum(2);
 if(Loan){
  F.P=NewObject<UFluxSave>();
  auto* P=F.P.Get();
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
 }else F.P=ProofLab::Copy(F.Story.Get());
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
 *this=FProofRoom{};TitleLatch=true;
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
 F.Eye->SetRelativeLocation(FVector(0,0,68));
 if(auto* Control=F.GetController())Control->SetControlRotation(FVector(Setup.Meters()*100.,0,-45).Rotation());
 F.WearFocus();
 if(Exercise.Enabled){Exercise.Arm(F);return;}
 for(int32 I=0;I<Setup.Count();++I){
  auto& B=F.Bots.AddDefaulted_GetRef();B.Type=0;B.Max=B.HP=100000.f;B.Scale=1;
  B.Pos=B.Prev=Setup.Location(I,0);
  ProofDummy::Create(F,B);
 }
}
void FProofRoom::Start(AField& F)
{
 if(Exercise.Enabled||!Active||Current.Started||Pending||Console||F.Menu||F.P==F.Story)return;
 Current.Started=true;
 F.ProofPending=ProofLab::Copy(F.P.Get());
}
void FProofRoom::Edit(AField& F)
{
 if(!Active)return;
 // An edit must not mix two builds inside a measured run or overwrite a saved result.
 Pending=true;Current.Interrupted=Current.Started&&!Current.Done;F.ProofPending=nullptr;
}
void FProofRoom::Complete(AField& F)
{
 if(!Active||Current.Done||Current.Interrupted||Current.Elapsed<10.||!F.ProofPending)return;
 Current.Done=true;
 F.ProofKits[Slot]=F.ProofPending;F.ProofPending=nullptr;
 auto& Out=Runs[Slot];Out.Score=Current;Out.Setup=Setup;
 auto* P=F.ProofKits[Slot].Get();
 Out.Gun=P->Equipped;Out.Hero=P->Hero;Out.Book=ProofLab::Spells(P);
}
void FProofRoom::Position(AField& F,float Dt)
{
 if(Current.Started)LaneClock+=Dt;
 for(int32 I=0;I<F.Bots.Num();++I){
  auto& B=F.Bots[I];
  B.Prev=B.Pos;B.Pos=Setup.Location(I,LaneClock);
  B.Flash=FMath::Max(0.f,B.Flash-Dt);B.Stun=FMath::Max(0.f,B.Stun-Dt);
  B.Disrupt=FMath::Max(0.f,B.Disrupt-Dt);
  ProofDummy::Pose(B,Dt);
 }
}
void FProofRoom::Tick(AField& F,float Dt)
{
 if(Exercise.Enabled){Exercise.Tick(F,Dt);return;}
 Complete(F);
 Position(F,Dt);
 if(F.GetActorLocation().Z< -270 || F.HP<=0){Restart(F);return;}
}
bool FProofRoom::Input(AField& F,APlayerController& PC,bool Accept)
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
 if(Exercise.Enabled)return Exercise.Input(F,PC,Accept);
 if(!Console){
  if(F.Menu)return false;
  if(Pending){Restart(F);return true;}
  if(!Press(EKeys::Gamepad_DPad_Right,EKeys::M))return false;
  F.Menu=Console=true;F.GetCharacterMovement()->StopMovementImmediately();
  F.FlashLight->SetIntensity(0);Preview=F.P->Equipped;Next=Setup;
  return true;
 }
 if(Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)){Leave(F);return true;}
 if(Back||PC.WasInputKeyJustPressed(EKeys::M)){Console=F.Menu=false;return true;}
 const int32 Step=int32(Press(EKeys::Gamepad_RightShoulder,EKeys::E))-int32(Press(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 if(Step){
  const int32 Model=F.P->Gun(Preview).Model;
  for(int32 I=1;I<=(AfterstormBook::Palisade+1);++I){
   const int32 NextModel=(Model+I*Step+AfterstormBook::Palisade+1)%(AfterstormBook::Palisade+1);
   if(NextModel==Model)break;
   const int32* Id=F.P->Owned.FindByPredicate([&](int32 Candidate){return F.P->Gun(Candidate).Model==NextModel;});
   if(Id){Preview=*Id;break;}
  }
 }else if(DX||DY){
  Next.Lane=(Next.Lane+DY+4)%4;Next.Distance=(Next.Distance+DX+3)%3;
 }else if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::X)){
  Slot=1-Slot;
  if(F.ProofKits[Slot]){
   F.P=ProofLab::Copy(F.ProofKits[Slot].Get());Setup=Runs[Slot].Setup;
  }else F.P=ProofLab::Copy(F.P.Get());
  Restart(F);Console=F.Menu=true;
 }else if(Press(EKeys::Gamepad_FaceButton_Top,EKeys::R)){
  if(F.ProofKits[Slot]){
   F.P=ProofLab::Copy(F.ProofKits[Slot].Get());Setup=Runs[Slot].Setup;Restart(F);
  }
 }else if(Accept){
  F.P->Equip(Preview);Setup=Next;Restart(F);
 }
 return true;
}
