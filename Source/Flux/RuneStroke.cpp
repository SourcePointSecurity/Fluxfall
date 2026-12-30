#include "RuneStroke.h"
#include "Field.h"
#include "Wildhunt.h"
#include "FluxWeakspot.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "AudioFX.h"

namespace RuneArms
{
namespace Lane
{
 static bool Large(const FHostile& B)
 {
  return B.Boss()||B.Giant||B.Pursuit.Kind||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind;
 }
 static bool Visible(AField& F,const FHostile& B)
 {
  return B.HP>0&&B.Max>0&&IsValid(B.Actor)&&B.Pos.Z> -1400&&!B.Cloaked&&!B.Moon.Active&&
   !(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave)&&
   F.Calling.Visible(F,F.Eye->GetComponentLocation(),Wildhunt::Body(B),B.Actor);
 }
 static bool Loose(const FHostile& B)
 {
  return !Large(B)&&!B.Flying()&&!B.Variant&&!B.StitchProtected&&B.Dash<=0&&B.Lift<25.f;
 }
}
bool FStrike::Bound(const AField& F)const
{
 return Active()&&FFluxEdgeArts::Eligible(F)&&F.P.Get()==Owner.Get()&&Stage==F.P->Wave&&Range==F.Proof.Active&&
  F.Eye&&F.P->Edges.Worn()==Move.Item&&F.P->Edges.ArtChoice(Move.Family())==Move.Code&&
  !F.Swarm.Resting(F)&&!F.Trek.Choosing(F);
}
void FStrike::Clear()
{
 if(Mesh.IsValid())Mesh->DestroyComponent();
 Mesh.Reset();Surface.Reset();Owner.Reset();Lines.Reset();
 Stage=Mode=-1;Parried=Missed=Range=false;Time=Visual=Damage=Note=0;Receipt=0;
 Shape={};Move={};
}
void FStrike::Start(AField& F,const EdgeArts::FStroke& Paid,const EdgeLaw::FStats& Stats,
 const FVector& First,const FVector& Axis,const FHitList& Hit)
{
 if(!Paid.Live()||!Paid.Paid||!Valid(Paid.Mode())||Hit.IsEmpty()||!FFluxEdgeArts::Eligible(F))return;
 Clear();Owner=F.P.Get();Stage=F.P->Wave;Range=F.Proof.Active;
 Move=Paid;Mode=Paid.Mode();Shape=Rule(Paid);
 if(!Bound(F)){Clear();return;}
#if !UE_BUILD_SHIPPING
 ++Casts;
#endif
 Point=First;Foot=First-FVector(0,0,96);
 Damage=Stats.Power*F.P->ClassEdgePower(Paid.Item)*Shape.Power;
 if(Mode==Skip){
  // Keep the turning point on this side of terrain and squad barricades.
  const FVector Origin=F.Eye->GetComponentLocation();
  const double Travel=Stats.Reach+Paid.AddReach();
  double End=Travel;
  FCollisionQueryParams Q(NAME_None,false,&F);
  for(const auto& A:Hit)if(A.IsValid())Q.AddIgnoredActor(A.Get());
  FHitResult Stop;
  if(F.GetWorld()->LineTraceSingleByChannel(Stop,Origin,Origin+Axis*Travel,ECC_Visibility,Q))
   End=FMath::Min(End,double(Stop.Distance)-9.);
  const float Panel=F.Squad.PanelHit(Origin,Axis,float(Travel));
  if(Panel>=0.f)End=FMath::Min(End,double(Panel)-9.);
  if(End>75.)Point=Origin+Axis*End;
 }
 for(const auto& Key:Hit){
  const int I=F.Calling.Find(Key,F);
  if(!F.Bots.IsValidIndex(I))continue;
  auto& B=F.Bots[I];
  if(Key==Hit[0])Foot=B.Pos+FVector(0,0,9);
  if(Mode==Lamp&&!Range)B.ChilledUntil=FMath::Max(B.ChilledUntil,F.Age+2.4f);
  if(Mode==Reel&&!Range&&Lane::Loose(B)){
   const float D=RuneArms::Draw(float(FVector::Dist2D(B.Pos,F.GetActorLocation())));
   if(D>0.f)Lines.Add(FHook{Key,D,0.f});
  }
 }
 Draw(F);
}
float FStrike::Intercept(AField& F,float Incoming,bool Boss)
{
 if(!Brace(Mode)||Parried||Time>=Shape.Seconds||!Bound(F)||Range)return Incoming;
 const float Rest=After(Incoming,Shape.Block,Boss);
 if(Rest<Incoming){
  // Resolve any area attack on the next player tick. Incoming damage
  // often originates inside a loop that still owns a hostile reference.
  Parried=true;
#if !UE_BUILD_SHIPPING
  ++Blocks;
#endif
  if(Move.Path(1)){
   auto& Blade=F.Blades;
   if(Blade.Source!=Move.Item||Blade.Boost<=0.f)Blade.BoostPower=Blade.Boost=0.f;
   Blade.Source=Move.Item;Blade.BoostPower=FMath::Max(Blade.BoostPower,.26f);
   Blade.Boost=FMath::Max(Blade.Boost,4.f);
  }
 }
 return Rest;
}
bool FStrike::Near(AField& F)const
{
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Here=F.GetActorLocation();
 return FVector::DistSquared2D(Here,Foot)<=FMath::Square(double(Shape.Radius))&&
  FMath::Abs(Here.Z-Foot.Z)<195.&&F.Calling.Visible(F,Eye,Point);
}
void FStrike::Drag(AField& F,float T)
{
 const auto Here=F.GetActorLocation();
 for(auto& Lineage:Lines){
  if(!Lineage.Target.IsValid())continue;
  const int I=F.Calling.Find(Lineage.Target,F);
  if(!F.Bots.IsValidIndex(I))continue;
  auto& B=F.Bots[I];
  if(!Lane::Loose(B)||!Lane::Visible(F,B)){Lineage.Target.Reset();continue;}
  const auto Axis=(Here-B.Pos).GetSafeNormal2D();
  float Left=FMath::Min(Lineage.Length*Ease(T)-Lineage.Traveled,RuneArms::Draw(float(FVector::Dist2D(B.Pos,Here))));
  // Bound every displacement, including after a hitch. Stop on barriers,
  // sharp height changes, blocked nav cells and other occupied positions.
  while(Left>.001f){
   const float Step=FMath::Min(Left,17.f);
   const auto Next=F.Nav.OnFloor(B.Pos+Axis*Step);
   if(FMath::Abs(Next.Z-B.Pos.Z)>24.||!F.Nav.Walkable(Next)||(F.Nav.Layered()&&!F.Nav.Line(B.Pos,Next))||
      !F.Calling.Visible(F,B.Pos+FVector(0,0,56),Next+FVector(0,0,56),B.Actor)||
      F.Bots.ContainsByPredicate([&](const FHostile& Other){
       return Other.Actor!=B.Actor&&Other.HP>0&&FVector::DistSquared(Next,Other.Pos)<75.*75.&&
        FVector::DistSquared(Next,Other.Pos)<FVector::DistSquared(B.Pos,Other.Pos);
      })){
    Lineage.Target.Reset();break;
   }
#if !UE_BUILD_SHIPPING
   if(Lineage.Traveled==0.f)++Dragged;
#endif
   B.Pos=Next;Lineage.Traveled+=Step;Left-=Step;
  }
 }
}
void FStrike::Pulse(AField& F)
{
 const auto Eye=F.Eye->GetComponentLocation();
 const bool Mobile=Mode==Orbit||Mode==Bell;
 const FVector Pivot=Mobile?F.GetActorLocation():Point;
 const auto Center=Mobile?Eye:Point;
 if(!Mobile&&!F.Calling.Visible(F,Eye,Point))return;
 const int Hue=Mode==Orbit||Mode==Skip?0:Mode==Bell?3:1;
 if(F.OutputCab.Applied.Flash>25&&F.Tune[6]>.5f&&F.Aim<.55f&&Mode==Cloud){
  const FVector A=Point+FVector(0,0,410),B=Point+FVector(57,-40,180);
  F.TraceLight(A,B,1,3.8f,.125f);F.TraceLight(B,Point,1,3.8f,.13f);
  F.TraceLight(B,Point+FVector(87,23,61),1,1.67f,.09f);
 }
 const auto Rank=[&](const FHostile& B){
  const auto At=Wildhunt::Body(B);
  return Mode==Skip?FMath::PointDistToSegmentSquared(At,Point,Eye):FVector::DistSquared(Pivot,At);
 };
 const auto Accept=[&](const FHostile& B){
  return Rank(B)<=FMath::Square(double(Shape.Radius))&&Lane::Visible(F,B)&&
   F.Calling.Visible(F,Center,Wildhunt::Body(B),B.Actor);
 };
 struct FPick {TWeakObjectPtr<AActor> Key;double Score;};
 TArray<FPick,TInlineAllocator<16>> Pool;
 for(const auto& B:F.Bots)if(Accept(B))Pool.Add(FPick{B.Actor,Rank(B)});
 Pool.StableSort([](const FPick& A,const FPick& B){return A.Score<B.Score;});
 int Count=0;
 for(const auto& Entry:Pool){
  if(!Bound(F)||Count>=Shape.Limit)break;
  const int I=F.Calling.Find(Entry.Key,F);
  if(!F.Bots.IsValidIndex(I)||!Accept(F.Bots[I]))continue;
  const auto& B=F.Bots[I];
  const float Before=B.HP,Amount=Force(Damage,B.Max,Lane::Large(B));
  const auto At=Wildhunt::Body(B);
  if(!(Amount>0.f))continue;
#if !UE_BUILD_SHIPPING
  ++Attempts;
#endif
  {
   TGuardValue<bool> Defer(F.Blades.Applying,true);
   F.Damage(I,Amount);
  }
  const int Current=F.Calling.Find(Entry.Key,F);
  if(Current!=INDEX_NONE&&!Range&&F.Bots[Current].HP>=Before)continue;
  if(Current!=INDEX_NONE&&!Range&&(Mode==Cloud||Mode==Keel)){
   auto& Survived=F.Bots[Current];
   Survived.ArcUntil=FMath::Max(Survived.ArcUntil,F.Age+2.3f);
  }
  ++Count;
#if !UE_BUILD_SHIPPING
  ++Contacts;
#endif
  if(F.OutputCab.Applied.Flash>25&&F.Tune[6]>.5f&&F.Aim<.55f){
   F.Burst(At,3,Hue==1);
   if(!Mobile)F.TraceLight(Point,At+FVector(0,0,41),Hue,1.74f,.101f);
  }
 }
}

void FStrike::Tick(AField& F,float Dt)
{
 if(!Active()){
  if(Note>0.f)Note=FMath::Max(0.f,Note-Dt);
  return;
 }
 if(!Bound(F)||!(Dt>=0.f&&Dt<=1.f)){Clear();return;}
 if(Dt==0.f)return;
 Time=FMath::Min(Shape.Seconds,Time+Dt);
 const float T=Time/Shape.Seconds;
 Visual+=Dt;
 if(Mode==Reel)Drag(F,T);
 if(Mode==Lamp&&!Missed&&!Near(F))Missed=true;
 if(Time<Shape.Seconds&&!Parried){
  if(Visual>.032f){Visual=0.f;Draw(F);}
  return;
 }
 const int Kind=Mode;
 const bool Blocked=Parried;
 const bool Succeeded=!Missed;
 const bool Award=Mode==Lamp&&Succeeded;
 if(Award){
  const float HP=F.P->MaxHP();
  if(F.HP<HP)F.HP=FMath::Min(HP,F.HP+.08f*HP);
  F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+15.f);
#if !UE_BUILD_SHIPPING
  ++Relief;
#endif
 }
 if(Shape.Limit>0&&(!Brace(Mode)||Blocked))Pulse(F);
 if(!Active())return;
 if(Blocked||Award)FluxSoundAtGain(F.GetWorld(),EdgeLaw::Sound(Move.Family(),true)+1,.32f);
 else if(Shape.Limit>0&&!Brace(Kind))FluxWorldSound(F.GetWorld(),EdgeLaw::Sound(Move.Family(),false)+2,
   Kind==Orbit?F.GetActorLocation():Point,.32f,2200);
 Clear();
#if !UE_BUILD_SHIPPING
 ++Resolved;
#endif
 Receipt=Award?1:Blocked?2:Kind==Lamp?3:0;
 Note=Receipt?1.1f:0.f;
}
FString FStrike::Cue()const
{
 if(Note>0.f)return Receipt==1?TEXT("STORM LAMP   /   +8% HP   +15 MANA"):
   Receipt==2?TEXT("SHIELD   /   BLOCKED"):TEXT("STORM LAMP   /   OUT OF RANGE");
 if(!Active())return {};
 const float Left=FMath::Max(0.f,Shape.Seconds-Time);
 if(Mode==Lamp)return Missed?FString(TEXT("STORM LAMP   /   OUT OF RANGE")):
    FString::Printf(TEXT("STAY BY THE LAMP   /   %.1f s"),Left);
 if(Brace(Mode))return FString::Printf(TEXT("%s   /   BLOCK   %.1f s"),Mode==Bell?TEXT("BELFRY"):TEXT("SHIELD"),Left);
 if(Mode==Orbit)return FString::Printf(TEXT("HIGH ORBIT   /   %.1f s"),Left);
 if(Mode==Skip)return FString::Printf(TEXT("WHEEL RETURN   /   %.1f s"),Left);
 return {};
}
}
