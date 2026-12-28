#include "Firefly.h"
#include "Field.h"
#include "FireflyPath.h"
#include "FireflyView.h"
#include "AudioFX.h"
#include "Hero.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace FireflyCast
{
static bool Clear(AField& F,FVector A,FVector B)
{
 return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static auto Sweep(AField& F,FVector Forward)
{
 return [&F,Forward](FVector A,FVector B){
  const FVector Top(0,0,52);
  // Keep a further half stride in hand for the muzzle of the running rig.
  return !F.GetWorld()->SweepTestByChannel(A+Top,B+Top+Forward*40.,FQuat::Identity,
    ECC_Visibility,FCollisionShape::MakeSphere(31.f),FCollisionQueryParams(NAME_None,false,&F));
 };
}
struct FPick
{
 TWeakObjectPtr<AActor> Actor;
 double Cost;
};
static void Finish(FFirefly& Charm,AField& F)
{
 const bool Fox=Charm.Kit.Hero==Crew::Rill;
 const auto Origin=Fox?Charm.Fox+FVector(0,0,65):F.Eye->GetComponentLocation();
 const auto Look=F.GetControlRotation().Vector();
 const double Range=Fox?Charm.Kit.Radius:Charm.Kit.Range;
 const float Power=Fox?Charm.Kit.FoxDamage(Charm.Level,Charm.Diverted):Charm.Kit.PealDamage(Charm.Level,Charm.Notes());
 const double Cone=FMath::Cos(FMath::DegreesToRadians(Charm.Kit.Radius));
 TArray<FPick,TInlineAllocator<24>> Targets;
 for(const auto& B:F.Bots)
 {
  if(B.HP<=0||!IsValid(B.Actor))continue;
  const auto Center=Wildhunt::Body(B),V=Center-Origin;
  const double Along=Look|V.GetSafeNormal();
  if(V.SizeSquared()>Range*Range||(!Fox&&Along<Cone)||!Clear(F,Origin,Center))continue;
  Targets.Add(FPick{B.Actor,V.Size()+(Fox?0.:(1.-Along)*23000.)});
 }
 Targets.Sort([](const FPick& A,const FPick& B){return A.Cost<B.Cost;});
 // Damage can swap-remove enemies. Only ever strike a previously selected actor.
 for(const auto& Pick:Targets)
 {
  if(Charm.Hits>=Charm.Kit.Targets||F.Clear||F.Dead||F.HP<=0)break;
  if(!Pick.Actor.IsValid())continue;
  const int I=F.Bots.IndexOfByPredicate([&](const FHostile& B){return B.Actor==Pick.Actor.Get()&&B.HP>0;});
  if(I==INDEX_NONE)continue;
  const FVector End=Wildhunt::Body(F.Bots[I]);
  if(!Clear(F,Origin,End))continue;
  F.TraceLight(Fox?Origin:F.Eye->GetComponentTransform().TransformPosition(FVector(76,-22,-10)),End,Fox?0:3,3,.19f);
  ++Charm.Hits;
  F.Damage(I,Power);
 }
}
}

bool FFirefly::CanPlace(AField& F)
{
 if(Running)return false;
 if(F.P->Hero==Crew::Orris)return true;
 if(F.P->Hero!=Crew::Rill)return false;
 FVector At=F.Nav.OnFloor(F.GetActorLocation());
 const auto Heading=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
 if(F.GetCharacterMovement()->IsMovingOnGround()&&F.Nav.Walkable(At)&&
    FMath::Abs(At.Z+F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-F.GetActorLocation().Z)<38.&&
    FireflyRules::Move(F.Nav,At,Heading,300.,FireflyCast::Sweep(F,Heading))>=299.)return true;
 F.Toast=TEXT("Foxfire needs a clear path ahead on solid ground");
 F.ToastTime=1.25f;return false;
}
void FFirefly::Reset(AField& F)
{
 if(Rig)FireflyView::Release(Rig);
 if(Running&&F.ActiveCrew.Hero==Kit.Hero)F.PowerTime=0;
 *this=FFirefly{};
}
void FFirefly::Begin(AField& F)
{
 Reset(F);
 Kit=F.ActiveCrew;Level=F.P->Level;
 Running=true;
 const bool IsFox=Kit.Hero==Crew::Rill;
 if(IsFox)
 {
  Facing=F.GetControlRotation().Yaw;
  Forward=FRotator(0,Facing,0).Vector();
  Fox=F.Nav.OnFloor(F.GetActorLocation());
  Stride=float(FireflyRules::Move(F.Nav,Fox,Forward,96.,FireflyCast::Sweep(F,Forward)));
 }
 else
 {
  Kit.Interval=FireflyRules::Period(F.P->IntervalFor(F.P->Equipped));
  Kit.Duration=Kit.Interval*Kit.Shots+FireflyRules::Grace;
 }
 F.PowerTime=Kit.Duration;
 if(!FireflyView::Bind(F,Rig,Kit.Hero)&&Rig)FireflyView::Release(Rig);
 Pose(F,0);
 FluxSoundAtGain(F.GetWorld(),IsFox?748:754,.67f);
}
void FFirefly::Pose(AField& F,float Speed)
{
 const float Fade=FMath::Clamp(FMath::Min(Elapsed/.14f,(Kit.Duration-Elapsed)/.16f),0.f,1.f);
 if(Kit.Hero==Crew::Rill)
 {
  if(Rig)FireflyView::Fox(*Rig,Fox,Facing,Stride,Speed,Glow,Fade,Elapsed);
  else if(FMath::FloorToInt(Elapsed*7)!=FMath::FloorToInt((Elapsed-F.GetWorld()->GetDeltaSeconds())*7))
   F.Flare(Fox+FVector(0,0,50),FLinearColor(1,.21f,.08f),28,.18f,1,1,true);
 }
 else if(Rig)
 {
  const auto Look=F.GetControlRotation();
  // Project the bell between the status cards and reticle. Adjust both
  // its offset and physical size with lens angle, preserving cover tests.
  const double Lens=FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(.5*F.Eye->FieldOfView,5.,65.)))/
                    FMath::Tan(FMath::DegreesToRadians(47.));
  const auto At=F.Eye->GetComponentLocation()+Look.RotateVector(FVector(90,-29*Lens,-14*Lens));
  const float Phase=Elapsed>=Kit.Interval*Kit.Shots?1.f:FMath::Frac(Elapsed/Kit.Interval);
  FireflyView::Peal(*Rig,At,Look,Phase,Window(),Notes(),Fade,Elapsed,Lens);
 }
}
void FFirefly::Consider(AField& F,FHostile& B)
{
 if(Kit.Hero!=Crew::Rill||!Running||!FireflyRules::Ranged(B.Type))return;
 const auto From=B.At(B.Type==15||B.Type==20?114:128),Spot=Fox+FVector(0,0,54),Here=F.GetActorLocation();
 const auto A=(Here-From).GetSafeNormal2D(),D=(Spot-From).GetSafeNormal2D();
 const bool Ordinary=!B.Boss()&&!B.CrownFight&&!B.Chorus&&!B.OrderWind&&!B.Court.Kind&&!B.Caravan.Kind&&!B.Patrol.Kind&&
   B.Captain<0&&!B.Breach.Heading()&&!B.Variant;
 if(!FireflyRules::Lure(B.Type,Ordinary,Kit.Capacity-Diverted,FVector::Dist2D(From,Here),
     FVector::Dist2D(From,Spot),FVector::Dist2D(Here,Spot),A|D))return;
 if(!FireflyCast::Clear(F,From,Spot))return;
 // Only the new telegraph moves. Already flying bolts, reaction budgets,
 // cancellation, spread, subsequent wall tests and damage remain intact.
 B.Lock=Spot;
 ++Diverted;Glow=1;
 F.Paths.Signal(F,SlipPaths::EGoal::Lure);
 F.TraceLight(From,Spot,0,2,.18f);
 if(DivertSound<=0){FluxWorldSound(F.GetWorld(),750,Spot,.56f,3900);DivertSound=.23f;}
}
void FFirefly::Contact(AField& F,float Launched,bool Crit)
{
 if(!Running||Kit.Hero!=Crew::Orris||!F.P||F.P->Hero!=Crew::Orris||F.Menu||F.Dead||F.Clear||F.HP<=0||
    Launched<Kit.Stamp||Launched>F.Age)return;
 if(Score.Credit(Kit,double(Launched)-Kit.Stamp,Crit))
 {
  Glow=1;
  F.Paths.Signal(F,SlipPaths::EGoal::Note);
  FluxSoundAtGain(F.GetWorld(),756,.66f);
 }
}
bool FFirefly::Recall(AField& F)
{
 if(!Running||Kit.Hero!=Crew::Rill)return false;
 if(Elapsed>=FireflyRules::RecallAt&&F.HP>0&&!F.Menu&&!F.Dead&&!F.Clear)Release(F,true);
 return true;
}
void FFirefly::Release(AField& F,bool Manual)
{
 Running=false;F.PowerTime=0;
 if(Rig)FireflyView::Release(Rig);
 Result=1.5f;
 if(Kit.Hero==Crew::Rill)
 {
  if(Manual)FluxSoundAtGain(F.GetWorld(),751,.45f);
  const auto Center=Fox+FVector(0,0,65);
  const bool Home=Kit.Mode==2;
  FluxWorldSound(F.GetWorld(),Home?753:752,Center,.68f,4300);
  F.Flare(Center,FLinearColor(1.32f,.29f,.12f),126,.33f,2,1.48f,true);
  for(int I=0;I<16;++I)
  {
   const auto Ray=FVector::ForwardVector.RotateAngleAxis(22.5*I,FVector::UpVector);
   const auto A=Center+Ray*34.,B=Center+Ray*(Kit.Radius*.87f);
   if(FireflyCast::Clear(F,Center,B))F.TraceLight(A,B,0,3,.23f);
  }
  if(Home)
  {
   Granted=FireflyRules::Barrier(F.P->MaxHP(),F.Shield,Kit.Shield);
   F.Shield+=Granted;
   Restored=FMath::Min(FMath::Max(0.f,F.Magic.MaxMana-F.Magic.Mana),Kit.Mana*Diverted);
   F.Magic.Mana+=Restored;
   if(FireflyCast::Clear(F,Center,F.GetActorLocation()))F.TraceLight(Center,F.GetActorLocation(),4,3,.29f);
  }
 }
 else FluxSoundAtGain(F.GetWorld(),Notes()?758:759,.67f);
 FireflyCast::Finish(*this,F);
}
void FFirefly::Update(AField& F,float Dt)
{
 if(!F.P||F.Menu||Dt<=0)return;
 if(!Running){Result=FMath::Max(0.f,Result-Dt);return;}
 if(F.P->Hero!=Kit.Hero||F.Clear||F.Dead||F.HP<=0){Reset(F);return;}
 Elapsed+=Dt;DivertSound-=Dt;Glow=FMath::Max(0.f,Glow-Dt*3.5f);
 if(Elapsed+.00001f>=Kit.Duration){Release(F,false);return;}
 float Speed=0;
 if(Kit.Hero==Crew::Rill)
 {
  if(!Stopped)
  {
   const double Want=FMath::Min(double(Kit.Range-Stride),FireflyRules::Speed*Dt);
   const double Gone=FireflyRules::Move(F.Nav,Fox,Forward,Want,FireflyCast::Sweep(F,Forward));
   Stride+=float(Gone);Speed=float(Gone)/Dt;
   if(Gone+.001<Want||Stride+.01f>=Kit.Range)
   {
    Stopped=true;
    FluxWorldSound(F.GetWorld(),749,Fox+FVector(0,0,49),.42f,3750);
   }
  }
 }
 else
 {
  const int Event=Score.Next(Kit,Elapsed);
  if(Event>0)FluxSoundAtGain(F.GetWorld(),755,.42f);
  if(Event<0)FluxSoundAtGain(F.GetWorld(),757,.28f);
 }
 Pose(F,Speed);
}
