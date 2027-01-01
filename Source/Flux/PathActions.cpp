#include "PathActions.h"
#include "OperatorFollow.h"
#include "Field.h"
#include "Hero.h"
#include "FluxWeakspot.h"
#include "FireflyRules.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace PathActionDetail
{
using FTarget=FPathAction::FTarget;
static FVector Body(const FHostile& B){return FluxWeakspot::Center(B,108);}
static bool Live(const FHostile& B)
{
 return B.HP>0&&!B.Cloaked&&IsValid(B.Actor)&&!B.Actor->IsHidden();
}
static bool Clear(AField& F,const FVector& A,const FVector& B)
{
 return Nightglass::Projectile::Reach(F,A,B);
}
static FVector Clip(AField& F,const FVector& From,const FVector& To)
{
 const auto Line=To-From;
 if(Line.IsNearlyZero())return From;
 FHitResult Wall;
 const auto Query=FCollisionQueryParams(NAME_None,false,&F);
 double Length=Line.Size();
 const auto Ray=Line/Length;
 if(F.GetWorld()->LineTraceSingleByChannel(Wall,From,To,ECC_Visibility,Query))
  Length=FMath::Max(0.,double(Wall.Distance)-9.);
 const float Plate=F.Squad.PanelHit(From,Ray,float(Length));
 if(Plate>=0)Length=FMath::Max(0.,Plate-9.);
 return From+Ray*Length;
}
static int Locate(const AField& F,AActor* Actor)
{
 if(!Actor)return INDEX_NONE;
 return F.Bots.IndexOfByPredicate([Actor](const FHostile& B){return Actor==B.Actor&&Live(B);});
}
static int AimAt(AField& F,const FVector& Eye,const FVector& Axis,double Reach,double Dot)
{
 int Best=INDEX_NONE;
 double Cost=2.;
 for(int J=0;J<F.Bots.Num();++J){
  const auto& B=F.Bots[J];
  if(!Live(B))continue;
  const FVector P=Body(B),D=P-Eye;
  const double Facing=Axis|D.GetSafeNormal();
  const double Score=1.-Facing+.022*D.Size()/Reach;
  if(D.SizeSquared()>Reach*Reach||Facing<Dot||Score>=Cost||!Clear(F,Eye,P))continue;
  Cost=Score;Best=J;
 }
 return Best;
}
static bool Accessible(AField& F,const FVector& Eye,const FVector& Aim,const FVector& Flat,double Limit,FVector& Site)
{
 // Follow a ground-facing reticle. Level aim places the effect in front
 // of the player. Retreat to a visible walkable tile at a wall or ledge.
 const double Below=Eye.Z-F.Nav.OnFloor(F.GetActorLocation()).Z;
 const double Range=Aim.Z<-.035?FMath::Clamp(Below*Aim.Size2D()/-Aim.Z,100.,Limit):Limit*.69;
 const auto Tip=Clip(F,Eye,Eye+Flat*Range);
 for(int J=0;J<10;++J){
  const auto Test=FMath::Lerp(Eye,Tip,1.-.1*J);
  if(!F.Nav.Walkable(Test))continue;
  const auto Floor=F.Nav.OnFloor(Test);
  if(FMath::Abs(Floor.Z-F.GetActorLocation().Z)>300.||FVector::DistSquared2D(Eye,Floor)<80.*80.)continue;
  const auto Place=Floor+FVector(0,0,59);
  if(!Clear(F,Eye,Place)||!Clear(F,Place,Floor+FVector(0,0,12)))continue;
  Site=Place;return true;
 }
 return false;
}
static bool Catchable(const FVolley& B)
{
 return B.Life>0&&!B.BossStrike&&!B.Thunder&&!B.StitchProtected;
}
static void Guard(AField& F,float Fraction)
{
 const float Life=F.P->MaxHP();
 F.Shield=FMath::Max(F.Shield,FMath::Min(.25f*Life,F.Shield+Fraction*Life));
}
static void Interrupt(FHostile& B,float Seconds)
{
 if(B.Boss()||B.StitchProtected)return;
 B.Stun=FMath::Max(B.Stun,Seconds);
 B.Wind=B.Dash=B.Readiness=0;
 B.RearTell=false;
}
static void Shift(AField& F,FHostile& B,const FVector& Goal)
{
 // Small grounded displacements only. Moving an enemy never jumps a wall,
 // swaps decks, bypasses an active defense or drags an airborne actor down.
 if(B.Boss()||B.StitchProtected||B.Maneuver.Busy()||B.Breach.Heading()||B.Flying()||
    B.Shell||B.Giant||B.Walker||B.Patrol.Kind||B.Court.Kind||B.Captain>=0||B.PushCD>0||B.Lift>9.f)return;
 const auto Direction=(Goal-B.Pos).GetSafeNormal2D();
 const auto Query=FCollisionQueryParams(NAME_None,false,&F);
 for(int J=0;J<7;++J){
  if(FVector::DistSquared2D(B.Pos,Goal)<110.*110.)break;
  const auto Test=B.Pos+Direction*24.;
  if(!F.Nav.Walkable(Test))break;
  const auto Next=F.Nav.OnFloor(Test);
  if(FMath::Abs(B.Pos.Z-Next.Z)>17.||FVector::DistSquared2D(F.GetActorLocation(),Next)<116.*116.)break;
  const FVector Delta=Next-B.Pos,C=B.At(88);
  if(F.GetWorld()->SweepTestByChannel(C,C+Delta,FQuat::Identity,ECC_Visibility,
        FCollisionShape::MakeCapsule(25*B.Scale,72*B.Scale),Query)||!Clear(F,C,C+Delta))break;
  B.Prev=B.Pos=Next;B.Blocked=0;
 }
 B.PushCD=.54f;
}
static int Hue(int H)
{
 if(OperatorRules::Valid(H))return OperatorRules::At(H).Hue;
 return H==0||H==3||H==5||H==Crew::Juno||H==Crew::Rill||H==Crew::Kest?0:
        H==1||H==6||H==Crew::Briar||H==Crew::Echo||H==Crew::Vale||H==Crew::Suri?4:
        H==2||H==7||H==Crew::Lyra||H==Crew::Orris?3:1;
}
static AetherFX::ECue EmitFor(int H)
{
 using E=AetherFX::ECue;
 static constexpr E Cues[]={E::Crit,E::Bloom,E::Lock,E::Coal,E::Skip,E::Sun,E::Parry,E::Brine,
    E::Vent,E::Thorn,E::Mote,E::Bank,E::Fence,E::Spark,E::Parry,E::Fence,E::Shear,E::Anvil,
    E::Coal,E::Bloom,E::Sun,E::Press,
    E::Shear,E::Anvil,E::Bloom,E::Spark,E::Brine,E::Vent,E::Lock,E::Crit,E::Brine,E::Press,E::Spark,E::Shear,E::Parry,E::Mote,E::Lock,E::Coal,E::Bank,E::Thorn,E::Sun,E::Vent,E::Brine,E::Anvil,E::Brine,E::Skip,E::Sun,E::Bloom,
    E::Sun,E::Anvil,E::Bloom,E::Shear,E::Brine,E::Mote,E::Parry,E::Press,E::Spark,E::Bloom,E::Fence,E::Brine};
 static_assert(UE_ARRAY_COUNT(Cues)==SlipPaths::Heroes);
 return Cues[H];
}
static bool Detail(const AField& F)
{
 return F.Tune[6]>.5f&&F.OutputCab.Applied.Flash>25&&!F.OutputCab.Applied.Compact;
}
static void Link(AField& F,const FVector& A,const FVector& B,int H,float Wide=2.6f)
{
 // Keep the projectile query independent of the near-camera trim.
 if(H>=Crew::Aris){F.OperatorArt.Trace(F,A,B,H,Wide,.14f);return;}
 if((A-B).SizeSquared()>5)F.TraceLight(A,B,Hue(H),Detail(F)?Wide:1.24f,Detail(F)?.14f:.10f);
}
static void Wave(AField& F,const FVector& P,int H,float Size)
{
 if(Detail(F)){
  F.Motes.Emit(F,EmitFor(H),P);
  if(H>=Crew::Aris)Size=FMath::Min(Size,float(FVector::Dist(P,F.Eye->GetComponentLocation())*.081));
  F.Flare(P,Crew::Color(H)*(H>=Crew::Aris?1.3f:2.5f),Size,.18f,1,1.55f);
 }
}
}

bool FPathAction::Build(AField& F,int H,const FVector& Site,bool HadShell,bool NetCaught,FString& Why)
{
 using namespace PathActionDetail;
 if(!F.P||!Crew::Valid(H)||!F.Eye||!F.GetWorld())return false;
 Hero=H;
 From=F.GetActorLocation();
 At=From;
 const auto Eye=F.Eye->GetComponentLocation(),Aim=F.GetControlRotation().Vector();
 Heading=Aim.GetSafeNormal2D();
 if(Heading.IsNearlyZero())Heading=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
 Across=FVector::UpVector^Heading;
 Power=56.f+F.P->Level*2.6f;
 if(OperatorRules::Valid(H)){
  const int Target=AimAt(F,Eye,Aim,2400.,.84);
  if(Target==INDEX_NONE){Why=TEXT("Aim at a visible foe within 24 m");return false;}
  Main=F.Bots[Target].Actor;At=Body(F.Bots[Target]);return true;
 }
 const bool Aimed=H==0||H==2||H==5||H==Crew::Lyra||H==Crew::Beryl||H==Crew::Ferris||H==Crew::Suri;
 if(Aimed){
  const double Reach=H==0?2800.:H==Crew::Ferris?1800.:H==Crew::Lyra?3000.:H>=Crew::Beryl?2600.:2200.;
  const int K=AimAt(F,Eye,Aim,Reach,H==0?.957:.86);
  if(K==INDEX_NONE){Why=TEXT("Aim at a visible foe");return false;}
  Main=F.Bots[K].Actor;At=Body(F.Bots[K]);
  if(H==0)Charged=F.Aim>=.65f;
  if(H==Crew::Beryl)Charged=F.Constellation.Kit.Hero==Crew::Beryl&&F.Constellation.Charges>0;
 }
 if(H==1||H==3||H==Crew::Rill){
  if(!Accessible(F,Eye,Aim,Heading,H==1?920.:1500.,At)){Why=TEXT("Aim at open ground");return false;}
  if(H==3){
   Low=Clip(F,At,At-Across*460.);
   High=Clip(F,At,At+Across*460.);
   if((High-Low).Size()<170.){Why=TEXT("Find a wider crossing");return false;}
  }
 }
 if(H==7||H==Crew::Briar||H==Crew::Vale||H==Crew::Cairn){
  if(H==Crew::Cairn&&!HadShell){
   if(!Accessible(F,Eye,Aim,Heading,1400.,At)){Why=TEXT("Aim at open ground");return false;}
   return true;
  }
  if(!Clear(F,Eye,Site)){Why=TEXT("Get a clear view of the site");return false;}
  At=Site;
  if(H==Crew::Vale){
   Low=Clip(F,At,At-Across*510.);
   High=Clip(F,At,At+Across*510.);
  }
 }
 if(H==6){
  // Reserve the nearest incoming projectile without consuming it. The
  // second press is only spent after the window accepts this plan.
  double Best=1000.;int Index=INDEX_NONE;
  for(int J=0;J<F.Bolts.Num();++J){
   const auto& Bolt=F.Bolts[J];
   if(!Catchable(Bolt)||((From-Bolt.Pos)|Bolt.Velocity)<=0)continue;
   const double D=(Bolt.Pos-From).Size();
   if(D<Best&&Clear(F,From,Bolt.Pos)){Index=J;Best=D;}
  }
  if(Index<0&&NetCaught){
   const int Victim=AimAt(F,Eye,Aim,2900.,.79);
   if(Victim<0){Why=TEXT("Aim the stored shot");return false;}
   Main=F.Bots[Victim].Actor;At=Body(F.Bots[Victim]);Low=From;Remaining=-1;
   return true;
  }
  if(Index<0){Why=TEXT("Need a bolt within 10 m");return false;}
  const auto& Bolt=F.Bolts[Index];
  Low=Bolt.Pos;
  Heading=-Bolt.Velocity.GetSafeNormal();
  const int K=AimAt(F,Low,Heading,2900.,.72);
  if(K==INDEX_NONE){Why=TEXT("Need a clear return lane");return false;}
  Main=F.Bots[K].Actor;At=Body(F.Bots[K]);
  Remaining=Index;
 }
 if(H==Crew::Juno){
  At=Clip(F,From,From+Aim*1700.);
  if((At-From).SizeSquared()<150.*150.){Why=TEXT("Aim down an open lane");return false;}
 }
 if(H==Crew::Tern){
  if(!F.GetCharacterMovement()||F.GetCharacterMovement()->IsSwimming()||
     !Clear(F,From,From+FVector(0,0,98))){Why=TEXT("Find room overhead");return false;}
 }
 return true;
}


bool FPathAction::Affect(AField& F,AActor* Target,float Scale,bool Returning)
{
 using namespace PathActionDetail;
 const int K=Locate(F,Target);
 auto& List=Returning?Returned:Seen;
 if(K<0||List.Contains(FTarget(Target)))return false;
 auto& B=F.Bots[K];
 // Boss stage transitions are atomic. The returning edge can hit a
 // different boss, but never the same boss twice in one action.
 if(Returning&&B.Boss()&&Seen.Contains(FTarget(Target)))return false;
 List.Add(FTarget(Target));
 ++Hits;
 const auto Position=Body(B);
 if(Hero==2||Hero==Crew::Lyra){
  B.Marked=FMath::Max(B.Marked,3.f);
  if(Hero==2)Interrupt(B,1.2f);
 }
 if(Hero==3&&!B.Boss()){
  const float Heat=10.f+.48f*F.P->Level;
  if(B.Burn<=0||Heat>B.HeatDamage){B.Burn=2.1f;B.HeatDamage=Heat;B.HeatSource=INDEX_NONE;}
 }
 if(Hero==7||Hero==Crew::Ferris||Hero==Crew::Kest){
  Shift(F,B,Hero==Crew::Kest?B.Pos+Heading*310.:At);
  Interrupt(B,.65f);
 }
 if(Hero==Crew::Cairn||Hero==Crew::Rill)Interrupt(B,.8f);
 if(OperatorRules::Valid(Hero))OperatorImpact(F,B);
 if(Hits<=3)Wave(F,Position,Hero,49.f);
 if(Scale>0)F.Damage(K,OperatorRules::Valid(Hero)&&B.Boss()?FMath::Min(B.Max*.018f,Power*Scale):Power*Scale);
 return true;
}

void FPathAction::Ring(AField& F,double Inner,double Outer,int Cap,float Factor)
{
 using namespace PathActionDetail;
 if(Seen.Num()>=Cap)return;
 FList Queue;
 for(const auto& B:F.Bots){
  if(!Live(B)||Seen.Contains(FTarget(B.Actor)))continue;
  const auto P=Body(B);
  const double D=FVector::DistSquared(At,P);
  if(D>Outer*Outer||D<Inner*Inner||!Clear(F,At,P))continue;
  Queue.Add(FTarget(B.Actor));
  if(Queue.Num()+Seen.Num()>=Cap)break;
 }
 for(const auto& Key:Queue){
  const int K=Locate(F,Key.Get());
  if(K<0)continue;
  if(Hero==Crew::Ferris)Link(F,Body(F.Bots[K]),At,Hero,3.5f);
  Affect(F,Key.Get(),Factor);
 }
}

void FPathAction::Sweep(AField& F,const FVector& Begin,const FVector& End,double Radius,int Cap,float Factor,bool Returning)
{
 using namespace PathActionDetail;
 auto& List=Returning?Returned:Seen;
 if(List.Num()>=Cap)return;
 FList Queue;
 const auto Tip=Clip(F,Begin,End);
 for(const auto& B:F.Bots){
  if(!Live(B)||List.Contains(FTarget(B.Actor))||
       (Returning&&B.Boss()&&Seen.Contains(FTarget(B.Actor))))continue;
  const auto P=Body(B);
  const FVector Near=FMath::ClosestPointOnSegment(P,Begin,Tip);
  if(FVector::DistSquared(P,Near)>Radius*Radius||!Clear(F,Near,P))continue;
  Queue.Add(FTarget(B.Actor));
  if(Queue.Num()+List.Num()>=Cap)break;
 }
 for(const auto& Key:Queue)Affect(F,Key.Get(),Factor,Returning);
}

void FPathAction::Branch(AField& F)
{
 using namespace PathActionDetail;
 const int Cap=Hero==2?2:3;
 const float Factor=Hero==2?.65f:Hero==Crew::Suri||OperatorRules::Valid(Hero)?.87f:.44f;
 FTarget Next=Main;
 auto StartPoint=From;
 for(int J=0;J<Cap;++J){
  const int K=Locate(F,Next.Get());
  if(K<0)break;
  const auto Site=Body(F.Bots[K]);
  Link(F,StartPoint,Site,Hero,4.2f-J);
  if(!Affect(F,Next.Get(),Factor))break;
  if(J==Cap-1)break;
  StartPoint=Site;Next.Reset();
  double Cost=MAX_dbl;
  for(const auto& B:F.Bots){
   if(!Live(B)||Seen.Contains(FTarget(B.Actor)))continue;
   const auto P=Body(B);
   const double D=FVector::DistSquared(Site,P);
   const double Score=D-(Hero==Crew::Suri&&B.Marked>0?650.*650.:0.);
   if(D>650.*650.||Score>=Cost||!Clear(F,Site,P))continue;
   Cost=Score;Next=B.Actor;
  }
 }
}

void FPathAction::Screen(AField& F)
{
 using namespace PathActionDetail;
 if(Remaining<=0)return;
 if(Hero==Crew::Briar){
  Low=F.GetActorLocation();
  High=At;
  if(!Clear(F,Low,High))return;
 }
 for(int J=F.Bolts.Num()-1;J>=0&&Remaining>0;--J){
  const auto& Bolt=F.Bolts[J];
  if(!Catchable(Bolt))continue;
  const FVector P=Bolt.Pos;
  const FVector Source=Hero==Crew::Echo||Hero==Crew::Kora?At:FMath::ClosestPointOnSegment(P,Low,High);
  const auto Diff=P-Source;
  const double Radius=Hero==Crew::Kora?1000.:Hero==Crew::Echo?380.:177.;
  if(Diff.SizeSquared()>Radius*Radius||!Clear(F,Source,P))continue;
  if(Hero==Crew::Kora&&(Heading|Diff.GetSafeNormal())<.45)continue;
  Link(F,P,Source,Hero);
  if(Blocks<2)Wave(F,P,Hero,51.f);
  if(Hero==Crew::Echo||Hero==Crew::Kora)Guard(F,.025f);
  F.Recycle(Bolt.Orb);
  F.Bolts.RemoveAtSwap(J);
  --Remaining;++Blocks;
 }
}

void FPathAction::Distract(AField& F,FHostile& B)
{
 using namespace PathActionDetail;
 if(!F.P||(Hero!=4&&Hero!=Crew::Rill)||Remaining<=0||!Playing(F.P->Hero,F.Age)||!FireflyRules::Ranged(B.Type))return;
 const bool Eligible=!B.Boss()&&!B.Maneuver.Custom()&&!B.Shell&&!B.Giant&&!B.CrownFight&&!B.Chorus&&
  !B.OrderWind&&!B.Court.Kind&&!B.Caravan.Kind&&!B.Patrol.Kind&&B.Captain<0&&!B.Breach.Heading()&&!B.Variant;
 const auto Source=B.At(B.Type==15||B.Type==20?114:128),Here=F.GetActorLocation();
 const auto Aim=(Here-Source).GetSafeNormal2D(),FalseAim=(At-Source).GetSafeNormal2D();
 if(!FireflyRules::Lure(B.Type,Eligible,Remaining,FVector::Dist2D(Source,Here),
    FVector::Dist2D(Source,At),FVector::Dist2D(Here,At),Aim|FalseAim)||!Clear(F,Source,At))return;
 // Retarget only the initial tell. Never bend a bolt already in flight.
 B.Lock=At;
 --Remaining;++Blocks;
 Link(F,Source,At,Hero);
 Wave(F,At,Hero,52.f);
}

float FPathAction::Exposure(const AField& F,const FHostile& B,int Operator)const
{
 if((Hero!=2&&Hero!=Crew::Lyra)||!F.P||F.P->Hero!=Operator||!Playing(Operator,F.Age)||!B.Actor)return 1.f;
 return Seen.Contains(FTarget(B.Actor))?(Hero==2?1.18f:1.22f):1.f;
}

#include "OperatorPathPulse.inl"

void FPathAction::Start(AField& F)
{
 using namespace PathActionDetail;
 Started=F.Age;Duration=.26f;
 const bool Cup=Hero==1||Hero==4||Hero==Crew::Beryl||Hero==Crew::Orris||Hero==Crew::Echo;
 F.Hands.Cue(Cup?FFluxHandRig::Cup:Main.IsValid()?FFluxHandRig::Point:FFluxHandRig::CastOpen,Spellhand::Operator);
 F.Cast=FMath::Max(.23f,F.Cast);
 const auto Hand=F.Eye->GetComponentLocation()+Heading*57.+Across*13.-FVector(0,0,16);
 if(OperatorRules::Valid(Hero)){OperatorStroke(F,Hand);return;}
 switch(Hero){
  case 0:{
   // The three tracer paths share one result, even at phase thresholds.
   for(int J=-1;J<=1;++J)Link(F,Hand+Across*(14.*J)+FVector(0,0,J?3.:-11.),At,Hero,Charged?4.f:2.25f);
   Affect(F,Main.Get(),Charged?2.25f:1.83f);
   break;
  }
  case 1:Duration=3.f;Link(F,Hand,At,Hero);break;
  case 2:case Crew::Lyra:case Crew::Suri:
   Duration=Hero==Crew::Suri?.3f:3.f;Branch(F);break;
  case 3:Duration=3.f;Link(F,Hand,At,Hero);Wave(F,At,Hero,80.f);break;
  case 4:Duration=4.f;Remaining=2;Wave(F,At,Hero,72.f);break;
  case 5:{
   Link(F,Hand,At,Hero);
   Affect(F,Main.Get(),1.23f);
   for(int Side:{-1,1}){
    const auto D=Heading.RotateAngleAxis(45.*Side,FVector::UpVector)*660.;
    const auto A=Clip(F,At,At-D),B=Clip(F,At,At+D);
    Link(F,A,B,Hero,4.f);
    Sweep(F,A,B,143.,5,.82f);
   }
   break;
  }
  case 6:{
   if(F.Bolts.IsValidIndex(Remaining)){
    F.Recycle(F.Bolts[Remaining].Orb);F.Bolts.RemoveAtSwap(Remaining);++Blocks;
   }
   Wave(F,Low,Hero,88.f);Link(F,Low,At,Hero,4.1f);
   Affect(F,Main.Get(),Blocks?1.80f:1.32f);Remaining=0;
   break;
  }
  case 7:Duration=.52f;Link(F,From,At,Hero);break;
  case Crew::Tern:
   Duration=1.6f;F.LaunchCharacter(Heading*620.+FVector(0,0,350),true,true);
   Wave(F,From-FVector(0,0,67),Hero,102.f);break;
  case Crew::Briar:Duration=3.f;Remaining=5;break;
  case Crew::Beryl:
   if(Charged&&F.Constellation.Charges>0)--F.Constellation.Charges;
   Link(F,Hand,At,Hero,Charged?5.f:2.8f);Affect(F,Main.Get(),Charged?2.25f:1.23f);
   break;
  case Crew::Echo:Duration=3.f;Remaining=4;Wave(F,At,Hero,90.f);break;
  case Crew::Ferris:
   Link(F,Hand,At,Hero);Affect(F,Main.Get(),.86f);Ring(F,0,618.,4,.71f);
   break;
  case Crew::Kora:Duration=.68f;Remaining=5;break;
  case Crew::Vale:Duration=3.f;Remaining=6;Wave(F,At,Hero,87.f);break;
  case Crew::Juno:Duration=.84f;break;
  case Crew::Cairn:Duration=.86f;Wave(F,At,Hero,122.f);break;
  case Crew::Rill:
   Duration=4.f;Remaining=2;Link(F,Hand,At,Hero);
   Wave(F,At,Hero,94.f);Ring(F,0,375.,4,.72f);break;
  case Crew::Orris:{
   Pulses=FMath::Clamp(F.Firefly.Notes(),0,5);
   Guard(F,.04f+.03f*Pulses);
   F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+8.f+4.f*Pulses);
   Wave(F,At,Hero,116.f);
   break;
  }
  case Crew::Kest:{
   if(auto* Move=F.GetCharacterMovement()){Move->Velocity.X=0;Move->Velocity.Y=0;}
   FList Ahead;
   for(const auto& B:F.Bots){
    if(!Live(B))continue;
    const auto P=Body(B),D=P-From;
    if(D.SizeSquared()<=1200.*1200.&&(Heading|D.GetSafeNormal())>=.71&&Clear(F,From,P)){
     Ahead.Add(FTarget(B.Actor));if(Ahead.Num()==5)break;
    }
   }
   for(const auto& Key:Ahead)Affect(F,Key.Get(),.89f);
   for(int J=-2;J<=2;++J)Link(F,Hand,Clip(F,Hand,Hand+Heading.RotateAngleAxis(21.*J,FVector::UpVector)*1200.),Hero);
   break;
  }
  default:return;
 }
 Step(F);
}

void FPathAction::Step(AField& F)
{
 using namespace PathActionDetail;
 if(Duration<=0)return;
 if(!F.P||F.P->Hero!=Hero||F.Age<Started||F.Dead||F.Clear||F.HP<=0||F.Proof.Active){
  Duration=0;
  return;
 }
 if(F.Menu)return;
 const float T=FMath::Clamp(F.Age-Started,0.f,Duration);
 const float Now=T/Duration,Prior=Last/Duration;
 switch(Hero){
  case 1:{
   while(Pulses<4&&T>=Pulses){
    if(FVector::DistSquared2D(F.GetActorLocation(),At)<=400.*400.&&
       FMath::Abs(F.GetActorLocation().Z-At.Z)<265.&&Clear(F,At,F.GetActorLocation())){
     F.HP=FMath::Min(F.P->MaxHP(),F.HP+.04f*F.P->MaxHP());
     Wave(F,At,Hero,92.f);
    }
    ++Pulses;
   }
   break;
  }
  case 3:if(Last==0||T>Last)Sweep(F,Low,High,145.,6,.95f);break;
  case 7:{
   if(!Clear(F,From,At))break;
   const auto A=FMath::Lerp(From,At,Prior),B=FMath::Lerp(From,At,Now);
   Sweep(F,A,B,245.,4,1.02f);break;
  }
  case Crew::Tern:
   if(auto* Move=F.GetCharacterMovement();Move&&Move->IsFalling())
    Move->Velocity.Z=FMath::Max(Move->Velocity.Z,-140.);
   break;
  case Crew::Briar:case Crew::Echo:case Crew::Kora:case Crew::Vale:
   Screen(F);
   if(Remaining<=0&&T>0){Duration=0;return;}
   break;
  case Crew::Juno:{
   // Integrate both pieces when a slow frame straddles the turn.
   if(Prior<.5f)Sweep(F,FMath::Lerp(From,At,2*Prior),FMath::Lerp(From,At,FMath::Min(1.f,2*Now)),127.,4,.77f);
   if(Now>=.5f){
    if(!StartedReturn){Wave(F,At,Hero,86.f);StartedReturn=true;}
    Sweep(F,FMath::Lerp(At,From,FMath::Max(0.f,2*Prior-1)),FMath::Lerp(At,From,2*Now-1),127.,4,.72f,true);
   }
   break;
  }
  case Crew::Cairn:Ring(F,FMath::Max(0.,Prior*716.-126.),Now*716.+59.,6,1.06f);break;
  default:break;
 }
 if(T>=NextFX){
  Draw(F,T);
  NextFX=T+(Detail(F)?.092f:.125f);
 }
 Last=T;
 if(T>=Duration)Duration=0;
}

void FPathAction::Draw(AField& F,float T)
{
 using namespace PathActionDetail;
 const bool Full=Detail(F);
 const double Spin=Full?T*72.:0.;
 const auto Up=FVector::UpVector;
 auto Circle=[&](const FVector& Center,double Radius,int Count,double Turn){
  for(int J=0;J<Count;++J){
   const auto A=Center+Heading.RotateAngleAxis(Turn+360.*J/Count,Up)*Radius;
   const auto B=Center+Heading.RotateAngleAxis(Turn+(360.*J+300.)/Count,Up)*Radius;
   if(Clear(F,Center,A)&&Clear(F,Center,B))Link(F,A,B,Hero);
  }
 };
 switch(Hero){
  case 1:{
   const auto Base=At-Up*45.;
   Circle(Base,400.,Full?12:8,Spin*.17);
   if(Full){
    const double Lift=16.+24.*FMath::Frac(T);
    Link(F,At+Up*Lift,At+Up*(Lift+54.),Hero,4.2f);
    Link(F,At+Up*(Lift+27.)-Across*26.,At+Up*(Lift+27.)+Across*26.,Hero,4.2f);
   }
   break;
  }
  case 2:case Crew::Lyra:{
   for(const auto& Key:Seen){
    const int K=Locate(F,Key.Get());
    if(K<0)continue;
    const auto& B=F.Bots[K];
    const auto P=Body(B);
    if(!Clear(F,F.Eye->GetComponentLocation(),P))continue;
    const auto Side=Across.RotateAngleAxis(Spin,Up);
    for(int J:{-1,1}){
     const auto Shoulder=P+Side*(42.*B.Scale*J)+Up*(32.*B.Scale);
     Link(F,Shoulder,Shoulder-Side*(15.*J)+Up*15.,Hero);
    }
   }
   break;
  }
  case 3:case Crew::Vale:case Crew::Briar:{
   if((Hero!=3&&Remaining<=0)||!Clear(F,Low,High))break;
   const auto A=Hero==3?Low-Up*34.:Low,B=Hero==3?High-Up*34.:High;
   Link(F,A,B,Hero,3.f);
   const auto Drift=Hero==3?Up*77.:Hero==Crew::Vale?Up*88.:Across*31.;
   for(int K=0;K<5;++K){
    const auto P=FMath::Lerp(A,B,(K+.5)/5.);
    const auto D=Drift*(Full?.78+.22*FMath::Sin(14.*T+K*2.71):1.);
    Link(F,P,Clip(F,P,P+D),Hero);
    if(Hero==Crew::Vale)Link(F,P,Clip(F,P,P-D),Hero);
   }
   break;
  }
  case 4:case Crew::Rill:{
   if(!Remaining)break;
   // A split profile with a bright head and drifting twin feet. Nyx
   // leaves a tall silhouette. Foxglow's shorter lure has pointed ears.
   const double Tall=Hero==4?1.:.65;
   const auto Head=At+Up*(56.*Tall),Base=At-Up*(65.*Tall);
   Link(F,At,Head,Hero,4.f);
   for(int J:{-1,1}){
    const auto Side=Across*(24.*J);
    Link(F,At+Up*(28.*Tall),At+Side,Hero);
    Link(F,At+Side,Base+Side*1.4,Hero);
    Link(F,Head,Head+Side*.63+Up*(Hero==4?-17.:18.),Hero,3.f);
   }
   if(Full)Circle(Base,65.,6,-Spin);
   break;
  }
  case 7:{
   const auto Center=FMath::Lerp(From,At,T/Duration);
   for(int J:{-1,1})Link(F,Center,Clip(F,Center,Center+Across*(235.*J)),Hero);
   break;
  }
  case Crew::Tern:{
   const auto P=F.GetActorLocation()-Up*49.;
   for(int J:{-1,1}){
    const auto Edge=P+Across*(49.*J);
    Link(F,Edge,Clip(F,Edge,Edge-Heading*131.-Up*22.),Hero);
   }
   break;
  }
  case Crew::Echo:if(Remaining)Circle(At-Up*69.,380.,Full?12:8,Spin*.15);break;
  case Crew::Kora:
   if(Remaining)for(int J=-3;J<=3;++J){
    const auto D=Heading.RotateAngleAxis(20.*J,Up);
    Link(F,At+D*75.,Clip(F,At,At+D*520.),Hero);
   }
   break;
  case Crew::Juno:{
   const auto Disc=FMath::Lerp(From,At,1.f-FMath::Abs(2*T/Duration-1.f));
   Circle(Disc,67.,6,Spin*7.);
   if(Full)Link(F,Disc-Across*52.,Disc+Across*52.,Hero,4.f);
   break;
  }
  case Crew::Cairn:Circle(At,716.*T/Duration,Full?15:9,Spin);break;
  case Crew::Orris:Circle(At-Up*48.,132.+T*300.,6+Pulses,Spin);break;
  default:break;
 }
}

