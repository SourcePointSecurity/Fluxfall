#include "Breakline.h"
#include "SurfContact.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "ShotCredit.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Misc/App.h"
#include "Engine/World.h"

namespace FluxLine {
constexpr float GrenadeRadius=9.f,Blast=450.f,MaxFlight=2.35f;
constexpr float Tether=.32f,MaxPull=475.f,Stop=200.f;
bool Visible(const AField& F,FVector Start,FVector End){
 return !F.GetWorld()->LineTraceTestByChannel(Start,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
double Contact(const FVector& Difference,const FVector& Dir,double R){
 const double Dot=Difference|Dir;
 const double Inside=R*R-(Difference-Dir*Dot).SizeSquared();
 if(Inside<0.)return -1.;
 const double Side=FMath::Sqrt(Inside);
 return Dot+Side<0.?-1.:FMath::Max(0.,Dot-Side);
}
float BurstDelay(int32& Left,float Base){
 if(Left<=0)Left=3;
 return (--Left>0?.50f:2.f)*Base;
}
void CablePose(UStaticMeshComponent* Line,FVector A,FVector B,float Width){
 if(!IsValid(Line))return;
 const FVector Dir=B-A;
 Line->SetWorldLocationAndRotation((A+B)*.5,Dir.Rotation());
 Line->SetWorldScale3D(FVector(.01*Dir.Size(),.01*Width,.01*Width));
}
}

void FBreakline::Cancel(){
 Conductor.Reset();Burst=0;Charge=Lost=0;
}
void FBreakline::Equip(AField& F){
 Cancel();AudioDelay=0;Hint=F.P->Gun().Model>=22?3.6f:0.f;
}
void FBreakline::Reset(AField& F){
 StopFeedback();
 CloseSite(F);
 for(auto& R:Grenades)if(R.Body.IsValid())F.Recycle(R.Body.Get());
 for(auto& K:Cables)if(K.Line.IsValid())F.Recycle(K.Line.Get());
 *this=FBreakline{};
}
void FBreakline::StopFeedback(){
 // Cancel only our own two actions. Reusing handles avoids stacking a
 // stream of identical pulses on top of one another during automatic fire.
 if(auto* Owner=MotorOwner.Get()){
  for(uint64 Handle:{LowMotor,HighMotor})if(Handle)
   Owner->PlayDynamicForceFeedback(0.f,0.f,false,false,false,false,EDynamicForceFeedbackAction::Stop,Handle);
 }
 MotorOwner.Reset();LowMotor=HighMotor=0;HapticDelay=0;WeaponPad={};
}
void FBreakline::ReadFeedback(AField& F,APlayerController& PC){
 const auto Down=[&](FKey K){return PC.IsInputKeyDown(K)||PC.WasInputKeyJustPressed(K);};
 const bool Trigger=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.12f||Down(EKeys::Gamepad_RightTrigger);
 const bool Aim=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.12f||Down(EKeys::Gamepad_LeftTrigger);
 const bool PadAttack=Trigger||Down(EKeys::Gamepad_RightThumbstick)||Down(EKeys::Gamepad_DPad_Left)||Down(EKeys::Gamepad_RightShoulder);
 const bool Mouse=Down(EKeys::LeftMouseButton)||Down(EKeys::RightMouseButton)||Down(EKeys::MiddleMouseButton)||Down(EKeys::X);
 const bool Stick=Aim||F.PadFeel.LookRaw.Radius()>.26||F.PadFeel.MoveRaw.Radius()>.26;
 const bool Keys=Down(EKeys::W)||Down(EKeys::A)||Down(EKeys::S)||Down(EKeys::D);
 if(Mouse)ControllerInput=false;
 else if(PadAttack)ControllerInput=true;
 else if(Keys)ControllerInput=false;
 else if(Stick)ControllerInput=true;
 const bool Live=F.PadLink.Observed==FluxRoute::EState::Ready&&!F.PadLink.PreviewGuard&&
  F.Rejoin.Foreground&&!F.Rejoin.BlockPad&&!F.Test&&!F.Automation&&!F.PadLink.Simulated&&
  !GIsAutomationTesting&&!IsRunningCommandlet()&&!FApp::IsUnattended();
 if(!Live){StopFeedback();return;}
 // Ignore a held attack during reconnect until a neutral sample, then
 // accept the very next press. A mouse or keyboard hit overrides stick drift.
 WeaponPad.Read(Live,!PadAttack&&!Aim,PadAttack,Mouse,Stick,Keys);
 if((!WeaponPad.Pad||F.Menu||!F.Ready||F.Dead||F.Clear||F.Tune[7]<=0)&&MotorOwner.IsValid()){
  const auto Input=WeaponPad;
  StopFeedback();WeaponPad=Input;
 }
}
void FBreakline::Motors(AField& F,ArsenalFeel::FPair Pair,bool Priority){
 const bool Muted=F.Menu||!F.Ready||F.Dead||F.Clear||F.Tune[7]<=0||!F.Rejoin.Foreground||F.Rejoin.BlockPad;
 const bool Simulated=F.Test||F.Automation||F.PadLink.Simulated||GIsAutomationTesting;
 if(!WeaponPad.Send(F.PadLink.ActiveDevice>=0,Muted,Simulated)||(!Priority&&HapticDelay>0)||!Pair.Any())return;
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!PC->IsLocalController()||!PC->bForceFeedbackEnabled)return;
 const auto Device=FInputDeviceId::CreateFromInternalId(F.PadLink.ActiveDevice);
 if(IPlatformInputDeviceMapper::Get().GetInputDeviceConnectionState(Device)!=EInputDeviceConnectionState::Connected){
  StopFeedback();return;
 }
 if(MotorOwner.Get()!=PC&&(LowMotor||HighMotor)){StopFeedback();return;}
 MotorOwner=PC;
 const auto Shape=ArsenalFeel::Scale(Pair,F.Tune[7]);
 if(Shape.Low>0)LowMotor=PC->PlayDynamicForceFeedback(Shape.Low,Shape.Body,true,false,true,false,EDynamicForceFeedbackAction::Start,LowMotor);
 if(Shape.High>0)HighMotor=PC->PlayDynamicForceFeedback(Shape.High,Shape.Edge,false,true,false,true,EDynamicForceFeedbackAction::Start,HighMotor);
 HapticDelay=FMath::Max(Shape.Body,Shape.Edge)*.8f;
}
void FBreakline::Feedback(AField& F,float Strength,float Duration,bool Heavy){
 Motors(F,{Heavy?Strength:0.f,Strength,Duration,Duration},Heavy);
}
void FBreakline::Recoil(AField& F,float Strength,float Duration,bool Heavy,float Interval){
 if(!F.P||!WeaponPad.Pad)return;
 const auto& G=F.P->Gun();
 const float Gap=Interval>0?Interval:F.Fire>0?F.Fire:G.Interval;
 const bool Last=(Interval>0?F.Ammo<=1:F.Ammo<=0)&&G.Mag>1;
 Motors(F,ArsenalFeel::Shot(Gap,G.Pellets,Strength,Duration,Heavy,Last),true);
}
float FBreakline::BeginShot(AField& F,int Model,float Interval){
 if(Model>=22&&Model<26)++Fired[Model-22];
 if(Model!=22)Burst=0;
 if(Model==24){
  if(AudioDelay<=0){FluxSound(F.GetWorld(),24);AudioDelay=.20f;}
  Recoil(F,.13f+.14f*Charge,.085f,false,Interval);
 }else{
  const bool Heavy=Model==23||Model==25||Model==2||Model==14||Model==19||Model==20;
  Recoil(F,Heavy?.7f:.30f,Heavy?.115f:.052f,Heavy,Model==22&&Burst!=1?Interval*.5f:Interval);
 }
 return Model==22?FluxLine::BurstDelay(Burst,Interval):Interval;
}
float FBreakline::Link(AField& F,AActor* Victim){
 if(!IsValid(Victim)){Conductor.Reset();Charge=Lost=0;return 1;}
 ++Hits[2];
 if(Conductor.Get()!=Victim || Lost>.165f)Charge=0;
 else Charge=FMath::Min(1.f,Charge+FMath::Min(Lost,.1f)/.86f);
 Conductor=Victim;Lost=0;
 return 1.f+.50f*Charge;
}
void FBreakline::Beam(AField& F,FVector Muzzle,FVector End,bool OnTarget){
 const FVector D=End-Muzzle;
 F.TraceLight(Muzzle,End,1,1.2f+Charge*.72f,.065f);
 if(OnTarget){
  F.Flare(End,FLinearColor(.16f,1.8f,2.6f),47+Charge*75,.115f,2,1.3f);
  if(Charge>.04f){
   const FVector U=F.Eye->GetUpVector(),V=F.Eye->GetRightVector();
   const FVector Pivot=Muzzle+D*.44+Charge*9*(U*FMath::Cos(18*F.Age)+V*FMath::Sin(18*F.Age));
   if(FluxLine::Visible(F,Muzzle,Pivot)&&FluxLine::Visible(F,Pivot,End)){
    F.TraceLight(Muzzle,Pivot,3,.87f,.056f);
    F.TraceLight(Pivot,End,3,.87f,.056f);
   }
  }
 }
}
void FBreakline::Cable(AField& F,FHostile& Enemy,FVector Muzzle){
 ++Hits[3];
 const bool Light=!Enemy.Boss()&&!Enemy.Flying()&&Enemy.Scale<=1.15f&&Enemy.Variant!=3;
 if(Light){Enemy.Stun=FMath::Max(Enemy.Stun,.34f);Enemy.Wind=Enemy.Dash=0;}
 for(int I=Cables.Num()-1;I>=0;--I)if(Cables[I].Target.Get()==Enemy.Actor){
  if(Cables[I].Line.IsValid())F.Recycle(Cables[I].Line.Get());
  Cables.RemoveAtSwap(I);
 }
 if(Cables.Num()>=6)return;
 auto* CableMesh=F.Sprite(Light?4:5,Muzzle,FVector(2));
 FluxLine::CablePose(CableMesh,Muzzle,FluxWeakspot::Center(Enemy,110),2.45f);
 Cables.Add({Enemy.Actor,CableMesh,Light?FluxLine::Tether:.11f,Light?FluxLine::MaxPull:0.f});
 if(Light)++Pulls;
}
void FBreakline::AdvanceCables(AField& F,float Dt){
 for(int N=Cables.Num()-1;N>=0;--N){
  FCable& L=Cables[N];
  L.Life-=Dt;
  auto* B=F.Bots.FindByPredicate([&](const FHostile& E){return E.Actor==L.Target.Get();});
  const FVector Muzzle=F.Weapon->GetComponentTransform().TransformPosition(FVector(88,0,2.5));
  if(L.Life<=0||!B||F.P->Gun().Model!=25||!FluxLine::Visible(F,F.Eye->GetComponentLocation(),FluxWeakspot::Center(*B,110))){
   if(L.Line.IsValid())F.Recycle(L.Line.Get());
   Cables.RemoveAtSwap(N);continue;
  }
  if(L.Remaining>0){
   const FVector To=F.GetActorLocation()-B->Pos;
   const double Step=FMath::Min3(double(L.Remaining),double(Dt)*1760.,FMath::Max(0.,To.Size2D()-FluxLine::Stop));
   // Test a swept body, not just the end point. Narrow door frames should catch a pulled target.
   const FVector Move=F.Nav.OnFloor(B->Pos+To.GetSafeNormal2D()*Step)-B->Pos;
   if(Step>.1 && F.Nav.Walkable(B->Pos+Move) &&
      !F.GetWorld()->SweepTestByChannel(B->At(92),B->At(92)+Move,FQuat::Identity,ECC_Visibility,
       FCollisionShape::MakeCapsule(32*B->Scale,79*B->Scale),FCollisionQueryParams(NAME_None,false,&F))){
    B->Pos+=Move;B->Prev=B->Pos;B->Blocked=0;L.Remaining-=float(Step);
   }else L.Remaining=0;
  }
  FluxLine::CablePose(L.Line.Get(),Muzzle,FluxWeakspot::Center(*B,110),1.45f+L.Life*3);
 }
}
void FBreakline::Launch(AField& F,FVector Origin,FVector Dir,FVector Muzzle){
 if(Grenades.Num()>=24)return;
 auto* Body=F.Sprite(0,Origin,FVector(22,11,11));
 Body->SetVisibility(false);
 const float Damage=F.P->Damage()*(F.Relay>0?1.35f:1.f);
 Grenades.Add({Origin,Dir*5150.,Muzzle-Origin,0.f,Damage,F.Aim,0.f,0.f,F.P->Equipped,F.Ammo,Body,FFluxShotCredit::Capture(F)});
}
void FBreakline::AdvanceGrenades(AField& F,float Dt){
 using namespace FluxLine;
 for(int N=Grenades.Num()-1;N>=0;--N){
  auto& Round=Grenades[N];
  bool Ended=false;
  // Small analytic gravity steps plus swept contacts at low or uneven frame rates.
  for(float LeftTime=Dt;LeftTime>0&&!Ended;){
   const float Step=FMath::Min(LeftTime,1.f/90.f);LeftTime-=Step;
   const FVector From=Round.At;
   const FVector Path=Round.Velocity*Step-FVector(0,0,210*Step*Step);
   Round.Velocity.Z-=420*Step;Round.Flight+=Step;
   const FVector Dir=Path.GetSafeNormal();double Limit=Path.Size();
   FHitResult Hit;
   const bool Wall=F.GetWorld()->SweepSingleByChannel(Hit,From,From+Path,FQuat::Identity,ECC_Visibility,
    FCollisionShape::MakeSphere(GrenadeRadius),FCollisionQueryParams(NAME_None,false,&F));
   if(Wall)Limit=FMath::Max(0.,double(Hit.Distance)-.1);
   int Victim=INDEX_NONE,Crate=INDEX_NONE;
   bool Critical=false;int BodySlot=-1;
   for(int I=0;I<F.Bots.Num();I++){
    const auto& B=F.Bots[I];
    if(B.Maneuver.Custom()){
     const auto Tap=FluxWeakspot::Trace(F,B,From,Dir,Limit,GrenadeRadius);
     if(Tap.Slot>=0){Limit=Tap.Travel;Victim=I;Critical=Tap.Critical;BodySlot=Tap.Slot;}
     continue;
    }
    for(int H=0;H<Wildhunt::SampleCount(B);H++){
     const auto Sample=Wildhunt::Sample(B,H);
     const double At=Contact(Sample.Center-From,Dir,GrenadeRadius+Sample.Radius);
     if(At>=0&&At<Limit){Limit=At;Victim=I;Critical=Sample.Critical;BodySlot=H;}
    }
   }
   for(int I=0;I<F.Supplies.Num();I++){
    const FSupply& S=F.Supplies[I];if(S.Type>=3)continue;
    const double At=Contact(S.Pos+FVector(0,0,S.Height())-From,Dir,49.);
    if(At>=0&&At<Limit){Limit=At;Victim=INDEX_NONE;Crate=I;Critical=false;}
   }
   if(const float Barrier=F.Squad.PanelHit(From,Dir,float(Limit),GrenadeRadius);Barrier>=0){
    Round.At=From+Dir*Barrier;
    F.PanelImpact(Round.At,Round.Power);Ended=true;break;
   }
   Round.At+=Dir*Limit;Round.Range+=float(Limit);
   Ended=Wall||Victim!=INDEX_NONE||Crate!=INDEX_NONE||Round.Flight>=MaxFlight;
   if(Ended){
    if(Wall && Crate<0 && Victim<0&&!Hit.bStartPenetrating&&
       !Breakshore::Spray(F,Hit.ImpactPoint,Hit.ImpactNormal,2.3f))FluxWorldImpact(F.GetWorld(),Round.At,Hit.ImpactNormal,2.3f);
    Resolve(F,Round,Round.At,Victim,Crate,Critical,BodySlot);
   }
  }
  if(Ended){
   if(Round.Body.IsValid())F.Recycle(Round.Body.Get());
   Grenades.RemoveAtSwap(N);continue;
  }
  const FVector Offset=Round.MuzzleOffset*FMath::Max(0.,1.-Round.Flight/.095);
  const FVector Visual=Visible(F,Round.At,Round.At+Offset)?Round.At+Offset:Round.At;
  if(Round.Body.IsValid()){
   Round.Body->SetVisibility(true);
   Round.Body->SetWorldLocationAndRotation(Visual,Round.Velocity.Rotation());
  }
  if((Round.Trail-=Dt)<=0){
   Round.Trail=.033f;
   F.Flare(Visual,FLinearColor(2.3f,.71f,.14f),37,.10f,0,.32f);
   F.Particle(Visual,FX.VRand()*87,FVector(6,2,2),.18f,false);
  }
 }
}
void FBreakline::Resolve(AField& F,const FRound& R,FVector Where,int32 Victim,int32 Crate,bool Critical,int32 BodySlot){
 FluxSound(F.GetWorld(),26);
 F.Flare(Where,FLinearColor(3,.62f,.09f),172,.31f,0,3.2f);
 F.Flare(Where,FLinearColor(2,.97f,.28f),88,.24f,1,5.5f);
 F.Burst(Where,20);
 if(Crate>=0)F.Trigger(Crate,R.Id);
 // Apply the direct hit once. Defer radial selection until after swap removal.
 TWeakObjectPtr<AActor> Direct;
 if(F.Bots.IsValidIndex(Victim)){
  auto& B=F.Bots[Victim];Direct=B.Actor;
  FFluxShotCredit Credit;Credit.BodySlot=BodySlot;Credit.Incoming=R.Velocity;
  const float Mult=Credit.Multiplier(F,B,R.Id,Critical,R.Aim,R.Range,R.Ammo,R.Shot.S,&R.Shot);
  const bool Chain=R.Shot.Chain && ++F.Arc%4==0;
  const FVector From=FluxWeakspot::Center(B,120);
  if(F.Proof.Active)F.Proof.Current.Contact(Critical);
  ++Hits[1];F.Damage(Victim,R.Power*Mult,Critical,R.Id);
  if(Chain)FFluxShotCredit::Chain(F,From,R.Id,R.Power,R.Shot.RelicGrade);
 }
 for(int I=F.Bots.Num()-1;I>=0;I--){
  const auto& B=F.Bots[I];
  if(B.Actor==Direct.Get()||FVector::DistSquared(FluxWeakspot::Center(B,103),Where)>FluxLine::Blast*FluxLine::Blast)continue;
  if(!FluxLine::Visible(F,Where,FluxWeakspot::Center(B,103)))continue;
  ++Splash;F.Damage(I,R.Power*.45f,false,R.Id);
 }
}
void FBreakline::Tick(AField& F,float Dt){
 HapticDelay-=Dt;AudioDelay-=Dt;Hint-=Dt;Rewards-=Dt;
 if((Lost+=Dt)>.165f){Charge=0;Conductor.Reset();}
 AdvanceGrenades(F,Dt);
 AdvanceCables(F,Dt);
 SiteTick(F,Dt);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreaklineTiming,"Flux.Breakline.Timing",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBreaklineTiming::RunTest(const FString&){
 for(float Period:{.048f,.073f,.117f,.35f}){
  int N=0;float Sum=0;
  for(int I=0;I<300;I++)Sum+=FluxLine::BurstDelay(N,Period);
  TestTrue(TEXT("Sustained rate across complete bursts"),FMath::Abs(Sum-Period*300)<.002f&&N==0);
 }
 TestEqual(TEXT("Swept body contact"),FluxLine::Contact({100,0,0},FVector::ForwardVector,39),61.);
 TestTrue(TEXT("Do not reacquire projectile behind player"),FluxLine::Contact({-100,0,0},FVector::ForwardVector,39)<0.);
 TestEqual(TEXT("Initial contact resolves at zero distance"),FluxLine::Contact({2,0,0},FVector::ForwardVector,39),0.);
 return true;
}
#endif

