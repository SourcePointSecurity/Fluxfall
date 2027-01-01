#include "ArmatureReply.h"
#include "ArmatureMotion.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Wildhunt.h"

namespace Armature
{
 namespace Travel
 {
  bool Large(const FHostile& B)
  {
   return B.Boss()||B.Giant||B.Pursuit.Kind||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind;
  }
  bool Alive(const AField& F,const FHostile& B)
  {
   return B.HP>0.f&&B.Max>0.f&&IsValid(B.Actor)&&B.Pos.Z> -1400.&&!B.Cloaked&&!B.Moon.Active&&
    !(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave);
  }
  // Every link stops at the first blocker, including a squad barrier that
  // has no collision body. Damage uses the reached section, never the goal.
  bool Sweep(AField& F,const FVector& Start,FVector& End,float Width,const AActor* Ignore)
  {
   const FVector Delta=End-Start;
   const double Distance=Delta.Size();
   if(Distance<.001)return false;
   const auto N=Delta/Distance;
   FCollisionQueryParams Query(NAME_None,false,&F);
   if(Ignore)Query.AddIgnoredActor(Ignore);
   FHitResult Hit;
   const bool Wall=F.GetWorld()->SweepSingleByChannel(Hit,Start,End,FQuat::Identity,ECC_Visibility,
                    FCollisionShape::MakeSphere(Width),Query);
   double Limit=Wall?FMath::Max(0.,double(Hit.Distance)-.4):Distance;
   const float Panel=F.Squad.PanelHit(Start,N,float(Distance));
   if(Panel>=0.f)Limit=FMath::Min(Limit,FMath::Max(0.,double(Panel)-Width));
   if(Wall||Panel>=0.f){End=Start+N*Limit;return true;}
   return false;
  }
 }
 bool TapCover(AField& F,int Item,FVector Origin,FVector Aim,bool Heavy)
 {
  if(!EdgeLaw::Armature(Item)||F.Dead||!F.Ready||F.Menu||F.HP<=0||F.Clear||F.Wait>0.f)return false;
  const auto& D=Layout(Item);
  // Only the physical head can touch a wall. The longer combat cone and
  // extended technique ranges cannot trigger surface rebound at a distance.
  const double Span=D.Tip*D.Scale+Profile(Item).Drive+36.;
  const int Kind=EdgeLaw::Family(Item);
  FHitResult Hit;
  const bool Wall=F.GetWorld()->SweepSingleByChannel(Hit,Origin,Origin+Aim*Span,FQuat::Identity,ECC_Visibility,
                   FCollisionShape::MakeSphere(SweepWidth(Kind)),FCollisionQueryParams(NAME_None,false,&F));
  if(!Wall||Hit.bStartPenetrating)return false;
  const auto Here=Hit.ImpactPoint+Hit.ImpactNormal*1.5;
  FluxWorldSound(F.GetWorld(),EdgeLaw::Sound(Kind,false)+2+int(Heavy),Here,Heavy?.37f:.23f,1140.f);
  if(F.Tune[6]>.5f&&F.OutputCab.Applied.Flash>25&&Hit.Distance>67.)F.Burst(Here,2,false);
  return true;
 }
 bool FReply::Bound(const AField& F)const
 {
  return Active()&&FFluxEdgeArts::Eligible(F)&&F.Eye&&Owner.Get()==F.P.Get()&&Stage==F.P->Wave&&
   F.P->Edges.Worn()==Attack.Item&&F.P->Edges.ArtChoice(Attack.Family())==Attack.Code&&
   !F.Swarm.Resting(F)&&!F.Trek.Choosing(F);
 }
 bool FReply::Draw(const AField& F)const
 {
  return F.OutputCab.Applied.Flash>25&&F.Tune[6]>.5f&&F.Aim<.55f&&F.Sparks.Num()<242;
 }
 void FReply::Clear()
 {
  Owner.Reset();Primary.Reset();PaidHits.Reset();
  Mode=Stage=-1;Stop=Frame=Frames=0;
  Duration=Age=Damage=0.f;
  Attack={};Path={};Audible=false;
 }
 FVector FReply::Goal(int Index,double T)const
 {
  if(Path.Travel==ETravel::Fall)return Center+FVector(0,0,Height*(1.-T*T));
  const auto A=Lane(Attack.Family(),Index,T,Gravity);
  return Center+Forward*A.X+Right*A.Y+FVector(0,0,A.Z);
 }
 void FReply::Start(AField& F,const EdgeArts::FStroke& Paid,const EdgeLaw::FStats& Stats,
                    const FVector& SourceSpot,const FVector& Axis,TWeakObjectPtr<AActor> Foe)
 {
  if(!Paid.Live()||!Paid.Paid||!Echo(Paid.Mode())||!FFluxEdgeArts::Eligible(F)||SourceSpot.ContainsNaN())return;
  Clear();Owner=F.P.Get();Stage=F.P->Wave;Attack=Paid;Mode=Paid.Mode();Primary=Foe;
  if(!Bound(F)){Clear();return;}
  Center=SourceSpot;
  Forward=Axis.GetSafeNormal2D();
  if(Forward.IsNearlyZero())Forward=F.Eye->GetRightVector().Cross(FVector::UpVector).GetSafeNormal2D();
  if(Forward.IsNearlyZero())Forward=FVector::ForwardVector;
  Right=FVector::UpVector.Cross(Forward);
  Path=Flight(Paid.Family());
  Gravity=FMath::Clamp(FMath::Abs(double(F.GetWorld()->GetGravityZ())),50.,3000.);
  Duration=Path.Duration;
  Damage=Stats.Power*F.P->ClassEdgePower(Paid.Item)*Path.Power*(Paid.Counter()?.91f:1.f);
  if(Path.Travel==ETravel::Fall){
   // Place the mass beneath the actual ceiling. Its flight time follows
   // from the available headroom and the current world's gravity.
   auto Apex=Center+FVector(0.,0.,.5*Gravity*Path.Duration*Path.Duration);
   Travel::Sweep(F,Center,Apex,9.f,Primary.Get());
   Height=FMath::Max(0.,Apex.Z-Center.Z);
   Duration=FMath::Max(.02f,float(FMath::Sqrt(2.*Height/Gravity)));
  }
  Frames=FMath::Max(1,FMath::CeilToInt(72.f*Duration));
  for(int I=0;I<Path.Lanes;++I){
   Point[I]=Goal(I,0.);
   if(Path.Travel==ETravel::Lane)Travel::Sweep(F,Center,Point[I],4.f,Primary.Get());
  }
#if !UE_BUILD_SHIPPING
  ++Casts;
#endif
 }
 void FReply::Hit(AField& F,FVector From,FVector To,double Inside,double Outside)
 {
  if(PaidHits.Num()>=Path.Targets||!Bound(F))return;
  struct FTry {TWeakObjectPtr<AActor> Actor;double Key;};
  TArray<FTry,TInlineAllocator<16>> Pool;
  auto Score=[&](const FHostile& B)->double{
   if(!Travel::Alive(F,B))return -1.;
   if(Path.Travel==ETravel::Mark&&B.Actor!=Primary.Get())return -1.;
   const FVector P=Wildhunt::Body(B);
   const double Radius=FMath::Clamp(double(B.Scale)*18.,9.,48.);
   const double Gap=FMath::PointDistToSegmentSquared(P,From,To);
   if(Gap>FMath::Square(Outside+Radius)||(Inside>Radius&&Gap<FMath::Square(Inside-Radius)))return -1.;
   const auto Eye=F.Eye->GetComponentLocation();
   const auto Near=FMath::ClosestPointOnSegment(P,From,To);
   if(!F.Calling.Visible(F,Eye,P,B.Actor)||!F.Calling.Visible(F,Near,P,B.Actor))return -1.;
   return FVector::DistSquared(From,P);
  };
  for(const auto& B:F.Bots){
   const double Key=Score(B);
   if(Key>=0.&&!PaidHits.Contains(B.Actor))Pool.Add(FTry{B.Actor,Key});
  }
  Pool.StableSort([](const FTry& A,const FTry& B){return A.Key<B.Key;});
  for(const auto& Test:Pool){
   if(!Bound(F)||PaidHits.Num()>=Path.Targets)break;
   const int I=F.Calling.Find(Test.Actor,F);
   if(!F.Bots.IsValidIndex(I))continue;
   const auto& B=F.Bots[I];
   if(Score(B)<0.)continue;
   const auto P=Wildhunt::Body(B);
   const float Before=B.HP;
   const bool Major=Travel::Large(B);
   const float Applied=Power(Damage,B.Max,Major);
   if(Applied<=0.f)continue;
   // Reserve an identity before dispatch. Damage may remove or recycle the
   // actor, open a phase or change levels. Never retain a hostile reference.
   PaidHits.Add(Test.Actor);
   {
    TGuardValue<bool> Strike(F.Blades.Applying,true);
    F.Damage(I,Applied);
   }
   if(!Bound(F))return;
   const int J=F.Calling.Find(Test.Actor,F);
   if(F.Bots.IsValidIndex(J)){
    auto& Survivor=F.Bots[J];
    if(Survivor.HP>=Before)continue;
    const int Kind=Attack.Family();
    if(Kind==EdgeLaw::Harrow)Survivor.SoakedUntil=FMath::Max(Survivor.SoakedUntil,F.Age+2.1f);
    if(Kind==EdgeLaw::Reaper)Survivor.ChilledUntil=FMath::Max(Survivor.ChilledUntil,F.Age+1.9f);
    if(Kind==EdgeLaw::Orrery)Survivor.ArcUntil=FMath::Max(Survivor.ArcUntil,F.Age+1.8f);
    if(!Major&&(Kind==EdgeLaw::Gaff||Kind==EdgeLaw::Shunt))
     Survivor.Stun=FMath::Max(Survivor.Stun,Kind==EdgeLaw::Gaff?.54f:.72f);
    if(Kind==EdgeLaw::Gale)Survivor.ChilledUntil=FMath::Max(Survivor.ChilledUntil,F.Age+1.7f);
    if(Kind==EdgeLaw::Trident)Survivor.SoakedUntil=FMath::Max(Survivor.SoakedUntil,F.Age+1.6f);
    if(Kind==EdgeLaw::Chime)Survivor.ArcUntil=FMath::Max(Survivor.ArcUntil,F.Age+2.f);
    if(!Major&&(Kind==EdgeLaw::Starpick||Kind==EdgeLaw::Vise))
     Survivor.Stun=FMath::Max(Survivor.Stun,Kind==EdgeLaw::Vise?.83f:.66f);
   }
#if !UE_BUILD_SHIPPING
   ++Contacts;
#endif
   if(!Audible){FluxWorldSound(F.GetWorld(),EdgeLaw::Sound(Attack.Family(),false)+2,P,.38f,2150.f);Audible=true;}
   if(Draw(F))F.Burst(P,3,(Attack.Family()&1)==0);
  }
 }
 void FReply::PaintRing(AField& F,FVector Mid,double Radius,int Color)
 {
  if(!Draw(F)||Radius<5.)return;
  constexpr int Segments=12;
  auto V=[&](int N){
   const double Angle=N*6.28318530718/Segments;
   return Mid+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0.);
  };
  for(int N=0;N<Segments;++N){
   const auto A=V(N),B=V(N+1);
   if(F.Calling.Visible(F,Mid,A)&&F.Calling.Visible(F,Mid,B))F.TraceLight(A,B,Color,1.35f,.099f);
  }
 }
 void FReply::Pass(AField& F,int Index,double Before,double Now)
 {
  const int Bit=1<<Index,Color=Attack.Family()%5;
  if(Stop&Bit)return;
  const bool Last=Frame==Frames;
  const bool Show=Draw(F)&&(Last||Frame==1||Frame%4==0);
  const auto Type=Path.Travel;
#if !UE_BUILD_SHIPPING
  ++Passes;
#endif
  if(Type==ETravel::Ring){
   const double Radius=Path.Radius*Now;
   if(Show&&(Last||Frame%8==0))PaintRing(F,Center,Radius,Color);
   Hit(F,Center,Center,Path.Radius*Before,Radius);
   return;
  }
  if(Type==ETravel::Clamp){
   if(Show){
    const double Width=16.+Path.Radius*(1.-Smooth(Now));
    for(double Dir:{-1.,1.}){
     const auto Pivot=Center+Right*(Dir*Width);
     F.TraceLight(Pivot-Forward*73.,Pivot+Forward*73.,Color,3.f,.079f);
     F.TraceLight(Pivot,Pivot+FVector(0.,0.,58.),Color,1.7f,.079f);
    }
   }
   if(Last){PaintRing(F,Center,Path.Radius,Color);Hit(F,Center,Center,0.,Path.Radius);}
   return;
  }
  if(Type==ETravel::Mark){
   const int I=F.Calling.Find(Primary,F);
   if(!F.Bots.IsValidIndex(I)||!Travel::Alive(F,F.Bots[I])){Stop|=Bit;return;}
   const auto& Target=F.Bots[I];
   const auto At=Wildhunt::Body(Target);
   if(!F.Calling.Visible(F,F.Eye->GetComponentLocation(),At,Target.Actor)||
      !F.Calling.Visible(F,Center,At,Target.Actor)||FVector::DistSquared(Center,At)>FMath::Square(double(Path.Radius))){
    Stop|=Bit;return;
   }
   if(Show){
    const auto Pivot=At+FVector(0.,0.,68.+19.*(1.-Now));
    for(double Dir:{-1.,1.})
     F.TraceLight(Pivot,Pivot+Right*(Dir*33.)+FVector(0.,0.,44.),Color,2.5f,.084f);
   }
   if(Last)Hit(F,Center,Center,0.,Path.Radius);
   return;
  }
  if(Type==ETravel::Cross){
   if(!(Index?Last:Frame==1))return;
   // Opposed sections are clipped separately at each side of the mark.
   auto A=Goal(Index,0.),B=Goal(Index,1.);
   Travel::Sweep(F,Center,A,3.f,Primary.Get());
   Travel::Sweep(F,Center,B,3.f,Primary.Get());
   if(Draw(F))F.TraceLight(A,B,Color,3.f,.161f);
   Hit(F,A,B,0.,Path.Radius);
   Stop|=Bit;
   return;
  }
  auto A=Point[Index],B=Goal(Index,Now);
  const bool Mass=Type==ETravel::Arc||Type==ETravel::Fall;
  const bool Wall=Travel::Sweep(F,A,B,Mass?9.f:4.f,Primary.Get());
  Point[Index]=B;
  if(Wall){
   Stop|=Bit;
#if !UE_BUILD_SHIPPING
   ++Blocked;
#endif
  }
  if(Show||((Last||Wall)&&Draw(F))){
   const auto Span=FVector(0.,0.,Mass?14.:8.);
   F.TraceLight(A-Span,B+Span,Color,Mass?4.5f:2.2f,.082f);
   if(Mass)F.TraceLight(B-Right*13.,B+Right*13.,Color,4.5f,.082f);
  }
  if(!Mass){Hit(F,A,B,0.,Path.Radius);return;}
  if(Last||Wall){PaintRing(F,B,Path.Radius,Color);Hit(F,B,B,0.,Path.Radius);}
 }
 void FReply::Tick(AField& F,float Dt)
 {
  if(!Active())return;
  if(!Bound(F)||!(Dt>=0.f&&Dt<=1.f)){Clear();return;}
  if(Dt==0.f)return;
  Age+=Dt;
  if(Age<Path.Delay)return;
  const double T=Armature::Bound(double(Age-Path.Delay)/Duration);
  const int End=FMath::Min(Frames,int(T*Frames+.00005));
  while(Frame<End&&Frame<Frames){
   ++Frame;
   const double Prev=double(Frame-1)/Frames,Now=double(Frame)/Frames;
   for(int I=0;I<Path.Lanes;++I){
    Pass(F,I,Prev,Now);
    if(!Bound(F)){Clear();return;}
   }
   if(Stop==((1<<Path.Lanes)-1)||PaidHits.Num()>=Path.Targets)break;
  }
  if(Frame>=Frames||Stop==((1<<Path.Lanes)-1)||PaidHits.Num()>=Path.Targets){
#if !UE_BUILD_SHIPPING
   ++Resolved;
#endif
   Clear();
  }
 }
 FString FReply::Cue()const
 {
  if(!Active())return {};
  const FString Label=UTF8_TO_TCHAR(Attack.Move().Name);
  return FString::Printf(TEXT("%s    /    %.1f s"),*Label,FMath::Max(0.f,Path.Delay+Duration-Age));
 }
}
