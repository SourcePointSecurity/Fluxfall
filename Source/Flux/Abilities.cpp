#include "Field.h"
#include "FluxWeakspot.h"
#include "Hero.h"
#include "Finish.h"
#include "AudioFX.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

void AField::AdvanceContract(int Kind){
 if(Summit.Active()||Dungeon.Active()||Lantern.Active()||Estuary.Active()||Opera.Active()||Passage.Active()||Redoubt.Active())return;
 if(Proof.Active){if(Kind==2)Proof.Start(*this);return;}
 if(Practice||Kind!=Contract||P->BountyWave==P->Wave||Counted>=Enamel::Goal(Kind))return;
 if(++Counted<Enamel::Goal(Kind))return;
 P->BountyWave=P->Wave; P->Contracts=FMath::Min(10000000,P->Contracts+1);P->GrantAlloy(35);
 for(int N=0;N<12;N++)if(P->Contracts>=Enamel::Coats[N].Need)P->StyleBits|=1<<N;
 ContractFlash=4;SavePending=true;Turbo=12;
 FluxSound(GetWorld(),17);Burst(GetActorLocation()+GetControlRotation().Vector()*140,20,true);
}

void AField::StartPower(int H){
 const FVector Here=GetActorLocation();
 const FVector Front=GetControlRotation().Vector().GetSafeNormal2D();
 if(H==3){
  PowerTime=ActiveCrew.Duration;
  for(auto& B:Bots){
   if(FVector::Dist2D(Here,B.Pos)>1250||GetWorld()->LineTraceTestByChannel(Here,FluxWeakspot::Center(B,110),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))continue;
   B.HeatSource=INDEX_NONE;B.Burn=2+ActiveCrew.Rank(2); B.HeatDamage=(11+.8f*P->Level)*ActiveCrew.Hit*(1+.2f*ActiveCrew.Rank(3));
   Burst(FluxWeakspot::Center(B,92),12);
  }
 }
 if(H==4){
  Evade=FMath::Max(Evade,.55f+.2f*ActiveCrew.Rank(3));
  Bind=0;FillMag();Turbo=4;
  for(auto& B:Bots){
   if(FVector::Dist2D(Here,B.Pos)>1500+200*ActiveCrew.Rank(4))continue;
   if(GetWorld()->LineTraceTestByChannel(Here,FluxWeakspot::Center(B,110),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))continue;
   B.Marked=ActiveCrew.Mark;
   B.Stun=FMath::Max(B.Stun,(.8f+ActiveCrew.Rank(5))*(B.Boss()?.25f:1.f));
   B.Wind=B.Dash=0;
   FVector D=FluxWeakspot::Center(B,110)-Here;
   Particle(Here+.5*D,D.GetSafeNormal(),FVector(D.Size(),3,3),.2f,true);
  }
  if(ActiveCrew.Dash>0){
   LaunchCharacter(Front*ActiveCrew.Dash+FVector(0,0,90),true,true);
   Slide=.35f;
  }
 }
 if(H==6){
  PowerTime=ActiveCrew.Duration;
  Shield=FMath::Max(Shield,44.f+12*ActiveCrew.Rank(2));FieldTick=0;
 }
 if(H==7){
  PowerTime=ActiveCrew.Duration;FieldTick=0;
  GravityWell=Here+Front*910;
  FHitResult Surface;
  if(GetWorld()->LineTraceSingleByChannel(Surface,Here,GravityWell,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))
   GravityWell=Surface.Location+Surface.Normal*50;
  Burst(GravityWell,25,true);
 }
 if(H==5){PowerTime=ActiveCrew.Duration;OrbitTime=0;}
}

void AField::Powers(float Dt){
 EclipsePower(Dt);
 ContractFlash-=Dt;Bind-=Dt;Turbo-=Dt;OrbitTime-=Dt;
 for(int I=Bots.Num()-1;I>=0;I--){
  FHostile& B=Bots[I];B.Marked-=Dt;B.Guard-=Dt;B.HeatTick-=Dt;
  if(B.Burn>0){
   B.Burn-=Dt;
   if(B.HeatTick<=0){
    B.HeatTick=.42f;
    for(int J=0;J<6;J++)Particle(B.At(60)+FMath::VRand()*37,FVector(0,0,350+J*37),FVector(32,5,6),.25f,false);
    Damage(I,B.HeatDamage,false,B.HeatSource);
   }
  }
 }
 if(P->Hero!=5||PowerTime<=0||OrbitTime>0)return;
 OrbitTime=ActiveCrew.Interval;
 FVector Here=GetActorLocation(),Front=GetControlRotation().Vector(),Right=GetControlRotation().RotateVector(FVector::RightVector);
 int Target=-1;float Best=ActiveCrew.Range;
 for(int I=0;I<Bots.Num();I++){
  const FVector D=FluxWeakspot::Center(Bots[I],105)-Here;
  if(D.Size()>=Best||GetWorld()->LineTraceTestByChannel(Here,Here+D,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))continue;
  Target=I;Best=D.Size();
 }
 for(int J=0;J<3;J++){
  const double T=Age*4+J*2.094;
  FVector Start=Here+Front*115+Right*FMath::Cos(T)*86+FVector(0,0,64+FMath::Sin(T)*52);
  Burst(Start,3);
  if(Target>=0){
   FVector Ray=FluxWeakspot::Center(Bots[Target],125)-Start;
   Particle(Start+Ray*.5,Ray.GetSafeNormal(),FVector(Ray.Size(),1.8,1.8),.11f,false);
  }
 }
 if(Target>=0){
  if(ActiveCrew.Rank(4)&&Shield<100)Shield=FMath::Min(100.f,Shield+8*ActiveCrew.Rank(4));
  Damage(Target,(43.f+P->Level*1.65f)*(1+.2f*ActiveCrew.Rank(2)));
 }
}
