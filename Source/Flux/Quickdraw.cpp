#include "Quickdraw.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

void UFluxSave::RepairQuick()
{
 const int Old=QuickSlots.Num();
 QuickSlots.SetNum(QuickRules::Slots);
 bool Any=false;
 for(int I=0;I<QuickRules::Slots;++I){
  int& Id=QuickSlots[I];
  if(I>=Old||Id<0||Id>=GunCount()||!Owned.Contains(Id)||QuickSlots.IndexOfByKey(Id)!=I)Id=INDEX_NONE;
  else Any=true;
 }
 if(!Any)QuickEnabled=false;
}
int UFluxSave::QuickId(int Slot)const
{
 if(!QuickRules::Slot(Slot)||!QuickSlots.IsValidIndex(Slot))return INDEX_NONE;
 const int Id=QuickSlots[Slot];
 return Id>=0&&Id<GunCount()&&Owned.Contains(Id)?Id:INDEX_NONE;
}
bool UFluxSave::QuickAssign(int Slot,int Id)
{
 if(!QuickRules::Slot(Slot)||QuickSlots.Num()!=QuickRules::Slots||
   (Id!=INDEX_NONE&&(Id<0||Id>=GunCount()||!Owned.Contains(Id)))||QuickSlots[Slot]==Id)return false;
 const int Other=Id>=0?QuickSlots.IndexOfByKey(Id):INDEX_NONE;
 if(Other!=INDEX_NONE)QuickSlots[Other]=QuickSlots[Slot];
 QuickSlots[Slot]=Id;
 if(!QuickSlots.ContainsByPredicate([](int V){return V>=0;}))QuickEnabled=false;
 return true;
}
int UFluxSave::QuickFill(int First)
{
 if(QuickSlots.Num()!=QuickRules::Slots)return 0;
 int Roles=0,Added=0;
 for(int V:QuickSlots)if(V>=0)Roles|=1<<QuickRules::Role(Gun(V).Model);
 for(int I=0;I<QuickRules::Slots;++I){
  if(QuickSlots[I]>=0)continue;
  int Best=-1,Score=-1;
  float Value=0;
  if(!Roles&&First>=0&&First<GunCount()&&Owned.Contains(First))Best=First;
  else for(int Id:Owned){
   if(Id<0||Id>=GunCount()||QuickSlots.Contains(Id))continue;
   const int Bit=1<<QuickRules::Role(Gun(Id).Model);
   const int Priority=QuickRules::Priority(Roll(Id).Favorite,!(Roles&Bit));
   if(Priority<Score)continue;
   const float DPS=DPSFor(Id);
   if(Priority>Score||DPS>Value){Best=Id;Score=Priority;Value=DPS;}
  }
  if(Best<0)break;
  QuickSlots[I]=Best;Roles|=1<<QuickRules::Role(Gun(Best).Model);++Added;
 }
 return Added;
}

namespace QuickControl
{
 static void Cue(AField& F,int Id,float Gain){
  FluxSoundAtGain(F.GetWorld(),Id,Gain);
 }
 static bool Tap(APlayerController& PC,FKey Pad,FKey K){
  return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(K);
 }
 static int Bit(FKey K){
  if(K==EKeys::LeftMouseButton)return 1;
  if(K==EKeys::RightMouseButton)return 2;
  if(K==EKeys::W)return 4;
  if(K==EKeys::A)return 8;
  if(K==EKeys::S)return 16;
  if(K==EKeys::D)return 32;
  if(K==EKeys::LeftShift)return 64;
  if(K==EKeys::RightShift)return 128;
  return 0;
 }
 static int HeldKeys(APlayerController& PC){
  int Mask=0;
  for(const auto& Key:{EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::LeftShift,EKeys::RightShift})
   if(PC.IsInputKeyDown(Key))Mask|=Bit(Key);
  return Mask;
 }
 static int Direction(APlayerController& PC){
  const bool Backward=Tap(PC,EKeys::Gamepad_DPad_Up,EKeys::Up)||Tap(PC,EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::MouseScrollUp);
  const bool Forward=Tap(PC,EKeys::Gamepad_DPad_Down,EKeys::Down)||Tap(PC,EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::MouseScrollDown);
  return int(Forward)-int(Backward);
 }
 static int Number(APlayerController& PC){
  const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
  for(int I=0;I<QuickRules::Slots;++I)if(PC.WasInputKeyJustPressed(Digits[I]))return I;
  return -1;
 }
}

void FQuickdraw::Reset(){*this=FQuickdraw{};}
void FQuickdraw::Equip(int Id){
 if(InHand>=0&&Id!=InHand)Remember=InHand;
 InHand=Id;
}
bool FQuickdraw::Blocked(FKey Key)const{return BlockKeys&&(BlockKeys&QuickControl::Bit(Key));}
void FQuickdraw::Release(APlayerController& PC){
 if(BlockKeys)BlockKeys&=QuickControl::HeldKeys(PC);
}
bool FQuickdraw::TryOpen(AField& F,APlayerController& PC)
{
 if(Active||F.Menu||F.Proof.Active||!F.P||!F.P->QuickEnabled||!F.Ready||F.Wait>0||F.Dead||F.Clear||F.HP<=0)return false;
 if(!QuickControl::Tap(PC,EKeys::Gamepad_RightThumbstick,EKeys::V)&&!PC.WasInputKeyJustPressed(EKeys::MiddleMouseButton))return false;
 if(!F.GetCharacterMovement()->IsMovingOnGround()||F.Slip.Traveling()||F.Mobility.Launch||F.Mobility.Airborne){
  F.Message(TEXT("Land to open Quickdraw   /   Y or Q still swaps"),13);return false;
 }
 Enter(F,PC,-1);return true;
}
void FQuickdraw::Configure(AField& F,APlayerController& PC,int Id){
 if(F.Menu&&F.ForgeRow>=0&&!F.Proof.Active&&F.P->Owned.Contains(Id))Enter(F,PC,Id);
}
void FQuickdraw::Enter(AField& F,APlayerController& PC,int Id)
{
 auto& P=*F.P;
 Setup=Id>=0;Active=true;Candidate=Id;Confirm=0;Notice.Reset();
 At=P.QuickSlots.IndexOfByKey(Setup?Id:P.Equipped);
 if(At<0&&Setup)At=P.QuickSlots.IndexOfByKey(INDEX_NONE);
 if(At<0)for(int I=0;I<QuickRules::Slots;++I)if(P.QuickId(I)>=0){At=I;break;}
 if(At<0)At=0;
 Pointer={};Pulse=Noise=0;
 // Do not inherit a held turn. A fresh deflection is required once
 // the stick returns to center. Digital and mouse choices remain usable.
 Pointer.Stick(PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX),PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY));
 F.Menu=true;F.ConsumeMovementInputVector();F.GetCharacterMovement()->StopMovementImmediately();F.StopJumping();
 F.FlashLight->SetIntensity(0);
 F.LineOps.Cancel();F.Vector.Cancel();F.Kiln.Cancel();F.Glass.Cancel();F.Lode.Cancel();F.Brass.Cancel();F.Aurora.Cancel();F.Firing=false;
 F.PadFeel.Sprinting=false;F.Vector.PinReady=false;F.Vector.PageHeld=0;
 F.BlockTrigger=true;F.Drift=F.Stick=FVector2D::ZeroVector;
 // One measurement on entry only. Never reveal an obscured target or update aim.
 Visible=false;Distance=15;
 if(!Setup){
  const FVector From=F.Eye->GetComponentLocation(),Look=F.GetControlRotation().Vector();
  for(const auto& Bot:F.Bots){
   if(Bot.HP<=0)continue;
   const FVector To=Bot.At(107),Delta=To-From;
   const double Metres=Delta.Size()*.01;
   if(Metres<.01||(Visible&&Metres>=Distance)||(Look|Delta.GetSafeNormal())<.7)continue;
   if(F.GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
   Distance=Metres;Visible=true;
  }
 }
 QuickControl::Cue(F,168,.55f);
}
void FQuickdraw::Fence(AField& F,APlayerController& PC)
{
 BlockKeys|=QuickControl::HeldKeys(PC);
 CloseLook=true;F.BlockTrigger=true;
}
void FQuickdraw::Leave(AField& F,APlayerController& PC)
{
 const bool Move=F.PadFeel.BlockMove,Look=F.PadFeel.BlockLook;
 F.PadFeel.Exit(F,PC);
 F.PadFeel.BlockMove|=Move;F.PadFeel.BlockLook|=Look;
 Fence(F,PC);
 F.Vector.PageHeld=0;F.Vector.PinReady=false;
 F.Drift=F.Stick=FVector2D::ZeroVector;
 F.Menu=Setup;
 Active=Setup=false;Confirm=0;Pointer={};
}
void FQuickdraw::Commit(AField& F,APlayerController& PC,int Id){
 auto& P=*F.P;
 const int Before=P.Equipped;
 if(Id<0||Id>=P.GunCount()||!P.Owned.Contains(Id)){Notice=TEXT("Empty slot. Assign a gun in the Forge.");return;}
 if(Id==Before){Leave(F,PC);return;}
 const float Ratio=FMath::Clamp(F.HP/FMath::Max(.01f,P.MaxHP()),0.f,1.f),Old=P.Cooldown();
 if(!P.Equip(Id))return;
 F.Mags.Add(Before,F.Ammo);
 // Same physical draw, partial magazines and in-flight ledger as a Y/Q swap.
 F.Equip();
 F.HP=P.MaxHP()*Ratio;
 F.Heal=QuickRules::Ratio(F.Heal,Old,P.Cooldown());
 F.Pulse=QuickRules::Ratio(F.Pulse,Old,P.Cooldown());
 F.Cursor=P.Owned.IndexOfByKey(Id);
 if(!F.Practice)F.Store();
 Leave(F,PC);QuickControl::Cue(F,170,.55f);
}
void FQuickdraw::Edit(AField& F,APlayerController& PC,bool Accept)
{
 using namespace QuickControl;
 auto& P=*F.P;
 const bool Clear=Tap(PC,EKeys::Gamepad_FaceButton_Left,EKeys::R);
 const bool Enable=Tap(PC,EKeys::Gamepad_FaceButton_Top,EKeys::C);
 const bool Fill=Tap(PC,EKeys::Gamepad_LeftShoulder,EKeys::V);
 if(int(Clear)+int(Enable)+int(Fill)+int(Accept)!=1)return;
 const int Old=P.QuickId(At);
 const TCHAR* R3Action=P.Edges.Layout==1?TEXT("opens Crew"):P.Edges.Layout==2?TEXT("casts Nova"):TEXT("strikes");
 if(Enable){
  Confirm=0;
  if(!P.QuickEnabled&&!P.QuickSlots.ContainsByPredicate([](int V){return V>=0;}))P.QuickFill(Candidate);
  P.QuickEnabled=!P.QuickEnabled;
  Notice=P.QuickEnabled?FString::Printf(TEXT("R3 opens Quickdraw. LT + R3 %s. H opens Crew."),R3Action):
   FString::Printf(TEXT("Quickdraw off. Slots retained. R3 %s."),R3Action);
 }else if(Fill){
  Confirm=0;
  const int N=P.QuickFill(Candidate);
  if(!N){Notice=TEXT("No free slot or no other weapons to add.");return;}
  Notice=FString::Printf(TEXT("Added %d. Pins first, then varied roles. Assigned guns unchanged."),N);
 }else{
  if(Clear&&Old<0){Confirm=0;Notice=TEXT("Slot already empty.");return;}
  if(Accept&&Old==Candidate){Confirm=0;Notice=TEXT("Already assigned here.");return;}
  const bool Exchange=P.QuickSlots.Contains(Candidate);
  const int Action=Clear?2:1;
  if(Old>=0&&Confirm!=Action){
   Confirm=Action;Notice=Clear?TEXT("Clear slot? Press X / R again. B / Esc cancels."):
     Exchange?TEXT("Exchange the two slots? Press A / Enter again."):TEXT("Replace this slot? Press A / Enter again. The gun stays in inventory.");
   return;
  }
  Confirm=0;
  if(!P.QuickAssign(At,Clear?INDEX_NONE:Candidate))return;
  if(!Clear)Notice=TEXT("Assigned. Tap Y or press Q to cycle guns. Pins stay unchanged.");
  else if(P.QuickEnabled)Notice=TEXT("Slot cleared. Gun retained.");
  else Notice=FString::Printf(TEXT("Slot cleared. Gun retained. Quickdraw off. R3 %s."),R3Action);
 }
 if(!F.Practice){F.Store();if(F.SaveFail)Notice=TEXT("Save failed. Retry before leaving this session.");}
 Cue(F,170,.5f);
}
void FQuickdraw::Input(AField& F,APlayerController& PC,float Dt,bool Accept)
{
 using namespace QuickControl;
 if(!Active)return;
 if(!F.Menu||F.Wait>0||!F.Ready||F.Dead||F.Clear||F.Proof.Active||!F.P||
    (Setup&&(!F.P->Owned.IsValidIndex(F.Cursor)||F.P->Owned[F.Cursor]!=Candidate||F.ForgeRow<0))){
  if(F.Menu&&Setup&&F.ForgeRow>=0&&!F.Proof.Active){Leave(F,PC);return;}
  Active=false;return;
 }
 const bool Close=Tap(PC,EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Tap(PC,EKeys::Gamepad_Special_Right,EKeys::Tab)||
    Tap(PC,EKeys::Gamepad_Special_Left,EKeys::BackSpace)||PC.WasInputKeyJustPressed(EKeys::RightMouseButton)||
    (!Setup&&(Tap(PC,EKeys::Gamepad_RightThumbstick,EKeys::V)||PC.WasInputKeyJustPressed(EKeys::MiddleMouseButton)));
 if(Close){
  if(Confirm){Confirm=0;Notice.Reset();return;}
  Leave(F,PC);return;
 }
 Pulse=FMath::Max(0.f,Pulse-Dt);Noise=FMath::Max(0.f,Noise-Dt);
 const int D=Direction(PC),N=Number(PC);
 int Next=-1;
 if(D||N>=0){Next=N>=0?N:QuickRules::Step(At,D);Pointer.Digital();}
 else{
  const double H=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX),V=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightY);
  Next=Pointer.Stick(H,V);
  float X=0,Y=0;PC.GetInputMouseDelta(X,Y);
  if(!Pointer.Analog&&(X||Y))Next=Pointer.Motion(X,Y);
 }
 if(QuickRules::Slot(Next)&&Next!=At){
  At=Next;Notice.Reset();Confirm=0;Pulse=.15f;
  if(Noise<=0){Cue(F,169,.35f);Noise=.09f;}
  return;
 }
 if(D||N>=0)return;
 const bool OK=Accept||PC.WasInputKeyJustPressed(EKeys::Enter)||PC.WasInputKeyJustPressed(EKeys::LeftMouseButton);
 if(Setup){Edit(F,PC,OK);return;}
 const bool Previous=Tap(PC,EKeys::Gamepad_FaceButton_Left,EKeys::R);
 if(Previous==OK)return;
 if(Previous&&(Remember<0||!F.P->Owned.Contains(Remember))){Notice=TEXT("Draw a second gun to enable last-weapon recall.");return;}
 Commit(F,PC,Previous?Remember:F.P->QuickId(At));
}
