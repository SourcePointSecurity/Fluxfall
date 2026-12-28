#include "Sluice.h"
#include "Field.h"
#include "AudioFX.h"
#include "Cistern.h"
#include "RailArt.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Canal
{
 static void Cue(AField& F,int Id,float Gain)
 {
  FluxSoundAtGain(F.GetWorld(),Id,Gain);
 }
 static bool Eligible(const AField& F)
 {
  return F.P&&F.Ready&&!F.Practice&&!F.Proof.Active&&!F.Proof.Leaving&&!F.Automation&&
   !F.Dead&&!F.Clear&&F.Wait<=0&&F.HP>0;
 }
 static void Loose(UProceduralMeshComponent* Part)
 {
  Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);Part->SetCastShadow(false);
 }
 static FLinearColor Color(int I)
 {
  return I==Gilded?FLinearColor(1,.58f,.12f):I==Pearl?FLinearColor(.69f,.49f,1):FLinearColor(.11f,1,.88f);
 }
 static FString ReceiptLine(const FQuote& Q)
 {
  FString Line=Q.Site==Pearl?FString::Printf(TEXT("+%d school XP   /   +%d tome"),Q.Gain,Q.Pages):
   FString::Printf(TEXT("+%d weapon XP"),Q.Gain);
  if(Q.Alloy)Line+=FString::Printf(TEXT("   /   +%d alloy"),Q.Alloy);
  if(Q.Sparks)Line+=FString::Printf(TEXT("   /   +%d sparks"),Q.Sparks);
  return Line;
 }
}

void FSluice::Reset()
{
 for(auto& A:Rig)if(A.IsValid())A->Destroy();
 *this=FSluice{};
}

void FSluice::Build(AField& F)
{
 const auto* Plan=FluxCistern(F.GetWorld());
 if(!Plan||Plan->Garden()||Plan->Aerie()||!Plan->Present()||Plan->Sites.Num()!=3||Plan->Yaw.Num()!=3||!F.P||F.Practice||F.Proof.Active||F.Automation)return;
 District=Plan->Id;Wave=F.P->Wave;
 for(int I=0;I<3;++I){
  auto* A=F.GetWorld()->SpawnActor<AActor>();
  if(!A){Reset();return;}
  Rig[I]=A;
  auto* Base=NewObject<UProceduralMeshComponent>(A);
  A->SetRootComponent(Base);Canal::Loose(Base);
  const FLinearColor Tint=Plan->Region()?FLinearColor(1.f,.78f,.25f):FLinearColor(.18f,.93f,.77f);
  Lamp[I]=RailArt::Load(Base,Plan->Region()?TEXT("cis_clock_console"):TEXT("cis_reservoir_console"),Tint,8000.f,false);
  Base->RegisterComponent();
  auto* Handle=NewObject<UProceduralMeshComponent>(A);
  Handle->SetupAttachment(Base);Canal::Loose(Handle);
  Handle->SetRelativeLocation(FVector(22,0,106));
  RailArt::Load(Handle,Plan->Region()?TEXT("cis_clock_valve"):TEXT("cis_reservoir_valve"),Tint,8000.f,false);
  if(!Base->GetNumSections()||!Handle->GetNumSections()){Reset();return;}
  Handle->RegisterComponent();Wheel[I]=Handle;
  const FRotator Facing(0,Plan->Yaw[I],0);
  A->SetActorLocationAndRotation(Plan->Sites[I],Facing);
  Target[I]=Plan->Sites[I]+Facing.Vector()*22.+FVector(0,0,106);
  Stand[I]=Plan->Sites[I]+Facing.Vector()*140.;
 }
 Paint(F);
}

void FSluice::Paint(AField& F)const
{
 const int State=Canal::Read(Wave,F.P->SluiceWave,F.P->SluiceState);
 for(int I=0;I<3;++I){
  const bool Active=Canal::Open(State,I);
  const bool Spent=State!=Canal::Dry&&(I==0||State==I+1);
  const double Progress=Spent?1.:Turn.Quote.Site==I?Turn.Progress/Canal::HoldTime:0.;
  if(Wheel[I].IsValid())Wheel[I]->SetRelativeRotation(FRotator(0,0,Progress*255.));
  if(Lamp[I].IsValid())Lamp[I]->SetVectorParameterValue(TEXT("Color"),
     Active?Canal::Color(I)*(I==Near?3.2f:I==Pin?2.f:1.f):Spent?FLinearColor(.08f,.21f,.18f):FLinearColor(.09f,.07f,.10f));
 }
}

void FSluice::Cancel()
{
 Turn.Stop();Near=Hint=-1;Held=Safe=false;Offer={};
}

bool FSluice::Destination(AField& F,FVector& Point)const
{
 if(!Canal::ValidSite(Pin)||!Canal::Eligible(F)||!Rig[Pin].IsValid()||Wave!=F.P->Wave||
    !Canal::Open(Canal::Read(Wave,F.P->SluiceWave,F.P->SluiceState),Pin))return false;
 Point=Stand[Pin];return true;
}

bool FSluice::Input(AField& F,APlayerController& PC)
{
 if(!F.Chart||!F.Menu||F.Soundings.Panel||F.TrailHunt.Details||F.Foundry.Panel||!FluxCistern(F.GetWorld()))return false;
 const auto Tap=[&](FKey A,FKey B){return PC.WasInputKeyJustPressed(A)||PC.WasInputKeyJustPressed(B);};
 if(Tap(EKeys::Gamepad_RightThumbstick,EKeys::N)){
  Layer=Canal::NextLayer(Layer);
  Canal::Cue(F,Layer==Canal::Auto?388:Layer==Canal::Lower?386:387,.42f);
  return true;
 }
 if(!Tap(EKeys::Gamepad_DPad_Up,EKeys::U)||District<0||!Canal::Eligible(F)||F.P->Wave!=Wave||
    F.Courier.Running()||F.Guideway.Classic)return false;
 const int State=Canal::Read(Wave,F.P->SluiceWave,F.P->SluiceState);
 Pin=Canal::NextPin(State,Pin);
 if(Pin>=0){F.Soundings.Track=false;F.Guideway.Mode=FBreadcrumbs::EFocus::Auto;}
 F.Guideway.Tick(F,0,true);Canal::Cue(F,388,.35f);
 return true;
}

void FSluice::Step(AField& F,float Dt)
{
 if(District<0)return;
 Hint=-1;
 if(!Canal::Eligible(F)||Wave!=F.P->Wave||F.Menu||F.Chart){Cancel();return;}
 const auto* Plan=FluxCistern(F.GetWorld());
 if(!Plan||Plan->Id!=District||Plan->Sites.Num()!=3){Cancel();return;}
 auto& P=*F.P;
 const int State=Canal::Read(Wave,P.SluiceWave,P.SluiceState);
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||State>=Canal::GunPaid||F.Cabinet.Near||F.Soundings.Hold.Nearby>=0||F.Quick.Active||F.Courier.Running()){
  if(Near>=0){Cancel();Paint(F);}return;
 }
 const FVector Pos=F.GetActorLocation(),Eye=F.Eye->GetComponentLocation(),Forward=F.GetControlRotation().Vector();
 int Candidate=-1,Approach=-1;
 for(int I=0;I<3;++I){
  if(!Rig[I].IsValid()||(!I&&State==Canal::Primed))continue;
  const auto Offset=Pos-Plan->Sites[I];
  const double Dist=Offset.SizeSquared2D();
  if(FMath::Abs(Offset.Z-98.)>58||Dist>520.*520.)continue;
  const double Centered=(Target[I]-Eye).GetSafeNormal()|Forward;
  if(Centered<.82||
     F.GetWorld()->LineTraceTestByChannel(Eye,Target[I],ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
  if(Dist>305.*305.||(Offset|Rig[I]->GetActorForwardVector())<68.||Centered<.965){
   if(Canal::Open(State,I))Approach=I;
   continue;
  }
  Candidate=I;break;
 }
 if(Candidate<0){
  if(Near>=0){Cancel();Paint(F);}
  Hint=Approach;
  return;
 }
 const int I=Candidate;
 const auto Q=P.ValveOffer(I);
 if(I!=Near&&I&&F.Age>=ChimeAt&&State==Canal::Primed){
  ChimeAt=F.Age+1.;Canal::Cue(F,390+I,.32f);
 }
 Near=I;Offer=Q;
 Held=PC->IsInputKeyDown(EKeys::RightMouseButton)||PC->IsInputKeyDown(EKeys::Gamepad_LeftTrigger)||
      PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.35f;
 Safe=!F.Firing&&F.Fire<=0&&F.Reload<=0&&F.Swap<=0&&F.Slide<=0&&F.Cast<=0&&F.Hurt<=0&&
      F.SinceHit>.65f&&!F.PadFeel.BlockLeft&&!F.Slip.Traveling()&&!(F.Brass.InFlight()||F.Aurora.InFlight())&&
      !PC->IsInputKeyDown(EKeys::LeftMouseButton)&&!PC->IsInputKeyDown(EKeys::Gamepad_RightTrigger)&&
      PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)<.14f&&
      !PC->IsInputKeyDown(EKeys::Gamepad_LeftShoulder)&&!PC->IsInputKeyDown(EKeys::Gamepad_RightShoulder)&&
      !PC->IsInputKeyDown(EKeys::One)&&!PC->IsInputKeyDown(EKeys::Two)&&
      F.GetVelocity().SizeSquared2D()<42.*42.&&F.GetCharacterMovement()->IsMovingOnGround();
 const double Before=Turn.Progress;
 const bool Done=Turn.Step(Q,Held,Safe,Dt);
 if(!Done){
  if(Before<=0&&Turn.Progress>0)Canal::Cue(F,389,.36f);
  if(Before>.35&&Turn.Progress<=0)Canal::Cue(F,395,.27f);
  Paint(F);return;
 }
 if(P.TurnValve(Q,F.Practice)){
  const auto Ink=Canal::Color(I);
  if(!I){
   Receipt=TEXT("TWIN VALVES    /    Choose one");
   Reward=TEXT("Lower    weapon + alloy     /     Upper    spell + tome");
  }else{
   Receipt=I==Canal::Gilded?FString(P.Gun(Q.Id).Name):FString(P.SpellName(Q.Id))+TEXT("   /   LEGENDARY");
   Reward=Canal::ReceiptLine(Q);
  }
  if(Pin==I)Pin=-1;
  F.Flare(Target[I],Ink*2,86,.53f,2,2.f);
  F.Message(Receipt,I?392+I:390);F.NoticeColor=Ink;
  F.Cabinet.DropLine=Reward;
  F.SavePending=true;
  F.Guideway.Tick(F,0,true);
 }
 Cancel();Paint(F);
}
