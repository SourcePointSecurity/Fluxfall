#include "Meridian.h"
#include "Field.h"
#include "AudioFX.h"
#include "StormWarden.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

namespace FluxDial
{
 bool Visible(AField& F,FVector From,FVector To){
  return !F.GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,
     FCollisionQueryParams(NAME_None,false,&F));
 }
 bool Touches(AField& F,const FVector& A,const FVector& B){
  const FVector Center=F.GetActorLocation();
  float Radius,Half;
  F.GetCapsuleComponent()->GetScaledCapsuleSize(Radius,Half);
  const FVector Vertical(0,0,FMath::Max(0.f,Half-Radius));
  FVector Point,Other;
  FMath::SegmentDistToSegmentSafe(A,B,Center-Vertical,Center+Vertical,Point,Other);
  return FVector::DistSquared(Point,Other)<=FMath::Square(Radius+4.f)&&Visible(F,A,Other);
 }
}

void FMeridian::Cancel()
{
 Phase=EPhase::Rest;
 Remaining=0;
 Pilot.Reset();
}
bool FMeridian::Glint(const FHostile& B)
{
 return B.Type==DriftOrrery::Type && B.Wind>0 && B.Wind<=.39f && B.Stun<=0;
}
bool FMeridian::Sweeping(const FHostile& B)const{
 return Phase==EPhase::Sweep&&Pilot.Get()==B.Actor;
}
void FMeridian::Wind(AField& F,FHostile& B)
{
 Pilot=B.Actor;
 Phase=EPhase::Ranging;
 Bearing=(B.Pattern/3)%2?1:-1;
 Axis=(B.Lock-B.Pos).GetSafeNormal2D();
 if(Axis.IsNearlyZero())Axis=FRotator(0,B.Turn,0).Vector();
 Origin=B.Pos+FVector(0,0,53);
 B.WarningVoice=FluxSound(F.GetWorld(),B.Pattern%3==2?58:55);
}
FVector FMeridian::Along(double Degrees)const
{
 return Axis.RotateAngleAxis(Degrees,FVector::UpVector);
}
FVector FMeridian::Edge(AField& F,double Turn)const
{
 const FVector To=Origin+Reach*Along(Turn);
 FHitResult Obstruction;
 if(F.GetWorld()->LineTraceSingleByChannel(Obstruction,Origin,To,ECC_Visibility,
     FCollisionQueryParams(NAME_None,false,&F)))return Obstruction.ImpactPoint;
 return To;
}
float FMeridian::HitScale(AField& F,FHostile& B,bool Critical,bool& Tally)
{
 if(B.Type!=DriftOrrery::Type)return 1.f;
 // The last glint of the pupil is an interrupt. A critical hit one
 // moment earlier still gets normal critical damage and no lost ammo.
 if(Critical&&!Tally&&Glint(B)){
  Tally=true;
  StormWarden::Silence(B);
  B.Wind=B.Strike=B.Readiness=0;
  B.Exposure=2.37f;B.Stun=1.24f;B.Attack=2.81f;
  ++B.Pattern;
  ++Collapses;
  Cancel();
  F.Flare(DriftOrrery::Eye(B),FLinearColor(.12f,3.1f,4.8f),237,.31f,1,2.43f);
  for(int I=0;I<3;I++)F.Burst(DriftOrrery::Satellite(B,I),9,true);
  F.LineOps.Feedback(F,.5f,.09f,true);
  F.Message(TEXT("ORRERY    /    DIAL BROKEN"),59);
  // The interrupting round also benefits from the opening.
 }
 return B.Exposure>0?1.38f:1.f;
}
void FMeridian::Fire(AField& F,FHostile& B)
{
 const int Card=B.Pattern++%3;
 B.Strike=.34f;B.Attack=B.Enraged?1.9f:2.32f;
 if(!Pilot.IsValid()||Pilot.Get()!=B.Actor||B.Stun>0){
  Cancel();return;
 }
 if(Card==1){
  // A low horizontal sweep stays at a fixed world elevation. Either
  // edge, high ground, a well-timed jump or solid cover beats the beam.
  Hit=false;
  Phase=EPhase::Sweep;
  Remaining=SweepTime;
  B.Attack+=.75f;
  FluxSound(F.GetWorld(),57);
  F.LineOps.Feedback(F,.4f,.075f);
  return;
 }
 const FVector Cross=FVector::CrossProduct(FVector::UpVector,Axis);
 if(Card==0){
  const int N=B.Enraged?5:4;
  for(int Side:{-1,1}){
   const FVector Muzzle=DriftOrrery::Muzzle(B,Side);
   if(!FluxDial::Visible(F,B.At(100),Muzzle))continue;
   F.Flare(Muzzle,FLinearColor(4.f,.61f,.18f),151,.208f,2,1.41f);
   for(int K=0;K<N;K++){
    // The leading bolts converge. Subsequent bolts spread past the
    // opposite flank at different speeds, with room to move between.
    FVector End=B.Lock-Cross*(Side*K*231.);
    F.Bolt(Muzzle,End,(B.Enraged?1150:970)+K*86,12);
   }
  }
  FluxSound(F.GetWorld(),56);
 }else{
  // Three satellites project a clock face. The gap rotates on the
  // second pulse. Every disc uses the game's slope-aware zone marker.
  for(int Ring=0;Ring<2;Ring++){
   const double Radius=Ring?692.:348.;
   for(int K=0;K<8;++K){
    if(K==(Ring?3:2) || K==(Ring?7:6))continue;
    if(!B.Enraged&&Ring&&K%4==0)continue;
    const FVector At=B.Lock+Along(Bearing*45.*K)*Radius;
    if(!FluxDial::Visible(F,B.Lock,At))continue;
    F.Zone(At,Ring?183.f:146.f,15.f,Ring?1.79f:1.19f);
   }
  }
  F.Zone(B.Lock,191.f,19.f,1.06f);
  for(int I=0;I<3;++I){
   const FVector Orb=DriftOrrery::Satellite(B,I);
   if(FluxDial::Visible(F,Orb,B.Lock))F.TraceLight(Orb,B.Lock,3,2.1f,.128f);
   F.Flare(Orb,FLinearColor(3.1f,.31f,4.f),104,.235f,1,1.03f);
  }
  FluxSound(F.GetWorld(),56);
 }
 Cancel();
}

void FMeridian::Update(AField& F,float Dt)
{
 if(Phase==EPhase::Rest)return;
 if(!Pilot.IsValid()){Cancel();return;}
 auto* B=F.Bots.FindByPredicate([&](const FHostile& Hostile){return Hostile.Actor==Pilot.Get();});
 if(!B||B->HP<=0){Cancel();return;}
 if(Phase==EPhase::Ranging){
  if(B->Wind<=0)Cancel();
  return;
 }
 if(B->Stun>0){
  Cancel();return;
 }
 const float A=Remaining;
 Remaining=FMath::Max(0.f,Remaining-Dt);
 if(!Hit){
  // At maximum range, a 0.7 degree angular step leaves less than 33 cm
  // between successive segments. The target is a real 3D capsule.
  const double Prev=Bearing*Angle*(1.-2.*A/SweepTime);
  const double Now=Bearing*Angle*(1.-2.*Remaining/SweepTime);
  const int Count=FMath::Max(1,FMath::CeilToInt(FMath::Abs(Now-Prev)/.7));
  for(int J=0;J<=Count;++J){
   const FVector Tip=Edge(F,FMath::Lerp(Prev,Now,double(J)/Count));
   if(FVector::DistSquared(Tip,Origin)<1.)continue;
   if(FluxDial::Touches(F,Origin,Tip)){
    Hit=true;
    if(F.Evade<=0&&F.SinceHit>=.26f){
     F.TakeHit(19,true,{ImpactCue::EKind::Beam,Origin-F.GetActorLocation()});
     ++Caught;
    }else ++Dodged;
    break;
   }
  }
 }
 if(Remaining<=0){
  if(!Hit)++Dodged;
  Cancel();
 }
}
