#include "VocationAction.h"
#include "Field.h"
#include "Wildhunt.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"

void FCallingCombat::Step(AField& F,float Dt)
{
 namespace C=FluxClasses;
 const auto Here=F.GetActorLocation();
 const auto Eye=F.Eye->GetComponentLocation();
 if(Drive()==C::Arcanist&&Stage>0&&Reprise<=0){
  const int I=Find(LastTarget,F);
  auto At=I>=0?Wildhunt::Body(F.Bots[I]):Center+FVector(0,0,90);
  if(!Visible(F,Eye,At))At=Place(F,At)+FVector(0,0,81);
  FGrant G;
  if(Previous==0){G.Arc=2;G.Stun=.21f;}
  if(Previous==1||Previous==7)G.Burn=2;
  if(Previous==2||Previous==4){G.Chill=2;G.Stun=.43f;}
  if(Previous==6||Previous==5){G.Stun=.82f;G.Impulse=1;}
  if(Previous==3)Recover(F,.025f*Strength);
  const float Base=F.P->Spell(Previous).Damage/FMath::Max(1.f,PowerAtStart);
  Sweep(F,At,462,FMath::Clamp(Base,.72f,1.9f)*(Stage==2?.95f:.62f),G);
  Light(F,At,150,.31f,2);
  Link(F,Here,At,1.9f);Stage=0;LastTarget.Reset();
 }
 if(Drive()==C::Gunslinger){
  if(Time>1.32f&&Marks.Num()<6){
   const int I=Look(F,4520,.963f);
   if(I>=0&&Brand(F.Bots[I])<0){
    Mark(F.Bots[I]);
    FluxSoundAtGain(F.GetWorld(),1214,.42f);
   }
  }else if(Time<=1.32f&&Beat<=0){
   for(auto& M:Marks){
    if(M.Ticks)continue;
    M.Ticks=1;
    const int I=Find(M.Target,F);
    if(I<0)continue;
    const auto& B=F.Bots[I];
    auto Body=Wildhunt::Body(B);
    if(!Visible(F,Eye,Body,B.Actor))continue;
    Enqueue(B,Eye,1.98f);Link(F,Eye+F.Eye->GetRightVector()*37+F.Eye->GetForwardVector()*91,Body,3.4f);
    Light(F,Body,81,.26f);
    FluxSoundAtGain(F.GetWorld(),928,.32f);
    ++Charge;break;
   }
   Beat=.176f;
  }
  return;
 }
 if(Drive()==C::Demolitionist&&Elapsed>.43f){
  // Arm individually. A nearby enemy can start a cascade. Untriggered
  // charges time out in sequence instead of stacking all three in one frame.
  for(int I=0;I<3;++I)if(!(Stage&(1<<I))){
   const auto Spot=Nodes[I]+FVector(0,0,53);
   bool Pop=Elapsed>=Span-1.37f+I*.4f||(Charge>0&&Beat<=0);
   if(!Pop&&Beat<=0)for(const auto& B:F.Bots)
    if(B.HP>0&&FVector::DistSquared(B.Pos,Spot)<342.*342.&&Visible(F,Spot,Wildhunt::Body(B),B.Actor)){Pop=true;break;}
   if(Pop){Mine(F,I);Beat=.34f;break;}
  }
  return;
 }
 if(Drive()==C::Necromancer||Drive()==C::Beastmaster||Drive()==C::Engineer){
  const auto ForwardNow=F.GetControlRotation().Vector().GetSafeNormal2D();
  const auto Side=FVector::CrossProduct(FVector::UpVector,ForwardNow);
  const bool Hunter=Drive()==C::Beastmaster;
  const int Prey=Hunter?Look(F,1950,.25f):-1;
  for(int I=0;I<Count;++I){
   auto& Ally=Allies[I];
   FVector Goal=Here+ForwardNow*(Drive()==C::Engineer?247.:128.)+Side*(I==0?-173.:I==1?177.:-285.);
   if(Prey>=0)Goal=F.Bots[Prey].Pos-ForwardNow*124+Side*66;
   const double Run=Hunter?930.:578.;
   FVector Path=(Goal-Ally.Point).GetClampedToMaxSize(Run*Dt);
   Ally.Pace=FMath::FInterpTo(Ally.Pace,float(Path.Size2D()/(Run*FMath::Max(Dt,.0001f))),Dt,8.f);
   if(Ally.Pulse<=0&&Path.Size2D()>2.)Ally.Aim=Path.GetSafeNormal2D();
   const auto Next=F.Nav.OnFloor(Ally.Point+Path)+FVector(0,0,10);
   if(F.Nav.Walkable(Next)&&FMath::Abs(Next.Z-Ally.Point.Z)<41.&&
      Visible(F,Ally.Point+FVector(0,0,65),Next+FVector(0,0,65)))Ally.Point=Next;
   if(FVector::DistSquared(Here,Ally.Point)>2510.*2510.)Ally.Point=Place(F,Here+Side*157);
  }
  if(Beat>0)return;
  const bool Salvo=Drive()==C::Engineer&&Charge>0;
  Volley(F,Stage%FMath::Max(1,Count),Salvo);
  if(Salvo)--Charge;
  Beat=Salvo?.147f:Hunter?.69f:Drive()==C::Engineer?.56f:.89f/FMath::Max(1,Count);
  ++Stage;return;
 }
 if(Beat>0)return;
 switch(Drive()){
 case C::Medic:
 case C::Druid:
 case C::Chronomancer:
 case C::Pyromancer:
 case C::Cryomancer:Field(F);break;
 case C::Bard:Beat=.75f-FMath::Fmod(Elapsed,.75f);break;
 case C::Warlock:
 case C::Stormcaller:{
  Marks.RemoveAll([&](const FBrand& S){return Find(S.Target,F)<0;});
  Pack(F,Eye,Drive()==C::Stormcaller?2200:2440,Drive()==C::Stormcaller?6:5,false);
  if(Drive()==C::Stormcaller&&!Marks.IsEmpty()){
   const int I=Find(Marks[0].Target,F);
   if(I>=0){
    auto& B=F.Bots[I];FGrant G;G.Arc=2.05f;
    Enqueue(B,Eye,.34f,G);Strike(F,2,B);
   }
  }
  Beat=Drive()==C::Warlock?.71f:1.27f;
  break;
 }
 case C::Ranger:case C::Duelist:case C::Rogue:
  if(Find(Partner,F)<0&&!(Drive()==C::Rogue&&!Ambush)){
   const int I=Look(F,4350,.14f);
   if(I>=0){
    auto& B=F.Bots[I];Marks.Reset();Mark(B);Partner=B.Actor;
    Light(F,Wildhunt::Body(B),72,.31f);
   }
  }
  Beat=.19f;break;
 default:Beat=.52f;break;
 }
}
void FCallingCombat::Mine(AField& F,int I)
{
 if(I<0||I>=3||(Stage&(1<<I)))return;
 Stage|=1<<I;++Charge;++Detonations;
 const auto At=Nodes[I]+FVector(0,0,57);
 FGrant G;G.Burn=1.5f;G.Impulse=2.1f;G.Stun=.51f;
 Sweep(F,At,683,1.63f,G);
 F.Pyro.Fire(F,At,105.f,FVector::UpVector,false);
 F.Burst(At,16);Light(F,At,198,.4f,2);
 FluxWorldSound(F.GetWorld(),1210,At,.65f,3200);
}
void FCallingCombat::Volley(AField& F,int I,bool Salvo)
{
 namespace C=FluxClasses;
 if(I<0||I>=Count||I>=3)return;
 auto& Ally=Allies[I];
 const bool Hunter=Drive()==C::Beastmaster;
 const auto Muzzle=Ally.Point+FVector(0,0,Hunter?58.:87.);
 const int Chosen=Hunter?Find(Partner,F):-1;
 int J=Chosen>=0&&FVector::DistSquared(Muzzle,F.Bots[Chosen].Pos)<458.*458.?Chosen:
  Look(F,Hunter?422:Salvo?3300:2650,Salvo?.03f:-1.f,Muzzle);
 if(J<0)return;
 auto& Target=F.Bots[J];
 const auto At=Wildhunt::Body(Target);
 if(!Visible(F,Muzzle,At,Target.Actor))return;
 Ally.Aim=(At-Muzzle).GetSafeNormal();Ally.Pulse=.19f;++Ally.Hits;
 FGrant G;
 if(Hunter){
  G.Stun=.23f;Partner=Target.Actor;Grace=2.1f;
  F.Pets.Cooldown=FMath::Max(0.f,F.Pets.Cooldown-.31f);
  ++Charge;
 }
 Enqueue(Target,Muzzle,Hunter?.6f:Salvo?.84f:Drive()==C::Engineer?.37f:.32f,G);
 Link(F,Rigs[I].Visible()?Rigs[I].Muzzle():Muzzle,At,Hunter?3.8f:1.9f);
 Light(F,Muzzle,Hunter?32.f:21.f,.14f);
 FluxWorldSound(F.GetWorld(),Hunter?950:Drive()==C::Engineer?1214:1179,Muzzle,.16f,2400);
}
void FCallingCombat::Field(AField& F)
{
 namespace C=FluxClasses;
 const auto Here=F.GetActorLocation();
 const auto Point=Center+FVector(0,0,79);
 const bool In=FVector::DistSquared(Here,Point)<634.*634.&&Visible(F,Here,Point);
 FGrant G;
 switch(Drive()){
 case C::Medic:
  if(In)Recover(F,.034f*Strength);
  Beat=.59f;break;
 case C::Druid:{
  const float Grow=FMath::Min(1.f,.33f+Elapsed/4.f);
  G.Stun=.56f;
  const int Held=Sweep(F,Point,680*Grow,.175f,G);
  if(In&&FVector::DistSquared(Here,Point)<FMath::Square(680*Grow))
   Recover(F,(Held?.038f:.016f)*Strength);
  Charge=Held;Beat=.77f;break;
 }
 case C::Chronomancer:
  Marks.RemoveAll([&](const FBrand& M){return Find(M.Target,F)<0;});
  Charge=Pack(F,Point,799,8,false);Beat=.24f;break;
 case C::Cryomancer:
  G.Stun=.86f;G.Chill=2.08f;
  Sweep(F,Point,738,.21f,G);Beat=1.07f;break;
 case C::Pyromancer:{
  G.Burn=2.1f;
  int Served=0;
  for(auto& B:F.Bots){
   const auto At=Wildhunt::Body(B);
   for(const auto& Node:Nodes){
    const auto Source=Node+FVector(0,0,77);
    if(FVector::DistSquared(At,Source)>397.*397.||!Visible(F,Source,At,B.Actor))continue;
    Enqueue(B,Source,.218f,G);++Served;break;
   }
   if(Served>=14)break;
  }
  Beat=.59f;break;
 }
 default:break;
 }
}
