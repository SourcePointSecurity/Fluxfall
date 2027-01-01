#include "Field.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"

void AField::AttackExtra(FHostile& B){
 if(B.Ambush&&BreakshoreSignals::Release(*this,B))return;
 const FVector Here=GetActorLocation(),At=B.At(114),Direction=(B.Lock-At).GetSafeNormal();
 const bool Exposed=!GetWorld()->LineTraceTestByChannel(At,Here,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
 switch(B.Type){
 case 15:{
  B.Guard=2;B.Attack=2.7f;
  const auto Port=SightlineVisual::Discharge(*this,B,At,B.Lock);
  const auto Line=(B.Lock-Port).GetSafeNormal();
  for(int I=-1;I<=1;I++)Bolt(Port,Port+Line.RotateAngleAxis(I*9,FVector::UpVector)*1200,660,14);
  FluxSound(GetWorld(),14);break;
 }
 case 16:
  B.Dash=.38f;B.Attack=2;
  Zone(B.Lock,182,13,1.08f);break;
 case 17:{
  B.Attack=2.3f;
  for(int I=-1;I<=1;I+=2){
   FVector DecoyPoint=Here+Direction.RotateAngleAxis(I*88,FVector::UpVector)*450;
   if(Nav.Walkable(DecoyPoint))Zone(DecoyPoint,181,11,.98f);
  }
  Bolt(At,B.Lock,1040,13);
  if(Exposed&&B.Pattern%2==0){
   FVector To=B.Pos+Direction.GetSafeNormal2D().RotateAngleAxis(90,FVector::UpVector)*420;
   To=Nav.OnFloor(To);
   if(Nav.Walkable(To)&&!GetWorld()->LineTraceTestByChannel(At,To+FVector(0,0,119),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))){
    Burst(At,17,true);B.Pos=To;Burst(B.At(114),17,true);
   }
  }
  break;
 }
 case 18:
  SightlineVisual::Discharge(*this,B,At,B.Lock);
  for(int I=0;I<3;I++)Zone(B.Lock+GetVelocity().GetSafeNormal2D()*I*335,215,16,.91f+I*.21f);
  B.Attack=2.65f;FluxSound(GetWorld(),11);break;
 case 19:
  if(Exposed&&Evade<=0&&FVector::Dist2D(B.Lock,Here)<190){
   FVector Line=SightlineVisual::Discharge(*this,B,At,Here)-Here;
   Particle(Here+.5*Line,Line.GetSafeNormal(),FVector(Line.Size(),6,6),.35f,true);
   Bind=1.7f;TakeHit(7,false,{ImpactCue::EKind::Beam,Line});FluxSound(GetWorld(),11);
  }else Bolt(SightlineVisual::Discharge(*this,B,At,B.Lock),B.Lock,930,10);
  B.Attack=3;break;
 case 20:
  for(int I=0;I<3;I++)Bolt(At,B.Lock+GetVelocity()*(I*.29),785+I*240,7);
  FluxSound(GetWorld(),14);B.Attack=1.62f;break;
 }
 B.Pattern++;
}

void AField::AnimateExtra(FHostile& B,float Dt,float Windup,float Recoil,float StrikeValue){
 B.Orbit+=Dt;
 if(B.Variant&&B.Orbit>.17f&&!(B.Type==15&&B.Guard>0)){
  B.Orbit=0;
  auto* Trail=Sprite(B.Variant==1?1:B.Variant==2?3:0,B.At(172)+FMath::VRand()*13,FVector(4,5,13));
  Sparks.Add({Trail,FVector(0,0,130),.31f});
 }
 if(B.Type==15&&B.Guard>0){
  for(int I=2;I<4;I++)B.Limb[I]->SetRelativeRotation(FRotator(32,I==2?13:-13,I==2?9:-9));
  if(B.Orbit>.18f){
   B.Orbit=0;const FVector Front=FRotator(0,B.Turn,0).Vector();
   for(int K=-2;K<=2;K++)Particle(B.At(90)+Front.RotateAngleAxis(K*20,FVector::UpVector)*84,FVector(0,0,82),FVector(100,5,6),.2f,true);
  }
 }
 if(B.Type==17){
  bool Fade=B.Attack>.8f&&B.Flash<0&&B.Wind<=0&&B.Stun<=0&&B.Marked<=0;
  if(Fade!=B.Cloaked){
   B.Cloaked=Fade;
   for(USceneComponent* Part:B.Actor->GetRootComponent()->GetAttachChildren())if(Part!=B.Core)Part->SetVisibility(!Fade);
  }
 }
 if(B.Type<15)return;
 for(int I=2;I<4;I++){
  float Side=I==2?-1.f:1.f;
  float Cycle=FMath::Sin(Age*6+B.Phase+Side);
  FRotator R=B.Limb[I]->GetRelativeRotation();
  switch(B.Type){
   case 16:R=FRotator(48+25*Windup-54*StrikeValue,Side*(22-34*StrikeValue),Side*Cycle*12);break;
   case 17:R=FRotator(21+Cycle*13,Side*(21+30*Windup),Side*(33+29*Cycle));break;
   case 18:R=FRotator(8+Windup*125-StrikeValue*85,Side*24,0);break;
   case 19:R=FRotator(49+Windup*42+Cycle*16,Side*(25-41*Windup),-Side*21);break;
   case 20:R=FRotator(0,Side*8,Side*Age*990);break;
   case 21:R=FRotator(38+Cycle*14+48*Windup-31*StrikeValue,Side*(27+Cycle*8),Side*Recoil*26);break;
   case 23:{
    const float Beat=FMath::Sin(Age*(B.Enraged?8.f:5.f));
    R=FRotator(3*Cycle,Side*(6-22*Windup+35*StrikeValue),-Side*(12+Beat*24+Windup*32-StrikeValue*21));
    break;
   }
   case 24:R=FRotator(B.Exposure>0?-30:5+32*Windup-46*StrikeValue,Side*(B.Exposure>0?39:6-17*Windup),Side*(11+17*StrikeValue));break;
   case 22:R=FRotator(-18+Windup*27-StrikeValue*89+Cycle*11,Side*18,Side*(24+Windup*35));break;
  }
  B.Limb[I]->SetRelativeRotation(R);
 }
}
