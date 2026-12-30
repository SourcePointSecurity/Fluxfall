#include "OpeningRanks.h"
#include "Field.h"
#include "Engine/World.h"

namespace OpeningFormation
{
 static bool Find(AField& F,int32 Slot,FVector& Out)
 {
  const auto& Grid=F.Nav;
  const FVector Here=F.GetActorLocation();
  const float Direction=F.GetControlRotation().Yaw;
  const int32 Sign=((F.Seed^F.P->Wave)&1)?1:-1;
  const int32 Side=(Slot&1)?-Sign:Sign;
  // Project onto navigable ground at distinct bearings. A gunner must
  // not be hidden inside a nearer charger's silhouette.
  // Keep the elevated contact inside the clear strip between the upper
  // objective and control cards even if the player tilts the camera.
  const double Nominal=Slot>=2?17.5:9.;
  const double Range=Slot==0?2020.:Slot==1?2220.:Slot==2?1690.:1830.;
  const auto CanSee=[&](const FVector& Point){
   FCollisionQueryParams Ignore(NAME_None,false,&F);
   return !F.GetWorld()->LineTraceTestByChannel(Here+FVector(0,0,48),Point+FVector(0,0,104),ECC_Visibility,Ignore);
  };
  for(int Offset:{0,-3,3,-6,6,-10,11,-16,18,-23,24}){
   const double Angle=FMath::Clamp(Nominal+Offset,7.,34.);
   for(int Mirror:{1,-1}){
    const FVector Ray=FRotator(0,Direction+Side*Mirror*Angle,0).Vector();
    for(double Radius:{Range,1720.,2130.,2480.,2780.}){
     FVector Point=Here+Ray*Radius;
     Point.Z=0;Point=Grid.OnFloor(Point);
     if(!Grid.Connected(Point)||Highline::Reserved(Grid.Spans,Point))continue;
     if(!Grid.Walkable(Point+FVector(62,0,0))||!Grid.Walkable(Point-FVector(62,0,0))||
        !Grid.Walkable(Point+FVector(0,62,0))||!Grid.Walkable(Point-FVector(0,62,0)))continue;
     const bool Crowded=F.Bots.ContainsByPredicate([&](const FHostile& B){
      const auto Delta=B.Pos-Here;
      return FVector::DistSquared2D(Point,B.Pos)<FMath::Square(F.EnemyMotion.Active?370.:295.)||
       FVector::DotProduct(Delta.GetSafeNormal2D(),Ray)>(F.EnemyMotion.Active?.992:.9945);
     });
     if(Crowded||!CanSee(Point))continue;
     Out=Point;return true;
    }
   }
  }
  return false;
 }
}

void FOpeningRanks::Begin(AField& F)
{
 // A scheduled Warden follows all reinforcement waves. The first
 // reinforcement wave still needs its opening contact formation.
 Active=(!F.HasBoss||(Siege.Total>0&&F.BossPending))&&!F.Practice&&F.P->Wave>=1&&F.P->Wave<=12;
 if(!Active)return;
 F.Left=Regulars(F.P->Wave)-1; // lead contact has already entered
 F.Spawn=.10f;
}

void FOpeningRanks::Add(AField& F)
{
 const int32 Slot=Issued++;
 if(Slot>=4||F.Age>1.6f||F.Left!=Regulars(F.P->Wave)-Slot-1){
  F.AddBot();
  F.Spawn=Interval(F.P->Wave);
  if(F.Left>0)F.Spawn=F.Orders.State.NextArrival(F.Spawn);
  return;
 }
 FVector Point;
 const bool InView=OpeningFormation::Find(F,Slot,Point);
 const bool SwapFlanks=((uint32(F.Seed)+uint32(F.P->Wave))&2u)!=0;
 const int32 Kind=Slot==2?3:Slot==3?0:((Slot==0)!=SwapFlanks?0:1);
 F.AddBot(Kind);
 auto& B=F.Bots.Last();
 if(InView){
  B.Prev=B.Pos=Point;
  B.Turn=(F.GetActorLocation()-Point).Rotation().Yaw;
  B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
  ++Placed;
 }
 // Stagger the first attacks. The shared attack budget and damage curves
 // still apply to all contacts in the formation.
 B.Attack=FMath::Max(B.Attack,1.5f+.24f*Slot);
 F.Spawn=Slot<3?.115f:Interval(F.P->Wave);
}
