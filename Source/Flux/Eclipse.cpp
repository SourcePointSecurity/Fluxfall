#include "Field.h"
#include "BlastCue.h"
#include "FluxWeakspot.h"
#include "Hero.h"
#include "AudioFX.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"


namespace {
bool OpenRay(AField* Field,FVector A,FVector B){
 return !Field->GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Field));
}
}
// A narrow strip with an emissive core. Recycle all geometry through the shared FX pool.
void AField::TraceLight(FVector Start,FVector End,int Hue,float Width,float Time){
 if(Sparks.Num()>=282||(End-Start).SizeSquared()<1)return;
 const FVector Line=End-Start;
 auto* Strip=Sprite(Hue,(Start+End)*.5,FVector(Line.Size(),Width,Width));
 Strip->SetWorldRotation(Line.Rotation());
 Sparks.Add({Strip,FVector(0,0,Time*370),Time});
}
void AField::EclipseWeapon(int Model,FVector Origin,FVector Dir,float HitRange,float WallRange,FVector Center){
 const float DamageBase=P->Damage();
 if(Model==20){
  // Trace past the original enemy only. Geometry still blocks the penetrator.
  const FVector Exit=Origin+Dir*WallRange;
  TraceLight(Origin+Dir*HitRange,Exit,1,2.5f,.085f);
  for(int I=Bots.Num()-1;I>=0;--I){
   auto& B=Bots[I];
   if(FVector::DistSquared(FluxWeakspot::Center(B,120),Center)<1)continue;
   if(B.Maneuver.Custom()){
    const auto Tap=FluxWeakspot::Trace(*this,B,Origin,Dir,WallRange);
    if(Tap.Slot>=0&&Tap.Travel>HitRange){
     Burst(Origin+Dir*Tap.Travel,8,true);Damage(I,DamageBase*.74f);
    }
    continue;
   }
   const FVector Target=B.At(105);
   const float T=(Target-Origin)|Dir;
   if(T<=HitRange||T>=WallRange)continue;
   FVector Delta=Origin+Dir*T-Target;
   if(Delta.Size2D()<42*B.Scale&&FMath::Abs(Delta.Z)<92*B.Scale){
    Burst(Target,8,true);Damage(I,DamageBase*.74f);
   }
  }
 }else if(Model==18){
  int Next=-1;float Dist=700;
  for(int I=0;I<Bots.Num();I++){
   FVector At=FluxWeakspot::Center(Bots[I],120);float D=FVector::Dist(At,Center);
   if(D>1&&D<Dist&&OpenRay(this,Center,At)){Next=I;Dist=D;}
  }
  if(Next>=0){
   const FVector Target=FluxWeakspot::Center(Bots[Next],120);
   FVector Last=Center;
   for(int K=1;K<=7;K++){
    FVector Hop=FMath::Lerp(Center,Target,K/7.)+(K==7?FVector::ZeroVector:FMath::VRand()*16);
    TraceLight(Last,Hop,K%2?3:1,4,.13f);Last=Hop;
   }
   Damage(Next,DamageBase*.48f);
  }
 }else if(Model==19&&HitRange<1000){
  // Sweep the impulse in short increments so a blast cannot tunnel through a wall.
  for(auto& B:Bots){
   const FVector Offset=FluxWeakspot::Center(B,105)-Origin;
   if(B.Boss()||Offset.Size()>1050||(Offset.GetSafeNormal()|Dir)<.89||!OpenRay(this,Origin,FluxWeakspot::Center(B,105)))continue;
   const FVector Step=Offset.GetSafeNormal2D()*18;
   if(B.PushCD<=0){
    for(int K=0;K<9;K++){
     if(!Nav.Walkable(B.Pos+Step)||!OpenRay(this,B.At(74),B.At(74)+Step))break;
     B.Pos=Nav.OnFloor(B.Pos+Step);
    }
    B.Stun=FMath::Max(B.Stun,.28f);B.Dash=0;B.Wind=0;B.PushCD=.58f;
   }
  }
 }
}

void AField::EclipsePower(float Dt){
 FieldTick-=Dt;BarrierPulse-=Dt;
 const FVector Here=GetActorLocation();
 for(auto& B:Bots){B.Disrupt-=Dt;B.PushCD-=Dt;}
 if(PowerTime<=0)return;
 if(P->Hero==6){
  // Aim returned fire at the closest visible threat. Absorption alone works in cover.
  const float ShieldRadius=(425+100*ActiveCrew.Rank(1))*ActiveCrew.Radius;
  if(FieldTick<=0){
   FieldTick=.097f;
   for(int J=0;J<12;J++){
    FVector Axis=FVector::ForwardVector.RotateAngleAxis(J*30+Age*54,FVector::UpVector);
    FVector Base=Here+Axis*ShieldRadius-FVector(0,0,69);
    TraceLight(Base,Base+Axis.RotateAngleAxis(90,FVector::UpVector)*84,4,3,.11f);
   }
  }
  // Damage may spawn more bolts on an enrage. Process only the original set.
  for(int I=Bolts.Num()-1;I>=0;I--){
   const FVector Contact=Bolts[I].Pos;
   if(FVector::Dist(Contact,Here)>ShieldRadius||!OpenRay(this,Here,Contact))continue;
   Recycle(Bolts[I].Orb);Bolts.RemoveAtSwap(I);
   Paths.Signal(*this,SlipPaths::EGoal::Net);
   Shield=FMath::Max(Shield,FMath::Min(150.f,Shield+4*ActiveCrew.Rank(5)));
   Flare(Contact,FLinearColor(.08f,2.88f,2.25f),165,.3f,2,1.38f);Burst(Contact,5,true);
   int Best=-1;float Range=3000;
   for(int K=0;K<Bots.Num();K++){
    FVector T=FluxWeakspot::Center(Bots[K],115);
    float D=FVector::Dist(Contact,T);
    if(D<Range&&OpenRay(this,Contact,T)){Best=K;Range=D;}
   }
   if(Best>=0){
    TraceLight(Contact,FluxWeakspot::Center(Bots[Best],115),4,5,.13f);
    Damage(Best,(45.f+2*P->Level)*ActiveCrew.Hit*(1+.25f*ActiveCrew.Rank(3)));
   }
   if(BarrierPulse<=0){FluxSound(GetWorld(),15);BarrierPulse=.26f;}
  }
 }
 if(P->Hero!=7)return;
 const float Radius=(730+200*ActiveCrew.Rank(1))*ActiveCrew.Radius;
 const bool Last=PowerTime<=Dt;
 const bool PulseNow=FieldTick<=0||Last;
 if(PulseNow){
  FieldTick=.54f;
  Flare(GravityWell,FLinearColor(2.2f,.19f,1.75f),Last?540:250,.53f,1,Last?2.f:.3f);
  for(int J=0;J<30;J++){
   FVector Edge=FVector::ForwardVector.RotateAngleAxis(12*J+Age*36,FVector::UpVector);
   FVector S=GravityWell+Edge*Radius;
   TraceLight(S,S+Edge.RotateAngleAxis(95,FVector::UpVector)*Radius*.16,3,4,.35f);
   Particle(S,(GravityWell-S)*2,FVector(55,4,5),.39f,true);
  }
  if(Last){Burst(GravityWell,48,true);FluxSound(GetWorld(),11);}
 }
 for(int I=Bots.Num()-1;I>=0;--I){
  auto& B=Bots[I];FVector To=GravityWell-FluxWeakspot::Center(B,110);
  if(To.Size()>Radius||!OpenRay(this,GravityWell,FluxWeakspot::Center(B,110)))continue;
  B.Disrupt=.16f;
  if(!B.Boss()&&To.Size2D()>115){
   FVector Step=To.GetSafeNormal2D()*Dt*480;
   if(Nav.Walkable(B.Pos+Step)&&OpenRay(this,B.At(72),B.At(72)+Step))B.Pos=Nav.OnFloor(B.Pos+Step);
  }
  if(PulseNow){
   TraceLight(FluxWeakspot::Center(B,96),GravityWell,3,3,.14f);
   if(Last)B.Stun=FMath::Max(B.Stun,(1+.5f*ActiveCrew.Rank(5))*(B.Boss()?.22f:1.f));
   Damage(I,(19.f+.98f*P->Level)*ActiveCrew.Hit*(1+.2f*ActiveCrew.Rank(2))*(Last?3.f:1.f));
  }
 }
}

void AField::EclipseStrike(FHostile& B){
 const bool Rage=B.Enraged;
 const FVector Start=B.At(123),Player=GetActorLocation();
 const FVector D=(Player-Start).GetSafeNormal2D(),Across=FVector::CrossProduct(FVector::UpVector,D);
 const int Side=(B.Pattern/3)%2?1:-1;
 if(B.Type==23){
  Flare(Start+D*145,FLinearColor(3,.12f,1.36f),410,.62f,2,1.91f);
  // Two swept crescents. The wide seam changes side from one signature to the next.
  for(int K=-4;K<=4;K++){
   if(K==Side||K==Side*2)continue;
   FVector Ray=D.RotateAngleAxis(K*12,FVector::UpVector);
   Bolt(Start,Start+Ray*FMath::Max(500.,FVector::Dist2D(Player,Start))+FVector(0,0,Player.Z-Start.Z),710,14);
  }
  // Mirror the two spirals around their own exits. Starting 49 degrees
  // off the far ray keeps the open lane clear from 2.8 to 8 metres,
  // including the two extra inner detonations in the enraged pattern.
  const int First=Zones.Num();
  for(int K=0;K<(Rage?9:6);K++){
   FVector Spiral=(Across*double(-Side)).RotateAngleAxis(Side*(49+K*53),FVector::UpVector);
   Zone(Player+Spiral*(740-K*83),177,18,.92f+K*.15f);
   Zones.Last().Umbra=true;
  }
  Zone(Player,235,21,Rage?2.31f:1.86f);
  auto& Center=Zones.Last();Center.Umbra=true;
  // Rays at 12 and 24 degrees were omitted. Indicate that seam in
  // world space. Never direct a player into a wall or over a drop.
  const double Range=FVector::Dist2D(Start,Player);
  const double Gap=FMath::Clamp(.325*Range,280.,800.);
  const FVector Offset=Across*double(Side)*Gap;
  const FVector Exit=Player+Offset;
  if(Range>=525.&&FluxContact::ClearLane(*this,Player,Exit)){
   // The same exit also belongs to the earlier inner blast. At close
   // range even a 2.8m step could touch a live outer bolt. Omit the cue.
   for(int I=First;I<Zones.Num();++I){
    auto& Mark=Zones[I];
    if(FVector::Dist2D(Mark.Pos,Player)<Mark.Radius+50.)Mark.Seam=Exit-Mark.Pos;
   }
   const FVector Along=Offset.GetSafeNormal2D();
   for(int K=1;K<=3;++K){
    const FVector Tip=Nav.OnFloor(Player+Offset*(K*.31))+FVector(0,0,14);
    for(int Arm:{-1,1})TraceLight(Tip-Along*38.+D*(Arm*26.),Tip,1,4.5f,.39f);
   }
  }
  Message(TEXT("UMBRA   /   LEAVE THE SPIRAL"),16);
 }else{
  // Shield slam forces a lateral choice followed by a jump.
  for(int I=0;I<(Rage?5:4);I++){
   FVector Row=Player+D*(I-2)*310;
   for(int J=-1;J<=1;J++)if(J!=Side)Zone(Row+Across*J*360,210,18,1.07f+I*.22f);
  }
  Zone(B.Pos,880,21,3.26f);
  auto& Wave=Zones.Last();Wave.Wave=true;Wave.Ring->SetWorldScale3D(FVector(.09,.09,1));
  Message(TEXT("FAULT LINE   /   JUMP THE SHOCK"),16);
 }
}
