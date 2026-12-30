#include "CrewMotion.h"
#include "Field.h"
#include "AudioFX.h"
#include "Hero.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProceduralMeshComponent.h"

namespace HighlineCrew {
static bool Clear(const AField& F,const FVector& A,const FVector& B){
 return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static void Ring(AField& F,const FVector& Center,float Radius,int Hue,float Life,bool Radial){
 const int Count=Radial?24:18;
 for(int I=0;I<Count;++I){
  const FVector Axis=FVector::ForwardVector.RotateAngleAxis(I*(360./Count)+F.Age*(Radial?0:8),FVector::UpVector);
  const FVector A=F.Nav.OnFloor(Center+Axis*Radius)+FVector(0,0,13);
  if(!HighlineCrew::Clear(F,Center+FVector(0,0,96),A))continue;
  const FVector B=A+Axis.RotateAngleAxis(Radial?0:96,FVector::UpVector)*(Radial?76.:Radius*.17);
  F.TraceLight(A,B,Hue,Radial?4.3f:2.7f,Life);
 }
}
}

void FCrewMotion::RecoverFlight(AField& F){
 if(Launch||Airborne){
  F.GetCharacterMovement()->GravityScale=F.Anomaly==1?.6f:1.f;
  F.GetCharacterMovement()->AirControl=.55f;
 }
 Launch=Airborne=false;
}
void FCrewMotion::Release(){
 for(auto& Part:Kite){
  if(auto* M=Part.Get())M->DestroyComponent();
  Part.Reset();
 }
 Linked=false;
}
void FCrewMotion::Reset(AField& F){
 F.Constellation.Clear(F);
 F.After.Reset(F);
 F.Sol.Reset(F);
 F.Furnace.Reset(F);
 F.Firefly.Reset(F);
 F.PilotRites.Reset(F);
 F.OperatorArt.Reset(F);
 RecoverFlight(F);Release();Elapsed=PaintTimer=0;
 Pulses=Landings=Received=0;
}

bool FCrewMotion::Prepare(AField& F){
 const int H=F.P->Hero;
 if(H!=Crew::Tern&&H!=Crew::Briar)return true;
 const auto S=Crew::Build(F.P);
 const FVector Here=F.GetActorLocation();
 const auto Query=FCollisionQueryParams(NAME_None,false,&F);
 auto* W=F.GetWorld();FHitResult Hit;
 if(H==Crew::Tern){
  if(Launch||Airborne||!F.GetCharacterMovement()->IsMovingOnGround())return false;
  const float Top=F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
  const float R=F.GetCapsuleComponent()->GetScaledCapsuleRadius();
  const FVector From=Here+FVector(0,0,Top-R);
  // The launch can be shortened by a roof, but never spend a charge under a low lintel.
  if(W->SweepSingleByChannel(Hit,From,From+FVector(0,0,158),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(R),Query)){
   F.Message(TEXT("UPDRAFT   /   Move clear of the ceiling"),-1);
   return false;
  }
  return true;
 }
 if(Deployed())return false;
 // Tilt down to keep the drone close. Looking ahead places it at full reach.
 const FVector View=F.Eye->GetComponentLocation();
 const FVector Aim=F.GetControlRotation().Vector();
 const FVector Ahead=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
 const double Reach=Aim.Z<-.08?FMath::Clamp(175.*Aim.Size2D()/-Aim.Z,142.,double(S.Range)):double(S.Range);
 // Trace to the actual pad, shortening the reach for walls and map edges.
 const FVector SweepEnd=View+Ahead*Reach;
 double Space=Reach;
 if(W->SweepSingleByChannel(Hit,View,SweepEnd,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(43.f),Query))
  Space=Hit.Distance-7;
 for(double D=Space;D>=115;D-=55.){
  const FVector Test=View+Ahead*D;
  if(!F.Nav.Walkable(Test))continue;
  const FVector Foot=F.Nav.OnFloor(Test);
  if(FMath::Abs(Foot.Z-Here.Z)>590.)continue;
  const FVector At=Foot+FVector(0,0,213);
  if(W->SweepTestByChannel(View,At,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(45.f),Query))continue;
  if(W->OverlapBlockingTestByChannel(At,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(48.f),Query))continue;
  if(!HighlineCrew::Clear(F,At,Foot+FVector(0,0,20)))continue;
  Ground=Foot;Anchor=At;return true;
 }
 F.Message(TEXT("FIELD KITE   /   Aim at open ground"),-1);
 return false;
}

void FCrewMotion::Begin(AField& F){
 const auto& S=F.ActiveCrew;
 // A second attempt succeeded. Retire the placement hint without dismissing other messages.
 if((S.Hero==Crew::Tern&&F.Toast.StartsWith(TEXT("UPDRAFT   /")) )||
    (S.Hero==Crew::Briar&&F.Toast.StartsWith(TEXT("FIELD KITE   /"))))F.ToastTime=0;
 Elapsed=PaintTimer=0;Pulses=Landings=Received=0;
 if(S.Hero==Crew::Tern){
  FVector Dir=F.GetLastMovementInputVector().GetSafeNormal2D();
  if(Dir.IsNearlyZero())Dir=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
  Launch=true;Airborne=false;
  F.GetCharacterMovement()->AirControl=S.Control;
  F.LaunchCharacter(Dir*S.Dash+FVector(0,0,S.Lift),true,true);
  FluxSound(F.GetWorld(),34);
  F.Flare(F.GetActorLocation()-FVector(0,0,70),FLinearColor(.16f,1.75f,2.5f),270,.32f,1,1.2f);
  for(int I=0;I<13;++I){
   const FVector D=Dir.RotateAngleAxis(I*27.69,FVector::UpVector);
   F.Particle(F.GetActorLocation()+D*35,D*327+FVector(0,0,-153),FVector(62,4,5),.31f,true);
  }
  return;
 }
 if(S.Hero!=Crew::Briar)return;
 F.PowerTime=S.Duration;
 for(int I=0;I<4;++I){
  auto* M=NewObject<UProceduralMeshComponent>(&F);
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCanEverAffectNavigation(false);
  M->SetCastShadow(false);M->SetWorldLocation(Anchor);
  FluxLoadMesh(M,I==0?TEXT("kite_body"):TEXT("kite_arm"));M->RegisterComponent();Kite[I]=M;
 }
 FluxSound(F.GetWorld(),36);
 const FVector A=F.Eye->GetComponentLocation()+F.GetControlRotation().Vector()*75-FVector(0,0,42);
 F.TraceLight(A,Anchor,4,3.5f,.23f);F.Flare(Anchor,FLinearColor(.21f,2.54f,1.03f),110,.32f,2,1.3f);
 Paint(F,0);
}

void FCrewMotion::Land(AField& F){
 const auto& S=F.ActiveCrew;
 const FVector Now=F.GetActorLocation(),Foot=F.Nav.OnFloor(Now);
 RecoverFlight(F);++Landings;
 FluxSound(F.GetWorld(),35);F.Shock=FMath::Max(F.Shock,.12f);
 const bool Supply=S.Mode==1;
 const FLinearColor Cyan(.12f,1.85f,2.9f);
 F.Flare(Foot+FVector(0,0,16),Cyan,300,.38f,1,1.35f);
 HighlineCrew::Ring(F,Foot,Supply?180:S.Radius,Supply?4:1,.24f,true);
 for(int I=0;I<20;++I){
  const FVector N=FVector::ForwardVector.RotateAngleAxis(I*18,FVector::UpVector);
  F.Particle(Foot+N*61+FVector(0,0,20),N*720+FVector(0,0,165),FVector(59,3,4),.39f,true);
 }
 if(Supply){
  const int Max=F.P->Magazine();
  F.Ammo=FMath::Clamp(F.Ammo+FMath::CeilToInt(S.Mag*Max),0,Max);
  F.Mags.Add(F.P->Equipped,F.Ammo);
  F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+S.Mana);
  F.Message(TEXT("RESUPPLY   /   ROUNDS + MANA"),-1);
  return;
 }
 for(auto& E:F.Bots){
  const FVector End=E.At(88);
  if(FVector::DistSquared(End,Now)>FMath::Square(S.Radius)||!HighlineCrew::Clear(F,Now,End))continue;
  E.Stun=FMath::Max(E.Stun,S.Stun*(E.Boss()?.22f:1.f));
  E.Dash=0;E.Wind=0;
  // A ray out of the pawn would fill the lens during a landing.
  const FVector Impact=FMath::Lerp(Foot+FVector(0,0,29),End,.42);
  F.TraceLight(Impact,End,1,2.9f,.14f);
 }
}

void FCrewMotion::Support(AField& F){
 const auto& S=F.ActiveCrew;
 ++Pulses;
 const bool Shock=S.Stun>0;
 for(int I=1;I<=3;++I)if(auto* M=Kite[I].Get()){
  const FVector Lamp=M->GetComponentTransform().TransformPosition(FVector(22,0,-4.5));
  F.Flare(Lamp,FLinearColor(.32f,2.86f,1.27f),49,.34f,2,1.1f);
 }
 HighlineCrew::Ring(F,Ground,S.Radius,Shock?1:4,.25f,true);
 F.Flare(Ground+FVector(0,0,34),Shock?FLinearColor(.32f,1.1f,3.f):FLinearColor(.2f,2.4f,.83f),260,.36f,1,1.f);
 if(Linked){
  ++Received;FluxSound(F.GetWorld(),37);
  F.Paths.Signal(F,SlipPaths::EGoal::Kite);
  F.Shield=FMath::Max(F.Shield,FMath::Min(F.P->MaxHP()*.25f,F.Shield+F.P->MaxHP()*S.Shield));
  F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+S.Mana);
  F.TraceLight(Anchor,F.GetActorLocation()-FVector(0,0,27),4,4,.24f);
 }
 if(Shock){
  for(auto& E:F.Bots){
   const FVector End=E.At(108);
   if(E.Boss()||FVector::DistSquared(End,Anchor)>FMath::Square(S.Radius)||!HighlineCrew::Clear(F,Anchor,End))continue;
   E.Stun=FMath::Max(E.Stun,S.Stun);E.Dash=E.Wind=0;
   F.TraceLight(Anchor,End,1,4,.17f);
  }
 }
}

void FCrewMotion::Paint(AField& F,float Dt){
 const auto& S=F.ActiveCrew;
 const float Next=(Pulses+1)*S.Interval-Elapsed;
 const float Raise=Next<=.30f&&Pulses<S.Pulses()?FMath::Clamp(1.f-Next/.3f,0.f,1.f):0.f;
 const float Lower=Pulses?FMath::Max(0.f,1.f-(Elapsed-Pulses*S.Interval)*2.f):0.f;
 const float T=FMath::Max(Raise,Lower);
 const float Yaw=Elapsed*38.f;
 const float Bloom=T*T*(3.f-2.f*T);
 const FVector At=Anchor+FVector(0,0,5*FMath::Sin(Elapsed*3.f));
 if(auto* M=Kite[0].Get())M->SetWorldLocationAndRotation(At,FRotator(0,Yaw,0));
 for(int I=1;I<=3;++I)if(auto* M=Kite[I].Get()){
  const float Bearing=Yaw+(I-1)*120.f;
  const FVector Pivot=FVector(10,0,1).RotateAngleAxis(Bearing,FVector::UpVector);
  M->SetWorldLocationAndRotation(At+Pivot,FRotator(-12.f+36.f*Bloom,Bearing,0));
 }
 if((PaintTimer-=Dt)<=0){
  PaintTimer=.15f;
  // Distinguish a linked support field through a dotted vertical trace.
  for(int J=0;J<5;++J){
   const double U=(J+FMath::Frac(Elapsed*2.f))*.2;
   const FVector V=FMath::Lerp(Ground+FVector(0,0,12),At-FVector(0,0,13),U);
   F.TraceLight(V,V+FVector(0,0,14),Linked?4:1,1.5f,.153f);
  }
  HighlineCrew::Ring(F,Ground,S.Radius,Linked?4:1,.18f,false);
 }
}

void FCrewMotion::Update(AField& F,float Dt){
 if(!Launch&&!Deployed())return;
 const auto& S=F.ActiveCrew;
 if(!F.P||F.HP<=0||S.Hero!=F.P->Hero){Reset(F);return;}
 Elapsed+=Dt;
 if(Launch){
  auto* Move=F.GetCharacterMovement();
  if(Move->IsFalling()){
   Airborne=true;
   if((PaintTimer-=Dt)<=0){
    PaintTimer=.045f;
    const FVector Prop=F.GetActorLocation()-FVector(0,0,49);
    const FVector Side=F.GetActorRightVector()*28;
    const FVector Trail=-F.GetVelocity()*.49+FVector(0,0,-240);
    for(int Dir:{-1,1})F.Particle(Prop+Side*Dir,Trail,FVector(55,3,3),.2f,true);
   }
  }else if(Airborne&&Move->IsMovingOnGround())Land(F);
  else if(Elapsed>.25f)RecoverFlight(F);
  return;
 }
 if(S.Hero!=Crew::Briar){Release();return;}
 const FVector Player=F.GetActorLocation();
 const FVector FlatOrigin=Ground+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 Linked=FVector::DistSquared(FlatOrigin,Player)<=FMath::Square(S.Radius)&&HighlineCrew::Clear(F,Anchor,Player);
 const bool End=F.PowerTime<=Dt||Elapsed>=S.Duration;
 Paint(F,Dt);
 const int Due=S.PulsesDue(End?S.Duration:Elapsed);
 while(Pulses<Due)Support(F);
 if(End){Release();F.PowerTime=0;}
}

FString FCrewMotion::Status(const AField& F)const{
 const auto& S=F.ActiveCrew;
 if(Launch)return S.Mode==1?TEXT("UPDRAFT   /   LAND TO RESUPPLY"):S.Mode==2?TEXT("THUNDERHEAD   /   LAND TO STUN"):TEXT("UPDRAFT   /   LAND TO STUN");
 if(!Deployed())return FString();
 const int Left=S.Pulses()-Pulses;
 if(Left<=0)return TEXT("KITE    /    RETURNING");
 return FString::Printf(TEXT("KITE   %d   /   %.1fs     %s"),Left,FMath::Max(.0f,(Pulses+1)*S.Interval-Elapsed),Linked?TEXT("LINKED"):TEXT("OUT OF LINK"));
}

