#include "PetTeam.h"
#include "PetLaurel.h"
#include "Field.h"
#include "AudioFX.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

namespace PetSupport
{
 static bool Clear(const AField& F,FVector A,FVector B,AActor* Target=nullptr)
 {
  FCollisionQueryParams Params(NAME_None,false,&F);
  if(Target)Params.AddIgnoredActor(Target);
  return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Params);
 }
 static int32 Locate(const AField& F,const TWeakObjectPtr<AActor>& Owner)
 {
  return !Owner.IsValid()?INDEX_NONE:F.Bots.IndexOfByPredicate([&](const FHostile& B){
   return Owner.Get()==B.Actor&&B.HP>0;
  });
 }
 // An interrupt-only Caravan target stops taking partner damage at one
 // health. Leave its windup for the player and keep the assist available.
 static bool Protected(const AField& F,const FHostile& B)
 {
  return B.HP<=1.f&&B.Caravan.Kind&&!B.Caravan.Earned&&F.P&&F.P->CaravanPaid<F.P->Wave;
 }
 static bool Within(const AField& F,const FHostile& B,float Range)
 {
  if(B.HP<=0||!IsValid(B.Actor)||B.Cloaked||Protected(F,B))return false;
  const auto Start=F.Eye->GetComponentLocation();
  const auto End=Wildhunt::Body(B);
  if(FVector::DistSquared(Start,End)>FMath::Square(Range*100.))return false;
  return Clear(F,Start,End,B.Actor);
 }
 static bool Grouped(const AField& F,int32 Lead)
 {
  const auto Place=Wildhunt::Body(F.Bots[Lead]);
  for(int32 I=0;I<F.Bots.Num();I++){
   const FHostile& B=F.Bots[I];
   if(I==Lead||B.HP<=0||B.Cloaked||!IsValid(B.Actor)||Protected(F,B))continue;
   const auto End=Wildhunt::Body(B);
   if(FVector::DistSquared(Place,End)<=600.*600.&&Clear(F,Place,End,B.Actor))return true;
  }
  return false;
 }
 struct FHit{TWeakObjectPtr<AActor> Actor;double Range;};
}

bool FPetTeam::Playing(const AField& F)const
{
 return F.P&&FieldPet::Valid(Id)&&F.P->PetSlot==Id&&!F.Practice&&!F.Proof.Active&&
  !F.Proof.Leaving&&F.Ready&&!F.Dead&&!F.Clear&&F.HP>0&&!F.Menu&&!F.AirGate.Open&&F.Wait<=0&&
  !F.Trek.Choosing(F)&&!F.Swarm.Resting(F);
}

void FPetTeam::Reset(AField& F)
{
 *this={};Sync(F);
}

void FPetTeam::Sync(AField& F)
{
 const int NewId=F.P&&FieldPet::Valid(F.P->PetSlot)&&!F.Practice&&!F.Proof.Active?F.P->PetSlot:0;
 if(NewId==Id)return;
 // A new partner inherits the shared recovery even after dismissal.
 const float Kept=Cooldown;
 *this={};
 Id=NewId;
 Cooldown=FMath::Max(Kept,FieldPet::Initial(Id));
 Period=Cooldown;
}

int32 FPetTeam::Credit(AField& F,bool Boss,bool Storm,bool Relay,bool Chain)
{
 if(!Playing(F)||F.P->ReadOnly()||F.Story||F.Showcase)return 0;
 const auto Up=FieldPet::Credit(*F.P,Boss,Storm,Relay,Chain);
 if(Up.Promotion()){
  LastLevel=Up.After;Toast=3.6f;Joy=.78f;
  FluxSoundAtGain(F.GetWorld(),823,.49f);
  FluxWorldSound(F.GetWorld(),Voice(Id,3),Source(F),.37f,2200);
 }
 return Up.Gain;
}

float FPetTeam::Amplify(const FHostile& B,float Original)const
{
 if(Releasing||!FieldPet::Valid(Id)||MarkTime<=0||MarkScale<=0||Original<=0||!Marked.IsValid()||B.Actor!=Marked.Get())
  return Original;
 return Original*(1+MarkScale);
}

FVector FPetTeam::Source(const AField& F)const
{
 const FVector Muzzle=F.PetEscort.Source(F);
 if(!Muzzle.IsNearlyZero())return Muzzle;
 const FTransform T=F.Eye->GetComponentTransform();
 const auto At=T.TransformPosition(FVector(65,-77,-27));
 return PetSupport::Clear(F,T.GetLocation(),At)?At:T.GetLocation();
}

int32 FPetTeam::Target(const AField& F)const
{
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Look=F.GetControlRotation().Vector();
 const float MaxRange=FieldPet::Call(Id).Range;
 TArray<PetSupport::FHit,TInlineAllocator<32>> Picks;
 for(const auto& B:F.Bots){
  if(B.HP<=0||!IsValid(B.Actor)||B.Cloaked||PetSupport::Protected(F,B))continue;
  const auto Delta=Wildhunt::Body(B)-Eye;
  const double Dist=Delta.Size();
  if(Dist>MaxRange*100.)continue;
  const double Angle=Look|Delta.GetSafeNormal();
  // Don't pull distant enemies behind the operator. Faro prefers an active
  // windup. Cirrus and aimed firing prefer the target in the crosshair.
  if(Angle<-.19&&Dist>620)continue;
  double Value=Dist+(1-Angle)*(Id==FieldPet::Cirrus||F.Aim>.5f?4600.:820.);
  if(B.Wind>0)Value-=Id==FieldPet::Faro?3200.:330.;
  if(B.Boss()&&Id==FieldPet::Cirrus)Value-=500.;
  Picks.Add(PetSupport::FHit{B.Actor,Value});
 }
 Picks.Sort([](const auto& A,const auto& B){return A.Range<B.Range;});
 for(const auto& Pick:Picks){
  const int32 I=PetSupport::Locate(F,Pick.Actor);
  if(I!=INDEX_NONE&&PetSupport::Within(F,F.Bots[I],MaxRange))return I;
 }
 return INDEX_NONE;
}

void FPetTeam::Benefit(AField& F,const FieldPet::FAction& Action)
{
 using S=FieldPet::EStat;
 const float Full=F.P->MaxHP();
 const auto World=F.GetWorld();
 const int Mag=F.P->Magazine();
 if(Action.Read(S::Rounds)>0&&F.Ammo<Mag&&F.Swap<=0){
  const int Amount=FMath::Max(1,FMath::RoundToInt(Mag*Action.Read(S::Rounds)*.01f));
  F.Ammo=FMath::Min(F.Ammo+Amount,Mag);
  F.Mags.Add(F.P->Equipped,F.Ammo);
 }
 if(Action.Read(S::Cure)>0)F.HP=FMath::Min(Full,F.HP+Full*Action.Read(S::Cure)*.01f);
 if(Action.Read(S::Guard)>0)F.Shield=FMath::Max(F.Shield,Full*Action.Read(S::Guard)*.01f);
 if(Action.Read(S::Mana)>0)F.Magic.Mana+=FMath::Min(Action.Read(S::Mana),FMath::Max(0.f,F.Magic.MaxMana-F.Magic.Mana));
 if(F.Heal>0)F.Heal=FMath::Max(0.f,F.Heal-Action.Read(S::Mend));
 if(F.Pulse>0)F.Pulse=FMath::Max(0.f,F.Pulse-Action.Read(S::Nova));
 if(F.DashCD>0)F.DashCD=FMath::Max(0.f,F.DashCD-Action.Read(S::Evade));
 int Count=FMath::RoundToInt(Action.Read(S::Screen));
 if(Count>0&&World){
  const auto Center=F.GetActorLocation();
  for(int32 I=F.Bolts.Num()-1;I>=0&&Count>0;--I){
   const auto& B=F.Bolts[I];
   if(B.StitchProtected||B.Life<=0||FVector::DistSquared(Center,B.Pos)>540.*540.||
     (B.Velocity|(Center-B.Pos))<=0||!PetSupport::Clear(F,Center,B.Pos))continue;
   F.TraceLight(Center,B.Pos,3,1.7f,.10f);
   if(B.Orb)F.Recycle(B.Orb);
   F.Bolts.RemoveAtSwap(I);
   ++Stops;--Count;
  }
 }
}

void FPetTeam::Release(AField& F,int32 Lead,bool Echo)
{
 using S=FieldPet::EStat;
 if(!Playing(F)||!F.Bots.IsValidIndex(Lead))return;
 const auto Species=FieldPet::Call(Id);
 const auto& First=F.Bots[Lead];
 if(!PetSupport::Within(F,First,Species.Range))return;
 const FVector Point=Wildhunt::Body(First);
 FVector Origin=Source(F);
 // A strafe can tuck the pet behind cover after telegraphing. Keep the assist
 // on the player's clear lane, testing each segment before emitting any beam.
 if(!PetSupport::Clear(F,Origin,Point,First.Actor)){
  const FTransform T=F.Eye->GetComponentTransform();
  const FVector Aim=T.GetLocation();
  const FVector Palm=T.TransformPosition(FVector(38,-20,-16));
  if(PetSupport::Clear(F,Aim,Palm)&&PetSupport::Clear(F,Palm,Point,First.Actor))Origin=Palm;
  else if(PetSupport::Clear(F,Aim,Point,First.Actor))Origin=Aim;
  else return;
 }
 if(!Echo){
  FieldPet::FSignal State;
  State.HP=F.HP/FMath::Max(1.f,F.P->MaxHP());
  State.Mana=F.Magic.Mana/FMath::Max(1.f,F.Magic.MaxMana);
  State.Magazine=F.Ammo/float(FMath::Max(1,F.P->Magazine()));
  State.Enemy=First.HP/FMath::Max(1.f,First.Max);
  State.Distance=float(FVector::Distance(F.Eye->GetComponentLocation(),Point)*.01);
  State.Winding=First.Wind>0;
  State.Hurt=RecentHit>0;State.Loaded=RecentLoad>0;State.Aimed=F.Aim>.5f;
  State.Dodged=RecentDodge>0;State.Spell=RecentSpell>0;
  State.Warden=First.Boss();State.Crowd=PetSupport::Grouped(F,Lead);
  const int Code=FieldPet::Code(*F.P,Id);
  Trigger=FieldPet::Prepare(Id,Code,State);
  Pair=PetLaurel::Apply(Trigger,Id,Code,PetLaurel::Medals(*F.P,Id));
  Period=Cooldown=Trigger.Period(Id);
  Follow=Trigger.Read(S::Echo)>0?.62f:0;
  ++Assists;
  if(F.P->Plate==UndertowPlate::Accord)F.Ward.Cue(F,UndertowPlate::EEvent::Assist);
  Benefit(F,Trigger);
 }
 const float Ceiling=Trigger.Strength(Id)*(Echo?Trigger.Read(S::Echo):1.f);
 const float Power=Ceiling*FMath::Max(1.f,F.P->DPSFor(F.P->Equipped));
 TArray<PetSupport::FHit,TInlineAllocator<24>> List;
 List.Add(PetSupport::FHit{First.Actor,-1});
 if(Trigger.Hits()>1){
  for(const FHostile& B:F.Bots){
   if(B.Actor==First.Actor||B.HP<=0||!IsValid(B.Actor)||B.Cloaked)continue;
   const auto End=Wildhunt::Body(B);
   const double D2=FVector::DistSquared(Point,End);
   if(D2<=600.*600.&&PetSupport::Clear(F,Point,End,B.Actor)&&PetSupport::Within(F,B,Species.Range))
    List.Add(PetSupport::FHit{B.Actor,D2});
  }
  List.Sort([](const auto& A,const auto& B){return A.Range<B.Range;});
 }
 const FLinearColor Color=Ink(Id);
 Flash=.32f;Destination=Point;
 const int Style=Id==FieldPet::Faro?0:Id==FieldPet::Nori?4:3;
 FluxWorldSound(F.GetWorld(),Voice(Id,2),Origin,Echo?.22f:.43f,2200);
 F.Flare(Origin,Color,64,.17f,1);
 TGuardValue<bool> Suppress(Releasing,true);
 int Hit=0;
 for(const auto& Item:List){
  if(Hit>=Trigger.Hits()||F.HP<=0||F.Clear||F.Dead||!F.P||F.P->PetSlot!=Id)break;
  const int Index=PetSupport::Locate(F,Item.Actor);
  if(Index==INDEX_NONE)continue;
  FHostile& B=F.Bots[Index];
  const auto End=Wildhunt::Body(B);
  const bool Secondary=Item.Range>=0;
  if(!PetSupport::Clear(F,Secondary?Point:Origin,End,B.Actor))continue;
  // Every target passes through the existing damage accounting and boss
  // gates. Don't finish an unpaid carrier before its interrupt window.
  const bool Boss=B.Boss();
  float Amount=FMath::Min(Power*(Secondary?.65f:1.f),B.Max*(Boss?.019f:.55f));
  if(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave)
   Amount=FMath::Min(Amount,FMath::Max(0.f,B.HP-1.f));
  if(Amount<=0)continue;
  if(!Echo&&!Boss&&!B.Patrol.Kind&&Trigger.Read(S::Stun)>0)
   B.Stun=FMath::Max(B.Stun,Trigger.Read(S::Stun));
  if(!Echo&&!Secondary&&Trigger.Read(S::Mark)>0){
   Marked=B.Actor;MarkTime=3.2f+Trigger.Read(S::Duration);
   MarkScale=Trigger.Read(S::Mark)*.01f;
  }
  if(Id==FieldPet::Tock)F.Pyro.Arc(F,Secondary?Point:Origin,End,Secondary?.64f:.96f,true);
  if(Id==FieldPet::Faro&&!Secondary)F.Pyro.Fire(F,End,46.f,FVector::UpVector,false);
  F.TraceLight(Secondary?Point:Origin,End,Style,Secondary?1.6f:2.5f,.16f);
  F.Flare(End,Color,88,.16f,1);
  for(int J=0;J<(Secondary?2:5);J++){
   const auto Dir=FVector(1,0,.48).RotateAngleAxis(72.*J+Id*23.,FVector::UpVector);
   F.Particle(End+12.*Dir,Dir*176.,FVector(9,3,3),.21f,true);
  }
  ++Contacts;++Hit;
  F.Damage(Index,Amount);
 }
 if(!Echo&&Hit){
  Result=FString::Printf(TEXT("%s    /    %d hit"),ANSI_TO_TCHAR(FieldPet::Card(Id).Signature),Hit);
  if(Pair>=0){
   Result=ANSI_TO_TCHAR(PetLaurel::Gift(Id,Pair).Name);
   // Brief linked chevrons next to the companion. Never obscure the reticle.
   const auto Up=FVector::UpVector;
   const auto Right=F.Eye->GetRightVector();
   if(!F.OutputCab.Applied.Compact&&FVector::DistSquared(Origin,F.Eye->GetComponentLocation())>118.*118.){
    for(int Row=0;Row<2;++Row){
     const auto Rim=Origin+Up*(18.+Row*5.);
     for(int Side:{-1,1})F.TraceLight(Rim+Right*(Side*6.)+Up*3.,Rim,Style,.96f,.18f);
    }
   }
  }
  Focus=1.3f;
 }
}

void FPetTeam::Tick(AField& F,float Dt)
{
 Sync(F);
 if(Dt<=0)return;
 Cooldown=FMath::Max(0.f,Cooldown-Dt);
 if(!Playing(F))return;
 auto Decay=[Dt](float& Timer){Timer=FMath::Max(0.f,Timer-Dt);};
 Decay(MarkTime);Decay(Flash);Decay(Toast);Decay(Joy);Decay(Focus);
 Decay(RecentDodge);Decay(RecentHit);Decay(RecentLoad);Decay(RecentSpell);
 if(!MarkTime||PetSupport::Locate(F,Marked)==INDEX_NONE){Marked.Reset();MarkScale=MarkTime=0;}
 if(F.Hurt>0)RecentHit=3;
 if(F.Cast>0)RecentSpell=4;
 if(F.Evade>0)RecentDodge=4;
 if(Follow>0){
  Decay(Follow);
  if(Follow<=0)Release(F,Target(F),true);
  return;
 }
 if(Charge>0){
  Decay(Charge);
  const int I=PetSupport::Locate(F,Pending);
  if(I!=INDEX_NONE)Destination=Wildhunt::Body(F.Bots[I]);
  if(Charge<=0){
   Pending.Reset();
   if(I!=INDEX_NONE){
    const int Ready=PetSupport::Protected(F,F.Bots[I])?Target(F):I;
    if(Ready!=INDEX_NONE)Release(F,Ready,false);
   }
   if(Cooldown<=0)Cooldown=.38f;
  }
  return;
 }
 if(Cooldown>0)return;
 const int Lead=Target(F);
 if(Lead==INDEX_NONE){Cooldown=.14f;return;}
 Pending=F.Bots[Lead].Actor;
 Destination=Wildhunt::Body(F.Bots[Lead]);
 Charge=.33f;
 FluxWorldSound(F.GetWorld(),Voice(Id,1),Source(F),.32f,2200);
}
