#include "Field.h"
#include "Highcourt.h"
#include "BlastCue.h"
#include "Standard.h"
#include "ShellBeasts.h"
#include "ConvoyGiants.h"
#include "Crossrail.h"
#include "SignalPlan.h"
#include "BasinPlan.h"
#include "TheatrePlan.h"
#include "PassagePlan.h"
#include "WatchPlan.h"
#include "CanopyPressure.h"
#include "StageRecovery.h"
#include "BoltTrack.h"
#include "Blindside.h"
#include "FieldContacts.h"
#include "Mech.h"
#include "ImpactRig.h"
#include "Whitecap.h"
#include "Undertow.h"
#include "StormWarden.h"
#include "RelayTransit.h"
#include "Components/AudioComponent.h"
#include "Tactics.h"
#include "Regalia.h"
#include "Campaign.h"
#include "Hero.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace FluxContact
{
 bool Due(bool Pending,int32 Remaining,int32 Alive)
 {
  return FluxSiege::Due(Pending,Remaining,Alive);
 }
 bool Path(AField* Field,FVector From,FVector To)
 {
  return !Field->GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,
    FCollisionQueryParams(NAME_None,false,Field));
 }
 // Quakes and the dash itself hug the ground. Attacks aimed at an actor
 // instead trace to its real capsule centre, including on a raised platform.
 bool GroundPath(AField* Field,FVector From,FVector To)
 {
  return Highline::GroundPath(Field->Nav.Spans,From,To,
   [Field](FVector A,FVector B){return Path(Field,A,B);});
 }
 double MarkerHeight(bool Hit,double SurfaceZ)
 {
  return 6.+(Hit?FMath::Max(0.,SurfaceZ):0.);
 }
 FVector ImpactOrigin(FVector Marker)
 {
  return Marker+FVector(0,0,55);
 }
 // Warnings use the same cover and platform rules as the eventual hit.
 bool BlastReaches(AField* Field,const FZone& Zone,FVector Here)
 {
  return (!Zone.Thunder||FMath::Abs(Here.Z-Zone.Pos.Z-90.)<124.)&&
   FVector::Dist2D(Here,Zone.Pos)<Zone.Radius&&Path(Field,ImpactOrigin(Zone.Pos),Here);
 }
 bool ClearLane(AField& F,FVector From,FVector To)
 {
  const FVector Floor=F.Nav.OnFloor(To);
  // The height graph is optional on flat maps. Check the 64 cm
  // occupancy grid along the route in both map formats. GroundPath
  // then checks the actual wall, deck and ramp collision.
  const int Steps=FMath::CeilToInt(FVector::Dist2D(From,Floor)/28.);
  if(Steps<1||Steps>64)return false;
  for(int I=1;I<=Steps;++I)
   if(!F.Nav.Walkable(FMath::Lerp(From,Floor,double(I)/Steps)))return false;
  if(!GroundPath(&F,From,Floor))return false;
  // Never recommend a destination in a second blast, even if the
  // footprint belongs to an escort or would detonate a little later.
  for(const auto& Zone:F.Zones)if(!Zone.Wave&&!Zone.Spent&&Zone.Life>0&&
     FVector::DistSquared2D(To,Zone.Pos)<FMath::Square(Zone.Radius+25.))return false;
  return true;
 }
 FBlastCue BlastCue(AField& F,FVector Here)
 {
  FBlastCue Cue;
  const FZone* First=nullptr;
  for(const auto& Zone:F.Zones){
   if(Zone.Wave||Zone.Spent||Zone.PactId||Zone.Life<=0||(First&&Zone.Life>=First->Life))continue;
   if(BlastReaches(&F,Zone,Here))First=&Zone;
  }
  if(!First)return Cue;
  Cue.Life=First->Life;
  Cue.Ranks=First->Royal;
  if(!First->Seam.IsNearlyZero()){
   const FVector To=First->Pos+First->Seam;
   if(ClearLane(F,Here,To)){
    Cue.Step=To-Here;Cue.Step.Z=0;
   }
  }
  return Cue;
 }
 bool Crossing(const AField& F)
 {
  return F.Zones.ContainsByPredicate([&](const FZone& Z){
   return (Z.Royal||Z.Umbra)&&!Z.Spent&&Z.Life>0&&
    FVector::DistSquared2D(F.GetActorLocation(),Z.Pos)<FMath::Square(Z.Radius+55.f);
  });
 }
 bool MeleePath(AField* Field,const FHostile& B,FVector Player)
 {
  const FVector From=B.At(103);
  return FMath::Abs(Player.Z-From.Z)<183. && Path(Field,From,Player);
 }
 // A sprint is several cells per second, and a single dash frame can exceed one cell.
 bool ClearStep(const FFluxNav& Nav,FVector From,FVector Delta)
 {
  if(Nav.Layered())return Nav.Line(From,From+Delta);
  const int N=FMath::Max(1,FMath::CeilToInt(Delta.Size2D()/24.));
  for(int I=1;I<=N;I++)
   if(!Nav.Walkable(From+Delta*(double(I)/N)))return false;
  return true;
 }
 FVector SafeStep(const FFluxNav& Nav,FVector Pos,FVector Desired,FVector Route,double Distance)
 {
  // Prefer separation where there is space. At a doorway keep following the field.
  FVector Step=Desired.GetSafeNormal2D()*Distance;
  if(!Step.IsNearlyZero() && ClearStep(Nav,Pos,Step))return Step;
  Step=Route*Distance;
  if(ClearStep(Nav,Pos,Step))return Step;
  FVector SlideX(Step.X,0,0),SlideY(0,Step.Y,0);
  if(FMath::Abs(Step.Y)>FMath::Abs(Step.X))Swap(SlideX,SlideY);
  if(!SlideX.IsNearlyZero() && ClearStep(Nav,Pos,SlideX))return SlideX;
  if(ClearStep(Nav,Pos,SlideY))return SlideY;
  return FVector::ZeroVector;
 }
 // A medic can triage out of sight of the player. Never retain an ally pointer
 // between frames, since kills swap the last bot into the vacated slot.
 FHostile* Patient(AField* Field,const FHostile& Medic)
 {
  FHostile* Best=nullptr;
  float Worst=.96f;
  for(auto& Other:Field->Bots){
   if(&Other==&Medic||Other.HP<=0||Other.HP>=Other.Max*Worst||
      FVector::DistSquared2D(Medic.Pos,Other.Pos)>1550.*1550.)continue;
   if(Path(Field,Medic.At(128),Other.At(110))){
    Best=&Other;
    Worst=Other.HP/Other.Max;
   }
  }
  return Best;
 }
 // Full-width hazard boundary stays fixed. A second set of teeth closes
 // toward it as the timer expires. Shaped cues also work without hue.
 void Countdown(UProceduralMeshComponent* Ring,float Radius,UMaterialInterface* Material)
 {
  TArray<FVector> V;
  TArray<int32> T;
  for(int I=0;I<12;I++){
   FVector Axis=FVector::ForwardVector.RotateAngleAxis(I*30,FVector::UpVector);
   FVector R=FVector::CrossProduct(FVector::UpVector,Axis);
   int K=V.Num();
   V.Add(Axis*(Radius-16));
   V.Add(Axis*(Radius-52)+R*18);
   V.Add(Axis*(Radius-39));
   V.Add(Axis*(Radius-52)-R*18);
   T.Append({K,K+1,K+2,K,K+2,K+3,K+2,K+1,K,K+3,K+2,K});
  }
  Ring->CreateMeshSection(0,V,T,{}, {}, {}, {},false);
  Ring->SetMaterial(0,Material);
 }
 #include "Warning.inl"
 void DestroyMarker(UProceduralMeshComponent* Ring)
 {
  if(auto* Face=Ring->GetChildComponent(0))Face->DestroyComponent();
  Ring->DestroyComponent();
 }
 // Short pooled dashes redraw as the charge advances. Final samples live
 // less than one tenth of a second to keep interrupts immediately legible.
 void Tell(AField* Field,const FHostile& B,float Before)
 {
  if(B.Wind<=0 || Field->Sparks.Num()>252)return;
  if(int(Before*16)==int(B.Wind*16) && Before<B.WindMax)return;
  const float T=FluxTactics::Smooth(1-B.Wind/B.WindMax);
  const bool Lunge=(B.Chorus&&B.Type==0)||B.Type==16||B.Type==4||(B.Type==24&&B.Pattern%3==1)||(B.Type==25&&B.Pattern%3==0);
  if(Lunge&&FVector::Dist2D(B.Pos,B.Lock)>160){
   const FVector Forward=(B.Lock-B.Pos).GetSafeNormal2D();
   const float Span=FVector::Dist2D(B.Pos,B.Lock);
   for(float S=64;S<Span;S+=92){
    FVector At=B.Pos+Forward*S+FVector(0,0,13);
    if(!Field->Nav.Walkable(At))break;
    At=Field->Nav.OnFloor(At)+FVector(0,0,13);
    auto* Bar=Field->Sprite(T>.7f?2:0,At,FVector(52,6+T*10,3));
    Bar->SetWorldRotation(Forward.Rotation());
    Field->Sparks.Add({Bar,FVector(0,0,28),.08f});
   }
  }else{
   const FVector Goal=B.Sight.Aiding?B.Sight.Patient:B.Lock;
   const FVector Axis=(Goal-B.At(122)).GetSafeNormal();
   const FVector Tangent=FVector::CrossProduct(FVector::UpVector,Axis).GetSafeNormal();
   const FVector Up=FVector::CrossProduct(Axis,Tangent);
   FVector Hub=B.At(125)+Axis*(56*B.Scale);
   if(T>.22f&&!B.Maneuver.Custom()&&B.Sight.Mount.Armed&&RivetArms::Shooter(B.Type)&&IsValid(B.Actor)){
    const auto Tip=SightlineVisual::Port(B);
    if(Path(Field,B.At(125),Tip))Hub=FMath::Lerp(Hub,Tip+Axis*(7*B.Scale),
      double(SightlineMotion::Ease((T-.22f)/.64f)));
   }
   int Color=B.Boss()?3:B.Type==10?4:T>.72f?2:0;
   for(int I=0;I<4;I++){
    FVector Arm=(I%2?Tangent:Up)*(I<2?1:-1);
    auto* Bar=Field->Sprite(Color,Hub+Arm*(B.Scale*(45-29*T)),FVector(14*B.Scale,4,4));
    Bar->SetWorldRotation(Arm.Rotation());
    Field->Sparks.Add({Bar,FVector(0,0,28),.08f});
   }
  }
 }

}

UStaticMeshComponent* AField::Sprite(int32 Color,FVector At,FVector Size){
 if(!FXPool.IsEmpty()){
  UStaticMeshComponent* Reused=FXPool.Pop(EAllowShrinking::No);
  Reused->SetWorldLocationAndRotation(At,FRotator::ZeroRotator);
  Reused->SetMaterial(0,Paints[Color]);Reused->SetWorldScale3D(Size/100);Reused->SetVisibility(true);
  return Reused;
 }
 auto* M=NewObject<UStaticMeshComponent>(this);
 M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
 M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false);
 M->SetMaterial(0,Paints[Color]); M->SetWorldLocation(At); M->SetWorldScale3D(Size/100);
 M->RegisterComponent();
 return M;
}
void AField::ClearHazards(){
 BreakshoreReads::Reset(*this);
 for(auto& Z:Zones)FluxContact::DestroyMarker(Z.Ring);
 for(auto& V:Bolts)Recycle(V.Orb);
 Zones.Reset();Bolts.Reset();
}
void AField::ResetFX(){
 Pyro.Reset();
 Mint.Reset();
 Motes.Clear();
 Ribbons.Reset();
 CloseLens();
 for(auto Line:HuntLines)if(Line.IsValid())Recycle(Line.Get());
 HuntLines.Reset();
 for(auto& F:Flares)F.Component->DestroyComponent();
 Flares.Reset();
 BeamTime=0;if(Beam){Recycle(Beam);Beam=nullptr;}
 for(auto& S:Sparks) Recycle(S.Mesh);
 ClearHazards();
 for(auto& W:Wrecks) if(IsValid(W.Body))W.Body->Destroy();
 Wrecks.Reset(); Sparks.Reset();Numbers.Reset();
}
void AField::Nova(FVector Point,float Factor,bool Routed){
 TGuardValue<bool> Guard(InNova,true);
 const auto S=P->Skills();
 const float Radius=1300*S.NovaRadius*FMath::Sqrt(Factor);
 Flare(Point+FVector(0,0,-60),FLinearColor(.11f,1.7f,2.7f),170,.48f,2,Radius/64,true);
 for(int32 I=0;I<54;I++)Particle(Point,FVector(Radius*2,0,0).RotateAngleAxis(I*(360.f/54),FVector::UpVector),FVector(94,6,7),.5f,true);
 for(int32 I=Bots.Num()-1;I>=0;I--){
  auto& B=Bots[I];
  if(FVector::Dist2D(B.Pos,Point)<Radius){
   if((Routed||Nav.Spans.Num())&&!FluxContact::Path(this,Point,B.At(104)))continue;
   B.Stun=2*S.Stun*(B.Boss()?.2f:1.f)*(Routed?Tidepool::Ripple:1.f);
   if(!B.Boss()){B.Wind=0;B.Dash=0;}
   Damage(I,(90+4.3f*P->Level)*S.NovaDamage*Factor);
  }
 }
 FluxSound(GetWorld(),Routed?282:11);
}
void AField::TakeHit(float Power,bool BossStrike,ImpactCue::FAttack From){
 if(Outlands.Protected(*this,From))return;
 if(Aviary.Active()&&(Aviary.Won||Aviary.Failed))return;
 if(Swarm.Clock.Rest&&Swarm.Resting(*this))return;
 if(Wait>0||Dead||Clear||Evade>0||SinceHit<.26f)return;
 const bool SiegeHit=BossStrike&&Opening.Siege.Enabled;
 if(SiegeHit)Power*=FluxSiege::Strike(P->Wave);
 else if(!BossStrike&&FluxStandards::Enabled(*this))
  Power*=FluxStandards::Force(P->Wave,FluxStandards::Round(*this),Swarm.District>0);
 Power*=Foundry.Heat.Incoming();
 if(P->Hero==1)Power*=1-.05f*Crew::Rank(P,1);
 const float AreaScale=1.032f+.05f*(P->Wave-1)+.078f*FMath::Max(0,P->Wave-15);
 Power*=Tempest::Rules(ChallengeTier).Incoming*P->Skills().Incoming*
   (Aviary.Active()?Moonsail::Incoming(P->Wave):Redoubt.Active()?WatchPace::Incoming(Redoubt.PaceLevel,AreaScale):AreaScale);
 Power=Calling.Guard(*this,Power);
 if(Power<=0)return;
 Power=Blades.Arts.Intercept(*this,Power,BossStrike);
 const float DrillHP=HP;
 float Absorb=FMath::Min(Shield,Power); Shield-=Absorb;
 HP-=Technique.Intercept(*this,Ward.Intercept(*this,Power-Absorb,Absorb>0&&Shield<=0)); SinceHit=0; Hurt=.33f; Shock=1;
 const auto Recovery=FluxSiege::BossRecovery(SiegeHit,DrillHP,SiegeHit?P->MaxHP():0.f,HP);
 if(Recovery.Grace>0){
  HP=Recovery.HP;Evade=FMath::Max(Evade,Recovery.Grace);
  Message(TEXT("LAST STAND   /   HEAL TO 80% TO REARM"),10);
 }
 LastImpact.Record(From,BossStrike,DrillHP,HP,Absorb,Recovery.Grace>0,Shield);
#if !UE_BUILD_SHIPPING
 if(TrialMode&&SiegeHit&&FParse::Param(FCommandLine::Get(),TEXT("FluxHarborRun"))){
  UE_LOG(LogTemp,Display,TEXT("HarborRun impact age=%.2f initial=%.1f current=%.1f max=%.1f hit=%.1f shield=%.1f grace=%.2f heal=%.2f dash=%.2f zones=%d bolts=%d"),
    Age,DrillHP,HP,P->MaxHP(),Power,Absorb,Evade,Heal,DashCD,Zones.Num(),Bolts.Num());
 }
#endif
 if(IsleRun.Engaged&&!IsleRun.Defeated&&HP<DrillHP)++IsleRun.Hits;
 if(HP>0&&HP<DrillHP)Inlay.Wound(*this,DrillHP-HP);
 if(Proof.Exercise.Enabled&&Proof.Current.Live()){
  Proof.Exercise.Run.Lost+=FMath::Clamp(DrillHP-HP,0.f,DrillHP);
  Proof.Exercise.Run.Shielded+=Absorb;
 }
 if(Absorb>0&&Shield<=0&&HP>0)Vault.OnBreak(*this);
 LineOps.Feedback(*this,.42f,.09f,true);
 FluxSound(GetWorld(),9);
 if(HP<=0 && P->Relic==5&&!Revived){
  LastImpact.Lethal=false;
  const auto Law=P->RelicLaw();HP=P->MaxHP()*Law.Amount;Revived=true;Evade=Law.Span;Message(TEXT("PHOENIX   /   REBOOT"),10);
  Vault.Sprout(*this,FluxRelic::Phoenix);
 }
}
void AField::Bolt(FVector Start,FVector AimAt,float Speed,float Power){
 FVector Dir=(AimAt-Start).GetSafeNormal();
 auto* Orb=Sprite(2,Start,FVector(54,11,11));Orb->SetWorldRotation(Dir.Rotation());
 Bolts.Add({Start,Dir*Speed,Orb,5.f,Power,GetActorLocation()});
 Bolts.Last().BossStrike=Opening.Siege.FromBoss;
}
void AField::Zone(FVector Point,float Radius,float Power,float Delay){
 // Start at the aim point rather than at the sky, so a room's roof can never
 // steal a floor marker. The warning and the subsequent blast share one origin.
 if(Highline::Reserved(Nav.Spans,Point,0.))
  Point.Z=FMath::Max(Point.Z,Highline::Floor(Nav.Spans,Point)+20.);
 FHitResult Surface;
 const bool Grounded=GetWorld()->LineTraceSingleByChannel(Surface,Point+FVector(0,0,8),
   FVector(Point.X,Point.Y,-40),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
 Point.Z=FluxContact::MarkerHeight(Grounded&&!Surface.bStartPenetrating,Surface.ImpactPoint.Z);
 auto* Ring=NewObject<UProceduralMeshComponent>(this);
 Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Ring->SetCastShadow(false);
 TArray<FVector> V; TArray<int32> T;
 for(int32 I=0;I<72;I++){
  int32 A=V.Num();
  FVector D=FVector::ForwardVector.RotateAngleAxis(I*5,FVector::UpVector);
  FVector E=FVector::ForwardVector.RotateAngleAxis(I*5+4,FVector::UpVector);
  V.Add(D*(I%6?Radius-10:Radius-45)); V.Add(E*(I%6?Radius-10:Radius-45));V.Add(E*Radius);V.Add(D*Radius);
  T.Append({A,A+1,A+2,A,A+2,A+3,A+2,A+1,A,A+3,A+2,A});
 }
 Ring->CreateMeshSection(0,V,T,{}, {}, {}, {},false);
 // A dark keyline preserves the warning on white snow and reflective paving.
 for(int K=0;K<V.Num();K++){
  V[K]+=V[K].GetSafeNormal2D()*(K%4<2?-6:6);V[K].Z=-1.3;
 }
 Ring->CreateMeshSection(1,V,T,{}, {}, {}, {},false);Ring->SetMaterial(1,Paints[7]);
 Ring->SetMaterial(0,Paints[2]);Ring->SetWorldLocation(Point);Ring->RegisterComponent();
 auto* ClockFace=NewObject<UProceduralMeshComponent>(this);
 ClockFace->SetupAttachment(Ring);
 ClockFace->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 ClockFace->SetCastShadow(false);
 FluxContact::Countdown(ClockFace,Radius,Paints[0]);
 ClockFace->SetRelativeLocation(FVector(0,0,2));
 ClockFace->SetRelativeScale3D(FVector(.24,.24,1));
 ClockFace->RegisterComponent();
 Zones.Add({Point,Ring,Delay,Radius,Power});
 Zones.Last().BossStrike=Opening.Siege.FromBoss;
 FluxContact::FitContour(Nav,Zones.Last());
}
void AField::Overload(FHostile& B){
 TGuardValue<bool> BossSource(Opening.Siege.FromBoss,B.Principal());
 B.Enraged=true;
 if(B.Island){IsleRun.Enrage(*this,B);return;}
 if(B.CrownFight){SummitCombat::Change(*this,B);return;}
 if(B.Mael){Maelstrom::Change(*this,B);return;}
 if(B.Beacon)TitanBeam::Overload(*this,B);
 if(B.Bloom){Rootwake::Change(*this,B);return;}
 if(B.Chimes){Carillon::Change(*this,B);return;}
 Burst(B.At(125),30,true);
 if(B.Type>=11){
  if(B.Type==23){
   // Set up the enraged volley through the regular, visible windup.
   // Crossing half life used to throw a second fan without any tell.
   // Honor the original target if a volley is already on its way.
   if(B.Wind<=0){
    float RemainingSpiral=0.f;
    for(const auto& Z:Zones)if(Z.Umbra)RemainingSpiral=FMath::Max(RemainingSpiral,Z.Life);
    B.Pattern=((B.Pattern+2)/3)*3;
    B.Attack=FMath::Max(.28f,RemainingSpiral+.15f-FluxTactics::Warning(B.Type));
   }
   return;
  }
  if(B.Type==13&&Zones.ContainsByPredicate([](const FZone& Z){return Z.Wave&&!Z.Spent&&Z.Life>0;}))return;
  if(B.Type==22){
   // Preserve an attack whose windup is already visible. A phase
   // transition with a clear floor leads with the new three-rank set.
   if(B.Wind>0||Zones.ContainsByPredicate([](const FZone& Z){return Z.Royal&&Z.Life>0;}))return;
   B.Attack=FMath::Max(B.Attack,1.96f);
   if(B.Pattern%3==0)++B.Pattern;
  }
  Signature(B);return;
 }
 if(B.Type==5){
  Zone(B.Pos,880,24,3.1f);Zones.Last().Wave=true;
  Zones.Last().Ring->SetWorldScale3D(FVector(.1f,.1f,1));
  Message(TEXT("SEISMIC WAVE    /    JUMP OR EVADE"),3);
 }else{
  BeamStart=B.At(134);BeamEnd=GetActorLocation()+GetVelocity()*.08;
  FVector D=(BeamEnd-BeamStart).GetSafeNormal();
  BeamEnd+=D*450;BeamTime=1.24f;
  Beam=Sprite(3,(BeamEnd+BeamStart)*.5,FVector((BeamEnd-BeamStart).Size(),3,3));
  Beam->SetWorldRotation(D.Rotation());
  Message(TEXT("LANCE LOCK    /    MOVE SIDEWAYS"),11);
 }
}
namespace FluxContact
{
 // Clip BOTH trajectories to the same live interval, including the last
 // partial frame. A fresh projectile starts at its emission sample.
 static bool SweepBolt(AField* Field,const FVolley& Round,FVector Here,float Dt,float Seconds,
   FHitResult& Surface,FVector& End,FVector& AtContact)
 {
  const FVector Travel=Round.Velocity*Seconds;
  End=Round.Pos+Travel;
  AtContact=Here;
  if(Seconds<=0.f)return false;
  const bool Wall=Field->GetWorld()->LineTraceSingleByChannel(Surface,Round.Pos,End,
   ECC_Visibility,FCollisionQueryParams(NAME_None,false,Field));
  if(Wall)End=Surface.ImpactPoint;
  const FVector StartPawn=BoltTrack::Continuous(FVector::DistSquared(Round.PreviousPawn,Here),Dt)
   ?Round.PreviousPawn:Here;
  const FVector Move=(Here-StartPawn)*(double(Seconds)/Dt);
  const FVector Offset=Round.Pos-StartPawn,Delta=Travel-Move;
  const double Time=BoltTrack::Entry(Offset.X,Offset.Y,Offset.Z,Delta.X,Delta.Y,Delta.Z,
   Wall?double(Surface.Time):1.);
  if(Time<0.)return false;
  const FVector Point=Round.Pos+Travel*Time;
  AtContact=StartPawn+Move*Time;
  // A radial overlap cannot reach around the edge of solid cover.
  if(!Path(Field,Point,AtContact))return false;
  End=Point;
  return true;
 }
 // Dedicated Redoubt bolts target the generator. Intercept them with
 // the same swept test as ordinary rounds, including high-speed dashes.
 bool GuardPost(AField& F,FVector Old,FVector Travel,FVector& PreviousPawn,float Dt,float Seconds,float Damage,bool Final)
 {
  if(!(Dt>0&&Seconds>0))return false;
  const FVector Here=F.GetActorLocation();
  FHitResult Surface;
  FVector End,At;
  FVolley Round{Old,Travel/Seconds,nullptr,Seconds,Damage,PreviousPawn};
  PreviousPawn=Here;
  const bool Body=SweepBolt(&F,Round,Here,Dt,Seconds,Surface,End,At);
  const bool Limit=Body||Surface.bBlockingHit||Final;
  FVector Pod=End;
  int Stem=INDEX_NONE;
  const bool Root=F.Magic.RootStop(F,Old,End,Limit,Pod,Stem);
  if(F.Constellation.Catch(F,Old,Root?Pod:End,Root||Limit))return true;
  if(Root){F.Magic.RootBlock(F,Stem,Pod);return true;}
  if(F.Trek.Wake.Stop(F,Old,End))return true;
  if(Body){
   if(F.Calling.Aegis<=0&&!F.Sol.Parry(F,End,Old,Round.Velocity)&&!F.Magic.GuardBolt(F,End)&&!F.Patterns.Stop(F,End))F.TakeHit(Damage,false,{ImpactCue::EKind::Bolt,-Round.Velocity});
   F.Flare(End,FLinearColor(.10f,2.1f,1.62f),79,.22f,1,1.54f);
   return true;
  }
  if(Surface.bBlockingHit){FluxWorldImpact(F.GetWorld(),End,Surface.ImpactNormal);return true;}
  return false;
 }
}

void AField::CatchLastBell(float Dt,float Remaining)
{
 // Only consume intercepted bolts. Leave all others intact for UpdateFX.
 if(Remaining<=0.f||Dt<=0.f)return;
 const FVector Here=GetActorLocation();
 auto* Tide=FluxTides(GetWorld());
 for(int32 I=Bolts.Num()-1;I>=0&&Constellation.Charges<Constellation.Kit.Capacity;--I)
 {
  const auto& B=Bolts[I];
  const float Seconds=FMath::Min(B.Life,Remaining);
  if(Seconds<=0.f||FluxStar::Entry(B.Pos,B.Pos+B.Velocity*Seconds,
     Constellation.Anchor,Constellation.Kit.Radius)<0.)continue;
  FHitResult Surface;
  FVector End,AtContact;
  FluxContact::SweepBolt(this,B,Here,Dt,Seconds,Surface,End,AtContact);
  FVector Stop=End;
  const bool Blocked=Tide&&Tide->Block(B.Pos,End,Stop);
  if(!Constellation.Catch(*this,B.Pos,Blocked?Stop:End,true))continue;
  Recycle(B.Orb);Bolts.RemoveAtSwap(I);
 }
}

void AField::UpdateFX(float Dt){
 TickLens();
 Optics(Dt);
 FVector Here=GetActorLocation();
 if(Beam){
  BeamTime-=Dt;
  if(BeamTime<.33f){
   Beam->SetMaterial(0,Paints[2]);
   Beam->SetWorldScale3D(FVector((BeamEnd-BeamStart).Size()/100,.19,.19));
   if(FVector::Dist(FMath::ClosestPointOnSegment(Here,BeamStart,BeamEnd),Here)<90 &&
    !GetWorld()->LineTraceTestByChannel(BeamStart,Here,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))TakeHit(22,true,{ImpactCue::EKind::Beam,BeamStart-Here});
  }
  if(BeamTime<0){Recycle(Beam);Beam=nullptr;}
 }
 for(int32 I=Numbers.Num()-1;I>=0;I--){
  Numbers[I].Life-=Dt; Numbers[I].Pos.Z+=Dt*100;
  if(Numbers[I].Life<=0)Numbers.RemoveAtSwap(I);
 }
 for(int32 I=Wrecks.Num()-1;I>=0;I--){
  auto& W=Wrecks[I];W.Age+=Dt;
  if(!IsValid(W.Body)){Wrecks.RemoveAtSwap(I);continue;}
  if(W.Bloom&&W.Age<=Rootwake::Collapse){Rootwake::Fall(*this,W.Body,*W.Bloom,W.Age,Dt);continue;}
  if(W.Chimes&&W.Age<=Carillon::Collapse){Carillon::Fall(*this,W.Body,*W.Chimes,W.Age,Dt);continue;}
  if(W.Age>.85f){W.Body->Destroy();Wrecks.RemoveAtSwap(I);continue;}
  if(W.Fall){ImpactRig::Step(W);continue;}
  const float A=W.Age;
  W.Body->AddActorLocalRotation(FRotator(174*Dt,0,35*Dt));
  W.Body->SetActorLocation(W.Start+FVector(0,0,110*A-375*A*A));
 }
 for(int32 I=Sparks.Num()-1;I>=0;I--){
  auto& S=Sparks[I];S.Life-=Dt;
  if(S.Life<=0){Recycle(S.Mesh);Sparks.RemoveAtSwap(I);continue;}
  // Reflect substantial fragments. Short tracer flashes and spell ribbons stay straight.
  FVector End=S.Mesh->GetComponentLocation()+S.Velocity*Dt;
  if(S.Mesh->GetComponentScale().GetMax()<.45&&(S.Spin!=0||S.Velocity.SizeSquared()>16000)){
   FHitResult HitSurface;
   if(GetWorld()->LineTraceSingleByChannel(HitSurface,S.Mesh->GetComponentLocation(),End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))){
    End=HitSurface.ImpactPoint+HitSurface.ImpactNormal*2;
    S.Velocity=S.Velocity.MirrorByVector(HitSurface.ImpactNormal)*.49;
    S.Spin*=.63f;
    if(HitSurface.ImpactNormal.Z>.8&&S.Velocity.SizeSquared()<950){S.Velocity=FVector::ZeroVector;S.Spin=0;S.Life=FMath::Min(S.Life,.055f);}
    S.Mesh->SetWorldRotation(S.Velocity.Rotation());
   }
  }
  if(S.Spin)S.Mesh->AddLocalRotation(FRotator(S.Spin*Dt,.4*S.Spin*Dt,0));
  S.Mesh->SetWorldLocation(End);S.Velocity.Z-=800*Dt;
 }
 for(int32 I=Bolts.Num()-1;I>=0;I--){
  auto& B=Bolts[I];
  // Never advance an unrenderable bolt into the player after pool teardown.
  if(!IsValid(B.Orb)){Bolts.RemoveAtSwap(I);continue;}
  if(B.Thunder&&!Pursuers.Active()){Recycle(B.Orb);Bolts.RemoveAtSwap(I);continue;}
  const float Seconds=FMath::Clamp(B.Life,0.f,Dt);
  FHitResult Surface;
  FVector End,AtContact;
  const bool Contact=FluxContact::SweepBolt(this,B,Here,Dt,Seconds,Surface,End,AtContact);
  const bool HitWall=Surface.bBlockingHit&&!Contact;
  B.PreviousPawn=Here;
  if(int(B.Life*15)!=int((B.Life-Dt)*15))TraceLight(B.Pos,B.Pos-B.Velocity*.068,0,2.2f,.088f);
  auto* Tide=FluxTides(GetWorld());
  FVector Stop=End;
  // A bolt belongs to its first interception. Clip the ward query against
  // the nearest live current, wall or player before awarding a bell charge.
  const bool Blocked=Tide&&Tide->Block(B.Pos,End,Stop);
  // Clip the hero ward to the first body, wall, current or live bud.
  // A bud queues its explosion for the next update, after bolt iteration.
  int Root=INDEX_NONE;
  FVector BudPoint=Stop;
  const bool Last=Blocked||HitWall||Contact||B.Life<=Dt;
  const bool Bud=Seconds>0&&Magic.RootStop(*this,B.Pos,Blocked?Stop:End,Last,BudPoint,Root);
  if(Seconds>0&&Constellation.Catch(*this,B.Pos,Bud?BudPoint:Blocked?Stop:End,Bud||Last)){
   Recycle(B.Orb);Bolts.RemoveAtSwap(I);continue;
  }
  if(Bud){
   Magic.RootBlock(*this,Root,BudPoint);
   Recycle(B.Orb);Bolts.RemoveAtSwap(I);continue;
  }
  if(Blocked){
   ++Tide->Blocked;
   Flare(Stop,FLinearColor(.28f,2.f,2.6f),82,.13f,2);
   Recycle(B.Orb);Bolts.RemoveAtSwap(I);continue;
  }
  if(Seconds>0&&Trek.Wake.Stop(*this,B.Pos,End)){
   Recycle(B.Orb);Bolts.RemoveAtSwap(I);continue;
  }
  if(Seconds>0&&Stitch.Intercept(*this,B,End,Here)){
   Recycle(B.Orb);Bolts.RemoveAtSwap(I);continue;
  }
  if(HitWall)FluxWorldImpact(GetWorld(),End,Surface.ImpactNormal);
  B.Life-=Dt;
  if(HitWall||Contact||B.Life<=0){
   // The pad absorbs live enemy bolts on contact only. Beams, rings, melee
   // and other powers still use their existing visibility and damage paths.
   if(Contact&&FluxInterceptBolt(GetWorld(),AtContact,End)){
    Flare(End,FLinearColor(.08f,2.45f,1.55f),127,.14f,1);
    Recycle(B.Orb);Bolts.RemoveAtSwap(I);continue;
   }
   if(Contact&&!B.BossStrike){
    if(IsleRun.Heart.Catch(*this,B,End)){
     Recycle(B.Orb);Bolts.RemoveAtSwap(I);continue;
    }
    if(auto* Gate=Crossrail::Find(GetWorld());Gate&&Gate->Intercept(*this,B.BossStrike,AtContact,End)){
     Recycle(B.Orb);Bolts.RemoveAtSwap(I);continue;
    }
   }
   if(Contact&&(Calling.Aegis>0||Sol.Parry(*this,End,B.Pos,B.Velocity)||Magic.GuardBolt(*this,End))){
    Recycle(B.Orb);Bolts.RemoveAtSwap(I);continue;
   }
   if(Contact&&!Patterns.Stop(*this,End)) TakeHit(B.Power,B.BossStrike,{ImpactCue::EKind::Bolt,-B.Velocity});
   Flare(End,FLinearColor(2,.3f,.13f),98,.13f,3);Burst(End,5);Recycle(B.Orb);Bolts.RemoveAtSwap(I);
  }else{B.Pos=End;B.Orb->SetWorldLocation(End);}
 }
 // Damage may spawn more bolts. Complete projectile iteration before the pulse.
 if(Constellation.Kit.Hero==Crew::Beryl&&Constellation.Charges>=Constellation.Kit.Capacity){
  if(HP>0)Constellation.Release(*this);else Constellation.Clear(*this);
 }
 // One impact sound for simultaneous lanes. Choose the nearest active center
 // to preserve its direction and avoid five stacked peaks at a warden's feet.
 int32 AreaSound=-1;
 FVector ImpactSite=FVector::ZeroVector;
 for(int32 I=Zones.Num()-1;I>=0;I--){
  auto& Z=Zones[I];
  if((Z.Thunder&&!Pursuers.Active())||(Z.PactId&&!BossPact.Live(Z.PactId))){
   FluxContact::DestroyMarker(Z.Ring);Zones.RemoveAtSwap(I);continue;
  }
  const float PriorLife=Z.Life;
  Z.Life-=Dt;
  const float Closing=FluxTactics::WarningPhase(Z.Life);
  Z.Ring->AddWorldRotation(FRotator(0,Dt*(95+Closing*72),0));
  if(auto* Face=Z.Ring->GetChildComponent(0)){
   const float Scale=Z.Wave?.94f:.24f+.76f*Closing;
   Face->SetRelativeScale3D(FVector(Scale,Scale,1));
   Face->AddLocalRotation(FRotator(0,-Dt*(135+Closing*200),0));
  }
  if(Z.Wave){
   const float Radius=FluxTactics::QuakeRadius(Z.Life);
   Z.Ring->SetWorldScale3D(FVector(Radius/880,Radius/880,1));
   FluxContact::FitContour(Nav,Z);
   if(!Z.Spent&&FluxTactics::QuakeTouches(Z.Life,PriorLife,Radius,FVector::Dist2D(Here,Z.Pos))){
    if(Here.Z-Highline::Floor(Nav.Spans,Here)<139&&FluxContact::GroundPath(this,Z.Pos,Here))TakeHit(Z.Power,Z.BossStrike,{ImpactCue::EKind::Quake,Z.Pos-Here});
    Z.Spent=true;
   }
   if(Z.Life<=0){FluxContact::DestroyMarker(Z.Ring);Zones.RemoveAtSwap(I);}
   continue;
  }
  FluxContact::FitContour(Nav,Z);
  if(Z.Life<.34f)Z.Ring->SetMaterial(0,Paints[0]);
  if(Z.Life>0)continue;
  if(FluxContact::BlastReaches(this,Z,Here)){
   const bool Exposed=SinceHit>=.26f&&Evade<=0&&Wait<=0&&!Dead&&!Clear;
   TakeHit(Z.Power,Z.BossStrike,{ImpactCue::EKind::Blast,Z.Pos-Here});
   if(Z.PactId&&Exposed&&SinceHit==0)BossPact.Hurt(Z.PactId);
  }
  const bool Plain=Z.Element==Sunforge::EMark::Plain;
  const bool Electric=Z.Element==Sunforge::EMark::Storm;
  if(Plain){
   for(int32 K=0;K<18;K++){
    FVector Dir=FVector::ForwardVector.RotateAngleAxis(K*20,FVector::UpVector);
    Particle(Z.Pos+Dir*Z.Radius*.85,FVector(0,0,650),FVector(190,7,7),.36f,false);
   }
  }else{
   // Leave the center legible. The shader carries the vertical plume. These
   // short ballistic sparks describe the outward pressure at the perimeter.
   const int32 Count=OutputCab.Applied.Flash<=25?0:Tune[6]<.5f?3:7;
   for(int32 K=0;K<Count;K++){
    const FVector Dir=FVector::ForwardVector.RotateAngleAxis(360.f*K/Count+17,FVector::UpVector);
    const FVector Velocity=Dir*(123.+K*13.)+FVector(0,0,188.+(K%3)*97.);
    Particle(Z.Pos+Dir*Z.Radius*.63,Velocity,FVector(22.+(K%4)*8.,2.2,2.2),.24f+.03f*(K%4),Electric);
   }
   Pyro.Hit(*this,Z.Pos,Z.Radius,Z.Element);
   if(AreaSound<0||FVector::DistSquared(Here,Z.Pos)<FVector::DistSquared(Here,ImpactSite)){
    AreaSound=Electric?855:854;
    ImpactSite=Z.Pos;
   }
  }
  FluxWorldImpact(GetWorld(),Z.Pos,FVector::UpVector,3.f);
  if(Plain)Flare(Z.Pos+FVector(0,0,24),FLinearColor(3,.66f,.13f),Z.Radius*1.2f,.28f,1,2.4f,true);
  else if(OutputCab.Applied.Flash>25)Flare(Z.Pos+FVector(0,0,24),
      Electric?FLinearColor(.17f,.68f,1.68f):FLinearColor(1.8f,.38f,.075f),Z.Radius*.76f,.18f,1,1.6f,true);
  if(Z.Element==Sunforge::EMark::Plain)FluxSound(GetWorld(),3);
  if(Plain)Burst(Z.Pos,14);
  FluxContact::DestroyMarker(Z.Ring);Zones.RemoveAtSwap(I);
 }
 if(AreaSound>=0)FluxWorldSound(GetWorld(),AreaSound,ImpactSite,.46f,4300);
 Pyro.Tick(*this,Dt);
}
void AField::EnemyAttack(FHostile& B){
 TGuardValue<bool> BossSource(Opening.Siege.FromBoss,B.Principal());
 if(B.Pursuit.Kind)return;
 if(B.Island){IsleRun.Fire(*this,B);return;}
 if(B.Maneuver.Custom()){FluxLife::Attack(*this,B);return;}
 if(B.Court.Kind){FoldedCourt::Attack(*this,B);return;}
 if(B.Caravan.Kind){Caravan::Attack(*this,B);return;}
 if(B.Shell){ShellBeasts::Attack(*this,B);return;}
 if(B.Giant){ConvoyGiants::Launch(*this,B);return;}
 if(B.Chorus){OpalCourt::Attack(*this,B);return;}
 if(Squad.Fire(*this,B)){
  if(B.Type==Wildhunt::Prism&&Squad.Panel.Active()&&Squad.Panel.Owner.Get()==B.Actor)FluxSound(GetWorld(),44);
  if(B.Type==Wildhunt::Weevil&&Squad.Orb.Flying())FluxSound(GetWorld(),46);
  if(B.Type==Wildhunt::Sentry&&B.Hunt.Locked)FluxSound(GetWorld(),48);
  return;
 }
 B.Strike=.34f;
 const bool Rage=B.HP<B.Max*.5f;
 const FVector Origin=B.At(128);
 const FVector Here=GetActorLocation();
 const float Range=FVector::Dist2D(B.Pos,Here);
 if(B.Boss()){
  if(B.Mael&&B.Surge.Charging()){Maelstrom::Fire(*this,B);return;}
  if(B.Beacon){TitanBeam::Fire(*this,B);return;}
  if(B.Bloom){Rootwake::Fire(*this,B);return;}
  if(B.Chimes){Carillon::Fire(*this,B);return;}
  if(B.Type==DriftOrrery::Type){Meridian.Fire(*this,B);return;}
  if(B.Type==25||B.Type==26){StormWarden::Attack(*this,B);return;}
  if(B.Type>=23&&B.Pattern%3==1){
   if(B.Type==23){
    // Triplet converges on a fixed point. Stay moving once the wing tips light up.
    const FVector Wing=FVector::CrossProduct((Here-Origin).GetSafeNormal2D(),FVector::UpVector);
    for(int I=-2;I<=2;I++){
     const FVector Emitter=Origin+Wing*(I*128)+FVector(0,0,35*FMath::Abs(I));
     if(FluxContact::Path(this,Origin,Emitter))Bolt(Emitter,B.Lock,800+FMath::Abs(I)*123,14);
    }
   }else{
    B.Dash=.52f;
    Zone(B.Lock,304,23,1.11f);
   }
   B.Pattern++;B.Attack=Rage?1.28f:1.71f;return;
  }
  if(B.Type>=11&&B.Pattern%3==(B.Type>=21?0:2)){
   Signature(B);B.Attack=B.Type==22&&Rage?1.96f:1.48f;B.Pattern++;return;
  }
  if(B.Pattern%2==0){
   int32 Count=B.Type==5?2:3;
   if(Rage)Count+=2;
   for(int32 I=0;I<Count;I++){
    FVector D=(I==0?FVector::ZeroVector:FVector(510,0,0).RotateAngleAxis((I-1)*360.f/(Count-1)+Age*35,FVector::UpVector));
    Zone(Here+D,B.Type==5?365:285,32,.95f+.14f*I);
   }
   if(B.Type==5) Zone(B.Pos,520,35,.7f);
   FluxSound(GetWorld(),11);
  }else{
   const int32 N=B.Type==5?2:Rage?5:3;
   for(int32 I=-N;I<=N;I++) Bolt(Origin,Origin+(B.Lock-Origin).RotateAngleAxis(I*8,FVector::UpVector),Rage?1180:900,17);
   FluxSound(GetWorld(),14);
  }
  B.Attack=Rage?1.05f:1.65f;
 }else if(B.Type>=15){AttackExtra(B);return;
 }else if(B.Type==7){
  Zone(B.Pos,285,17,.56f);B.Attack=1.5f;
 }else if(B.Type==8){
  Zone(B.Lock,230,14,.96f);B.Attack=1.85f;FluxSound(GetWorld(),14);
 }else if(B.Type==9){
  const auto Port=SightlineVisual::Discharge(*this,B,Origin,B.Lock);
  for(int I=-1;I<=1;I++)Bolt(Port,Port+(B.Lock-Port).RotateAngleAxis(I*15,FVector::UpVector),920,13);
  B.Attack=1.35f;FluxSound(GetWorld(),14);
 }else if(B.Type==10){
  FHostile* Friend=FluxContact::Patient(this,B);
  if(Friend){
   FVector End=Friend->At(110);
   if(B.Sight.Mount.Armed){B.Sight.Patient=End;B.Sight.Aiding=true;}
   const auto Port=SightlineVisual::Discharge(*this,B,Origin,End);
   FVector D=End-Port;
   Particle((End+Port)*.5,D.GetSafeNormal(),FVector(D.Size(),7,7),.38f,true);
   Friend->HP=FMath::Min(Friend->Max,Friend->HP+.16f*FMath::Min(350.f,Friend->Max));
   Burst(End,10,true);
  }else{
   B.Sight.Aiding=false;
   if(FluxContact::Path(this,Origin,Here))Bolt(SightlineVisual::Discharge(*this,B,Origin,B.Lock),B.Lock,900,8);
  }
  B.Attack=1.9f;
 }else if(B.Type==1||B.Type==3){
  const auto Port=SightlineVisual::Discharge(*this,B,Origin,B.Lock);
  Bolt(Port,B.Lock,B.Type==1?1380:1000,B.Type==1?13:8);FluxSound(GetWorld(),14);
  B.Attack=B.Type==1?1.75f:1.25f;
 }else if(B.Type==4 && Range>160){
  B.Dash=.33f;B.Attack=1.5f;
 }else if(B.Type==2){
  Zone(B.Pos,325,25,.55f); B.Attack=1.7f;
 }else{
  if(Range<186&&FluxContact::MeleePath(this,B,Here))TakeHit(B.Type==4?15:11,false,{ImpactCue::EKind::Melee,B.Pos-Here});
  B.Attack=.95f;
 }
 B.Pattern++;
}
void AField::Anim(FHostile& B,float Dt,float Speed){
 if(B.Island){IsleRun.Animate(*this,B,Dt,Speed);return;}
 if(B.Maneuver.Custom()){FluxLife::Flight(*this,B,Dt,Speed);return;}
 if(B.Pursuit.Kind){Thunder::Pose(*this,B,Dt,Speed);return;}
 if(B.Court.Kind){FoldedCourt::Pose(*this,B,Dt,Speed);return;}
 if(B.Caravan.Kind){CaravanVisual::Pose(*this,B,Dt,Speed);return;}
 if(B.Shell){ShellBeasts::Animate(*this,B,Dt,Speed);return;}
 if(B.Giant){ConvoyGiants::Pose(*this,B,Dt,Speed);return;}
 if(B.Chorus){OpalCourt::Pose(*this,B,Dt,Speed);return;}
 if(B.Patrol.Kind){Vanguard::Animate(*this,B,Dt,Speed);return;}
 if(B.CrownFight){SummitVisual::Pose(*this,B,Dt,Speed);return;}
 if(B.Mael){MaelVisual::Pose(*this,B,Dt,Speed);return;}
 if(B.Beacon){TitanBeam::Pose(*this,B,Dt,Speed);return;}
 if(B.Bloom){Rootwake::Pose(*this,B,Dt,Speed);return;}
 if(B.Chimes){Carillon::Pose(*this,B,Dt,Speed);return;}
 const FVector AimAt=B.Breach.Heading()?B.Lock:GetActorLocation();
 B.Sight.Detail.Still=Tune[6]<.5f;
 if(B.Sight.Detail.Fitted||B.Sight.Mount.Armed||IsValid(B.Sight.Crest[0])){
  const auto Gain=FluxOutput::Signal(OutputCab.Applied.Flash);
  if(B.Sight.Detail.Gain!=Gain){B.Sight.Detail.Gain=Gain;B.Sight.LightCode=INDEX_NONE;}
 }
 if(SightlineVisual::Pose(Nav,B,Dt,Speed,Age,AimAt))return;
 if(DriftOrrery::Pose(B,Dt,Speed,Age,Meridian.Sweeping(B)?B.Lock:GetActorLocation()))return;
 if(WildhuntVisual::Pose(B,Dt,Speed,Age,GetActorLocation(),Squad.Panel.Active()&&Squad.Panel.Owner.Get()==B.Actor))return;
 const bool Flying=B.Flying();
 B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/250.f,0.f,1.f),Dt,13);
 const float Move=B.Stride;
 // Phase follows actual distance so blocked units settle instead of marching
 // in place. Wide chassis take longer steps. Hover motors keep cycling at rest.
 B.Phase+=Dt*(Flying?1.8f:0.f)+Dt*Speed*.038f/B.Scale;
 const float WalkPhase=FMath::Sin(B.Phase);
 const float Swing=Move*WalkPhase*(B.Type==2?19:29);
 const float Windup=B.Wind>0?FluxTactics::Smooth(1-B.Wind/B.WindMax):0;
 const float HitPhase=FluxTactics::Smooth(B.Strike/.34f);
 const float Recoil=FMath::Max(0.f,B.Flash/.13f);
 const float BankAngle=FluxTactics::Bank(B.Strafe,Flying);
 const float Thrust=Flying?Move*8+Windup*17-HitPhase*21:0;
 if(B.Core&&B.Sight.Tier==INDEX_NONE){
  if(B.Type>=12&&B.Type<=14)Regalia::Tell(B,Windup,HitPhase,Recoil);
  B.Core->SetRelativeRotation(FRotator(0,0,Age*(B.Enraged?260:95)+Windup*90));
  B.Core->SetRelativeScale3D(FVector(1+Windup*.29f+Recoil*.13f));
 }
 B.Lift=Flying?(B.Type==3?95:78)+FMath::Sin(Age*3.4f+B.Phase*.15f)*24+Thrust:B.Sight.Body.Air;
 if(Flying&&B.Maneuver.Enabled)B.Lift+=FMath::Sin(B.Maneuver.Elapsed*1.63f+B.Maneuver.Style)*38.f;
 const float Bob=FMath::Abs(Swing)*.15f+FMath::Sin(Age*3+B.Phase)*1.3f;
 float Lean=-6*Move+6*Recoil+Windup*12-HitPhase*15;
 if(B.Dash>0) Lean=-36;
 if(B.Stun>0)Lean=-31+FMath::Sin(Age*54)*4;
 // A conductor's restorative cast follows its actual patient. Visibility
 // and target ownership are still resolved by the combat branch on release.
 if(B.Type==10&&B.Sight.Mount.Armed){
  auto& Arm=B.Sight;
  if(B.Wind>0&&Age>=Arm.NextLook){
   const auto* Mate=FluxContact::Patient(this,B);
   Arm.Aiding=Mate!=nullptr;
   if(Mate)Arm.Patient=Mate->At(110);
   Arm.NextLook=Age+.135f;
  }else if(B.Wind<=0&&B.Strike<=0){Arm.Aiding=false;Arm.NextLook=0;}
 }
 const bool HeldShot=B.Sight.Mount.Armed&&RivetArms::Shooter(B.Type)&&B.Strike>.2f;
 FVector Delta=(B.Sight.Aiding?B.Sight.Patient:B.Wind>0||B.Dash>0||HeldShot?B.Lock:AimAt)-B.Pos;
 B.Turn=FMath::FixedTurn(B.Turn,float(Delta.Rotation().Yaw),Dt*370);
 if(B.Sight.Tier!=INDEX_NONE&&B.Type>2&&IsValid(B.Actor)){
  // Preserve variant trails. Apply after AnimateExtra so the old Wasp spin
  // does not override the new paired nacelles.
  AnimateExtra(B,Dt,Windup,Recoil,HitPhase);
  SightlineVisual::SlipPose(Nav,B,Dt,Age,AimAt);
  return;
 }
 if(StormWarden::Pose(*this,B,Dt,Windup,HitPhase,Move,BankAngle))return;
 B.Actor->SetActorLocationAndRotation(B.At(85)+FVector(0,0,Bob-7*HitPhase),FRotator(Lean,B.Turn,Swing*.11+BankAngle));
 for(int I=0;I<4;I++){
  const int Side=I%2?1:-1;
  float Pitch=Side*Swing*(I>=2?-1:1);
  float Yaw=0,Angle=0;
  if(I>=2){
   Pitch+=Windup*93+HitPhase*39;
   if(B.Type==1||B.Type==6)Pitch=55+Windup*22+HitPhase*17;
   Angle=-Side*(6+Windup*22);
   if(B.Type==5)Pitch=Windup*49+HitPhase*25;
   if(B.Type==4){Pitch+=36;Yaw=Side*(20-40*HitPhase);}
   if(B.Type==11)Pitch=42+FMath::Sin(Age*5+Side)*24+Windup*45;
   if(B.Type==12||B.Type==14)Angle=-Side*(22+Windup*52+FMath::Sin(Age*3)*10);
   if(B.Type==9)Yaw=Side*(32-95*HitPhase);
   if(B.Type==7)Pitch=48+Windup*27;
   if(B.Type==3||B.Type==8){Pitch=0;Yaw=Side*Age*840;Angle=0;}
  }else if(Flying){
   Pitch=-17+FMath::Sin(Age*4)*6-Move*16+Windup*24;
   Angle=-BankAngle*.74f+Side*Windup*16;
  }
  if(I<2&&!Flying){
   const float Rise=FluxTactics::StepLift(Side*FMath::Cos(B.Phase),Move);
   const float Cross=B.Strafe*Side*WalkPhase;
   Pitch*=1-.61f*FMath::Abs(B.Strafe);
   Angle=Cross*12-BankAngle;
   B.Limb[I]->SetRelativeLocation(FVector(-Rise*5,Side*17+Cross*3,15*Rise-Bob/B.Scale));
  }
  B.Limb[I]->SetRelativeRotation(FRotator(Pitch,Yaw,Angle));
 }
 AnimateExtra(B,Dt,Windup,Recoil,HitPhase);
 // Override even signature poses while disabled, without freezing rotors.
 if(B.Stun>0&&B.Type!=3&&B.Type!=8&&B.Type!=20){
  float Fold=FluxTactics::Smooth(B.Stun*4);
  for(int I=2;I<4;I++){
   const FRotator Limp(-21+4*FMath::Sin(Age*32+I),0,(I==2?1:-1)*14);
   B.Limb[I]->SetRelativeRotation(FQuat::Slerp(B.Limb[I]->GetRelativeRotation().Quaternion(),Limp.Quaternion(),Fold));
  }
 }
}
void AField::UpdateEnemies(float Dt){
#if !UE_BUILD_SHIPPING
 const double TrialStart=(Test&&TrialMode)?FPlatformTime::Seconds():0.;
#endif
 const auto* Frost=FluxWinter(GetWorld());
 const auto* Junction=Crossrail::Find(GetWorld());
 const FVector Here=GetActorLocation();
 Flow-=Dt;if(Flow<=0){Nav.Update(Here);Flow=.2f;}
 Spawn-=Dt;
 if(!Lifeline.Active()&&!Pursuers.Stop(*this,Dt)&&!Swarm.Step(*this,Dt)){
 auto& Siege=Opening.Siege;
 if(HP>0&&BossPending&&Siege.Advance(P->Wave,Left,Bots.Num())){
  Opening.Active=false;
  Left=Siege.Count;Spawn=4.5f;
  HP=FMath::Min(P->MaxHP(),HP+.15f*P->MaxHP());
  Message(FString::Printf(TEXT("WAVE %d / %d   /   REGROUP   +15%% HEALTH"),Siege.Round,Siege.Total),10);
 }
 if(!Siege.More()&&FluxContact::Due(BossPending,Left,Bots.Num())){
  if(Convoy.Offered)Caravan::Intro(*this);
  BossPending=false;Left=FluxSiege::Arrival(HasBoss&&Siege.Total,P->Wave);AddBot(BossType);
  if(HasBoss&&Siege.Total)Spawn=2.5f;
  Message(FString(TEXT("BOSS INBOUND   /   "))+Highcourt::Name(*this),16);
 }
 const int32 Capacity=Opening.Active?FOpeningRanks::Cap(P->Wave):FMath::Min(18,6+P->Wave);
 if(Left>0&&Spawn<=0&&Bots.Num()<Capacity){
  if(Opening.Active)Opening.Add(*this);
  else{
   AddBot();Spawn=HasBoss&&Bots.ContainsByPredicate([](const FHostile& B){return B.Boss();})?2.6f:FMath::Max(.36f,1.34f-P->Wave*.055f);
   if(BossPending&&Siege.Round>1){
    Spawn=FluxSiege::Delay(Siege.Count-Left);
    if(FluxStandards::Enabled(*this))Spawn*=FluxStandards::Rally(P->Wave,Siege.Round,false);
   }
   else if(Left>0&&!HasBoss)Spawn=Orders.State.NextArrival(Spawn);
  }
 }
 }
 // Decide using one snapshot before moving anyone. Attack arbitration is
 // oldest-ready first, so swap-removal and fast variants cannot monopolise it.
 using namespace FluxTactics;
 SightlineVisual::Balance(*this,Dt);
 Squad.Begin(*this,Dt);
 Orders.Tick(*this,Dt);
 SupportLine.Tick(*this,Dt);
 Packs.Think(*this,Dt);
 FPressure Budget;
 Blindside::FWindow RearWindow;
 const bool WatchRear=Blindside::Eligible(Trek.Mode(*this),HasBoss,Trek.Pending||Foundry.Heat.Work()||Redoubt.Active());
 const FVector Facing=(WatchRear||EnemyMotion.Active)?GetControlRotation().Vector():FVector::ZeroVector;
 const auto ProfileOf=[](const FHostile& Enemy){
  if(Enemy.Maneuver.Custom())return FluxLife::Profile(Enemy.Maneuver.Kind,Enemy.Maneuver.Fold);
  if(Enemy.Giant){
   const auto K=Enemy.Giant->Drive.Kind;
   return FProfile{ConvoyGiants::Reach(K),ConvoyGiants::Pace(K),ERole::Gunner};
  }
  if(Enemy.Shell){
   const int K=Enemy.Shell->State.Family;
   return FProfile{ShellBeasts::Range(K),ShellBeasts::Pace(K),K==ShellBeasts::KilnCrab?ERole::Gunner:ERole::Skirmisher};
  }
  if(Enemy.Chorus)return Enemy.Type?FProfile{1970.f,276.f,ERole::Skirmisher}:FProfile{458.f,327.f,ERole::Lancer};
  if(Enemy.Court.Kind){
   const auto K=Enemy.Court.Kind;
   return FProfile{FoldedCourt::Reach(K),Profiles[Enemy.Type].Speed,
     K==FoldedCourt::Riftclaw?ERole::Brawler:K==FoldedCourt::Veilmoth?ERole::Skirmisher:ERole::Gunner};
  }
  if(Enemy.Caravan.Kind){auto LaneProfile=Profiles[Enemy.Type];LaneProfile.Reach=Caravan::Reach(Enemy.Caravan.Kind);return LaneProfile;}
  if(!Enemy.Patrol.Kind)return Profiles[Enemy.Type];
  return FProfile{Enemy.Patrol.Kind==Vanguard::Zenith?1460.f:1750.f,
    Profiles[Enemy.Type].Speed,ERole::Gunner};
 };
 int Balance=0;
 for(const FHostile& B:Bots)Balance+=B.Lane;
 struct FTurn {int Index;bool Sight;bool Healing;bool Rear;float Priority;};
 TArray<FTurn,TInlineAllocator<20>> Order;
 for(int I=0;I<Bots.Num();I++){
  FHostile& B=Bots[I];
  const auto Profile=ProfileOf(B);
  if(Redoubt.Active()&&B.Breach.Heading()&&Redoubt.March(*this,B,Dt))continue;
  if(B.Pursuit.Kind){
   Pursuers.Tick(*this,B,Dt);
   if(B.Wind>0||B.Pursuit.Rush>0){
    Squad.BeginTell(*this,B);
    Budget.Reserve(ERole::Gunner,0.f);
    Budget.Reserve(ERole::Lancer,0.f);
   }
   continue;
  }
  if(B.Diadem){
   Highcourt::Advance(*this,B,Dt);
   if(Highcourt::Exclusive(B))Budget.Reserve(Profile.Role,0.f);
  }
  if(B.CrownFight){
   // The duel owns facing, phase transitions and attack timers. Reserve
   // hostile pressure for its live tells before admitting ordinary enemies.
   SummitCombat::Advance(*this,B,Dt);
   if(B.Diadem)Highcourt::Pose(*this,B);
   if(B.CrownTell||B.CrownFight->Beat.Live())Budget.Reserve(Profile.Role,B.WindMax-B.Wind);
   continue;
  }
  if(!B.Lane){
   B.Lane=AssignLane(Balance,B.Phase);
   Balance+=B.Lane;
  }
  B.EvadeTime-=Dt;
  if(B.Chorus)OpalCourt::Advance(*this,B,Dt);
  if(B.Court.Kind)FoldedCourt::Step(*this,B,Dt);
  if(B.Caravan.Kind)Caravan::Step(*this,B,Dt);
  if(B.Shell)ShellBeasts::Prepare(*this,B,Dt);
  if(B.Giant)ConvoyGiants::Update(*this,B,Dt);
  if(B.Patrol.Kind)Vanguard::Pre(*this,B,Dt);
  if(B.Mael)Maelstrom::Update(*this,B,Dt);
  if(B.Beacon)TitanBeam::Update(*this,B,Dt);
  if(B.Chimes||B.Bloom){
   if(B.Bloom)Rootwake::Change(*this,B);else Carillon::Change(*this,B);
   if(B.Stun>0&&B.Wind>0){B.Wind=B.Readiness=0;B.Attack=FMath::Max(B.Attack,B.Stun+.37f);}
  }
  if(B.Ambush)BreakshoreSignals::Step(*this,B);
  if(B.WarningVoice.IsValid()&&(B.Stun>0||B.Wind<=0))StormWarden::Silence(B);
  if(B.Exposure>0){
   B.Exposure-=Dt;
   if(B.Exposure<=0&&B.Type==24){B.Armor=1;Burst(B.At(108),12);}
  }
  if(B.Maneuver.Enabled&&B.RearTell&&B.Wind<=0&&B.Dash<=0&&!B.Maneuver.Busy())B.RearTell=false;
  B.Flash-=Dt;B.Stun-=Dt;B.Attack-=Dt*Calling.Pace(B)*(B.Variant==2?1.42f:1);B.Strike-=Dt;
  FluxLife::Plan(*this,B,Dt);
  if(Lifeline.Active()&&Lifeline.Engage(*this,B,Dt))continue;
  const bool Idle=!FluxLife::Deploying(B)&&!B.Maneuver.Busy()&&B.Maneuver.Grace<=0&&B.Maneuver.Recovery<=0&&B.Dash<=0&&B.Wind<=0&&B.Stun<=0&&B.Patrol.Life<=0;
  const bool ContactRole=Profile.Role==ERole::Brawler||Profile.Role==ERole::Lancer;
  const bool CanCommit=!ContactRole||Nav.Spans.IsEmpty()||!Idle||FVector::DistSquared2D(B.Pos,Here)>FMath::Square(Profile.Reach)||FluxContact::GroundPath(this,B.Pos,Here);
  const FVector Sensor=(B.Island||B.Maneuver.Custom()||B.Giant||B.Shell||Wildhunt::New(B.Type))?Wildhunt::Aim(B):B.At(115);
  const bool Sight=!Calling.Hidden()&&Idle&&CanCommit&&FVector::DistSquared2D(B.Pos,Here)<FMath::Square(Profile.Reach)&&
    FluxContact::Path(this,Sensor,P->JourneyId==FluxJourney::Outlands?Outlands.RangedTarget(*this,B,Here):Here);
  const bool Healing=Idle&&!B.Patrol.Kind&&B.Type==10&&B.Attack<=0&&FluxContact::Patient(this,B)!=nullptr;
  // A wounded scout breaks away from a held sightline, with a per-unit recovery.
  if(Sight&&Profile.Role==ERole::Skirmisher&&Aim>.55f&&B.EvadeTime<-2.6f&&B.Flash>0&&
   (GetControlRotation().Vector()|(Sensor-Here).GetSafeNormal())>.965){
    B.EvadeTime=.39f;B.Attack=FMath::Max(B.Attack,.47f);B.Lane=-B.Lane;
  }
  const bool Permitted=Doorways.Observe(*this,B,Idle,Sight,Dt);
  B.Readiness=(Sight||Healing)&&Permitted&&B.Attack<=0&&!Packs.Holds(B,Age)?B.Readiness+Dt:0;
  if(B.Stun<=0&&(B.Wind>0||B.Dash>0||B.Patrol.Life>0))
   Budget.Reserve(Profile.Role,B.Wind>0?B.WindMax-B.Wind:1);
  if(WatchRear||EnemyMotion.Active)RearWindow.Observe(B.RearTell,B.Wind,B.Dash);
  const double Bearing=Facing.X*(B.Pos.X-Here.X)+Facing.Y*(B.Pos.Y-Here.Y);
  const bool Rear=B.Readiness>0&&((B.Maneuver.Enabled&&Bearing<0)||(WatchRear&&((B.Giant||B.Shell||B.Caravan.Kind||B.Court.Kind)?Blindside::Behind(Bearing):Blindside::Candidate(B.Type,Bearing,
      B.Chorus.IsValid()||B.Patrol.Kind||Orders.Slot(B)>=0))));
  Order.Add({I,Sight,Healing,Rear,B.Readiness});
 }
 Order.Sort([](const FTurn& A,const FTurn& B){
  return A.Priority==B.Priority?A.Index<B.Index:A.Priority>B.Priority;
 });
 for(const FTurn& Turn:Order){
  FHostile& B=Bots[Turn.Index];
  const auto Profile=ProfileOf(B);
  const FVector Start=B.Pos;
  const float Distance=FVector::Dist2D(Start,Here);
  const FVector Forward=(Here-Start).GetSafeNormal2D();
  const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
  bool Pursuing=false;
  // A transforming machine has planted its feet. Treat this as a
  // deliberate stop so pursuit recovery cannot cancel its unfold.
  const bool Maneuvering=FluxLife::Deploying(B)||FluxLife::Move(*this,B,Dt);
  if(!Maneuvering&&B.Stun<=0){
   if(B.Chorus&&B.Dash>0){
    OpalCourt::Pounce(*this,B,Dt);
   }else if(B.Patrol.Kind&&(B.Patrol.Telling||B.Patrol.Life>0)){
    Vanguard::Step(*this,B,Dt);
   }else if(B.Dash>0){
    const float Travel=FMath::Min(B.Dash,Dt);
    B.Dash-=Dt;
    FVector Step=(B.Lock-B.Pos).GetSafeNormal2D()*FMath::Min(1950.f*Travel,float(FVector::Dist2D(B.Pos,B.Lock)));
    if(FluxContact::ClearStep(Nav,B.Pos,Step)&&FluxContact::GroundPath(this,B.Pos,B.Pos+Step))B.Pos=Nav.OnFloor(B.Pos+Step);
    else B.Dash=0;
    const FVector Nearest=FMath::ClosestPointOnSegment(Here,Start,B.Pos);
    if(FVector::Dist2D(Nearest,Here)<145&&FluxContact::MeleePath(this,B,Here)){TakeHit(B.Type==25?23:17,B.Principal(),{ImpactCue::EKind::Charge,Start-Here});B.Dash=0;}
    if(B.Type==25&&B.Dash<=0){
     B.Exposure=2.45f;B.Attack=2.63f;B.Strike=.32f;
     Burst(B.At(85),19);Flare(B.At(132),FLinearColor(2.74f,.71f,.22f),205,.32f,1,1.82f);
     Message(TEXT("SHELL OPEN    /    STRIKE THE CORE"),29);
    }
   }else if(B.Wind>0){
    if(B.Bloom)Rootwake::Track(*this,B);
    if(B.Chimes)Carillon::Track(*this,B);
    if(Squad.Track(*this,B,Dt)){
     const float Before=B.Wind;
     B.Wind-=Dt;
     if(B.Wind<=0){
      if(Orders.Release(*this,B)&&Doorways.Release(*this,B)&&SupportLine.Release(*this,B))EnemyAttack(B);
      if(B.Ambush)BreakshoreSignals::Drop(B);
     }
     else if(B.Maneuver.Custom())FluxLife::AimLine(*this,B,Before);
     else if(B.Court.Kind)FoldedCourt::Cue(*this,B,Before);
     else if(B.Caravan.Kind)Caravan::Cue(*this,B,Before);
     else if(!B.Giant&&!B.Shell&&!B.Mael&&!B.Beacon&&!B.Chimes&&!B.Bloom&&!Wildhunt::New(B.Type)&&B.Type!=DriftOrrery::Type)FluxContact::Tell(this,B,Before);
    }else if(Wildhunt::New(B.Type)){
     // If the muzzle became obstructed, try a new lateral lane before reacquiring.
     B.EvadeTime=.44f;B.Lane=-B.Lane;
     StormWarden::Silence(B);
    }
   }else if(B.Readiness>0&&Budget.Available(Profile.Role,P->Wave)&&RearWindow.Allows(Turn.Rear,SinceHit)&&Squad.CanStart(*this,B)&&Doorways.Free(B,Age)&&
      (B.Court.Kind?FoldedCourt::MayTell(*this,B):B.Caravan.Kind?Caravan::MayTell(*this,B):B.Patrol.Kind?Vanguard::Permit(*this,B):SupportLine.Allow(*this,B)&&Orders.TryTell(*this,B))){
    if(B.Patrol.Kind){
     Vanguard::Begin(*this,B);
     Doorways.Commit(*this,B);
     Squad.BeginTell(*this,B);
     Budget.Reserve(Profile.Role,0);
     B.Readiness=0;
     Anim(B,Dt,0);
     continue;
    }
    FVector Offset=GetVelocity().GetClampedToMaxSize2D(640)*Lead(B.Type,Distance);
    Offset.Z=0;
    const FVector AimMark=P->JourneyId==FluxJourney::Outlands?Outlands.RangedTarget(*this,B,Here):Here;
    B.Lock=AimMark+Offset;
    B.Lock.Z+=Highline::Floor(Nav.Spans,B.Lock)-Highline::Floor(Nav.Spans,Here);
    if(!Offset.IsNearlyZero()&&!FluxContact::Path(this,B.At(128),B.Lock))B.Lock=AimMark;
    if(B.Type==25&&B.Pattern%3==0)B.WarningVoice=FluxSound(GetWorld(),28);
    if(B.Type==26)B.WarningVoice=FluxSound(GetWorld(),30);
    if(B.Type==Wildhunt::Sentry)B.WarningVoice=FluxSound(GetWorld(),47);
    B.Discharges=0;
    if(B.Maneuver.Custom())FluxLife::Tell(*this,B);
    else if(B.Chorus)OpalCourt::Raise(*this,B);else B.WindMax=B.Wind=Warning(B.Type);
    if(Firefly.Active())Firefly.Consider(*this,B);
    else Paths.Action.Distract(*this,B);
    SupportLine.Begin(*this,B);
    B.RearTell=Turn.Rear;
    if(B.RearTell)B.Wind=B.WindMax=RearWindow.Start(B.Type,B.Maneuver.Enabled?FMath::Max(.91f,B.WindMax):B.WindMax);
    if(B.Court.Kind)FoldedCourt::Start(*this,B);
    if(B.Caravan.Kind)Caravan::Start(*this,B);
    if(B.Shell)ShellBeasts::Tell(*this,B);
    if(B.Giant)ConvoyGiants::Begin(*this,B);
    if(B.Type==17||B.Type==18)BreakshoreSignals::Begin(*this,B);
    Doorways.Commit(*this,B);
    Squad.BeginTell(*this,B);
    if(B.Mael)Maelstrom::Wind(*this,B);
    if(B.Beacon)TitanBeam::Wind(*this,B);
    if(B.Bloom)Rootwake::Wind(*this,B);
    if(B.Chimes)Carillon::Wind(*this,B);
    if(B.Island)IsleRun.WindUp(*this,B);
    if(B.Type==DriftOrrery::Type)Meridian.Wind(*this,B);
    Budget.Reserve(Profile.Role,0);
    B.Readiness=0;
    if(!B.Maneuver.Custom()&&!B.Court.Kind&&!B.Caravan.Kind&&!B.Giant&&!B.Shell&&!B.Mael&&!B.Beacon&&!B.Chimes&&!B.Bloom&&!Wildhunt::New(B.Type)&&B.Type!=DriftOrrery::Type)FluxContact::Tell(this,B,B.WindMax);
   }else if(B.Strike<.12f&&(!B.Mael||B.Surge.Travel<=0)&&!Meridian.Sweeping(B)&&(!B.Beacon||B.Beacon->Burn<=0)){
    Pursuing=!Turn.Sight&&!Turn.Healing;
    FMove FireStep=Reposition(Profile.Role,Distance/Profile.Reach,B.Lane,B.Pattern);
    if(B.EvadeTime>0)FireStep={-.34f,float(B.Lane),1.4f};
    if(B.Type==25&&B.Exposure<=0)FireStep={Distance>800?.55f:0.f,0,.77f};
    if(B.Shell)FireStep=B.Shell->State.Family==ShellBeasts::KilnCrab?
     FMove{Distance>1000?.48f:Distance<550?-.36f:0.f,.16f*B.Lane,.62f}:
     FMove{Distance<960?-.52f:Distance>1670?.32f:0.f,.78f*B.Lane,.94f};
    if(B.Shell&&B.Shell->Vow){
     const auto VowStep=SaltVow::Footwork(B.Shell->State.Family,float(Distance),B.Lane,B.Pattern,B.Shell->State.Open>0);
     FireStep={VowStep.Along,VowStep.Side,VowStep.Pace};
     if(B.Shell->State.Open>0){Pursuing=false;FireStep={0,0,0};}
    }
    if(B.Giant)FireStep=B.Giant->Drive.Kind==ConvoyGiants::EKind::Ferry?
     FMove{Distance<660?-.26f:Distance>1220?.41f:0.f,.28f*B.Lane,.67f}:
     FMove{Distance<920?-.42f:Distance>1610?.36f:0.f,.73f*B.Lane,.93f};
    if(B.Giant&&B.Giant->Davit){
     const bool Crane=B.Giant->Drive.Kind==ConvoyGiants::EKind::Chainwright;
     FireStep=Crane?FMove{Distance<721?-.35f:Distance>1370?.56f:0.f,.14f*B.Lane,.72f}:
       FMove{Distance<1078?-.52f:Distance>1770?.43f:0.f,.66f*B.Lane,.85f};
     if(B.Giant->Drive.Live||B.Giant->Drive.Exposed>0){Pursuing=false;FireStep={0,0,0};}
    }
    if(B.Giant&&B.Giant->Drive.Kind==ConvoyGiants::EKind::Marshal){
     FireStep={Distance<805?-.55f:Distance>1580?.56f:0.f,(B.Giant->Drive.Phase==2?.64f:.34f)*B.Lane,.81f};
     if(B.Giant->Drive.Exposed>0){Pursuing=false;FireStep={0,0,0};}
    }
    if(B.Bloom){
     FireStep={Distance<904?-.56f:Distance>1780?.51f:.04f,B.Pattern%2?.44f:-.44f,.68f};
     if(B.Bloom->Age<Rootwake::Intro||B.Exposure>0){Pursuing=false;FireStep={0,0,0};}
    }
    if(B.Chimes){
     FireStep={Distance<835?-.52f:Distance>1710?.43f:0.f,B.Pattern%2?.54f:-.54f,.69f};
     if(B.Chimes->Age<Carillon::Intro||B.Exposure>0){Pursuing=false;FireStep={0,0,0};}
    }
    if(B.Type==DriftOrrery::Type)FireStep={Distance<895?-.58f:Distance>1750?.53f:0.f,B.Pattern%2?.62f:-.62f,.74f};
    if(B.Mael){
     FireStep={Distance<785?-.60f:Distance>1480?.51f:0.f,B.Pattern%2?.46f:-.46f,.74f};
     if(B.Surge.Open>0){Pursuing=false;FireStep={0,0,0};}
    }
    if(B.Type==26)FireStep={Distance<940?-.58f:Distance>1800?.33f:0.f,B.Pattern%2?.8f:-.8f,.81f};
    if(B.Type==23)FireStep={Distance<820?-.64f:0.f,B.Pattern%2?.96f:-.96f,.73f};
    if(B.Type==24&&B.Exposure<=0)FireStep={Distance>510?.64f:0.f,0,.73f};
    if(!B.Maneuver.Custom()&&B.Type==15&&B.Guard>0){
     for(auto& Ally:Bots)if(Ally.Boss()&&FVector::DistSquared2D(B.Pos,Ally.Pos)<1250.*1250.){
      FVector Cover=Ally.Pos+(Here-Ally.Pos).GetSafeNormal2D()*330;
      FVector ToCover=(Cover-B.Pos).GetSafeNormal2D();
      FireStep={float(ToCover|Forward),float(ToCover|Right),FVector::Dist2D(Cover,B.Pos)>64?1.2f:0.f};break;
     }
    }
    float Rate=Pursuing?1:FireStep.Pace;
    FVector Assigned=FVector::ZeroVector;
    const bool Ordered=Orders.Route(*this,B,Assigned,Rate);
    const bool Raider=!Ordered&&Foundry.Heat.Work()&&Foundry.Route(*this,B,Assigned,Rate);
    // Preserve explicit objective orders. For a pursuit between levels,
    // ignore planar peeks and flanks until back in the same aisle.
    const bool Transfer=Pursuing&&Nav.Layered()&&FMath::Abs(Nav.OnFloor(Here).Z-B.Pos.Z)>83.;
    const bool TakingCover=!Ordered&&!Raider&&!Transfer&&Doorways.Move(*this,B,Assigned,Rate);
    const bool Yielding=!Ordered&&!Raider&&!TakingCover&&!Transfer&&SupportLine.Post(*this,B,Assigned,Rate);
    const bool Splitting=!Ordered&&!Raider&&!Transfer&&!TakingCover&&!Yielding&&Packs.Route(*this,B,Assigned,Rate);
    if(Ordered||Raider||TakingCover||Yielding||Splitting)Pursuing=false;
    if(B.Guard>0)Rate*=.4f;
    if(Highcourt::Exclusive(B))Rate*=.14f;
    if(Junction)Rate*=Junction->Run.Pace(B.Boss(),B.Pos.X,B.Pos.Y,B.Pos.Z,Age);
    if(Rate>0){
     FVector Route=(Ordered||Raider||TakingCover||Yielding||Splitting)?Assigned:Transfer?Nav.Direction(B.Pos):Squad.Steer(*this,B,Pursuing?Nav.Direction(B.Pos):Forward*FireStep.Advance+Right*FireStep.Side,Dt);
     if(!Ordered&&!Raider&&!TakingCover&&!Yielding&&!Splitting&&!Transfer)FluxLife::Steer(*this,B,Pursuing,Route,Rate);
     if(!Ordered&&!Raider&&!Transfer&&P->JourneyId==FluxJourney::Outlands)Outlands.Steer(*this,B,Pursuing,Route,Rate);
     FVector D=Route;
     const bool ThroughDoor=Pursuing&&(Transfer||B.Door.Narrowing);
     if(Pursuing&&!ThroughDoor&&B.Blocked<.45f&&FVector::DotProduct(Forward,Route)>.91){
      const float Offset=Flank(Profile.Role,Distance)*B.Lane;
      if(Offset!=0&&FluxContact::ClearStep(Nav,B.Pos,(Route+Right*Offset)*120))D+=Right*Offset;
     }
     if(!TakingCover&&B.Blocked<.65f){
      for(const auto& Other:Bots)if(&Other!=&B){
       const FVector Gap=B.Pos-Other.Pos;
       if(Nav.Layered()&&FMath::Abs(Gap.Z)>168.)continue;
       float Repel=Spacing(B.Scale,Other.Scale,Gap.Size2D());
       if(ThroughDoor)Repel*=DoorPlay::PassageWeight(true,float(Gap.Size2D()));
       if(Repel>0)D+=(Gap.IsNearlyZero()?Right*B.Lane:Gap.GetSafeNormal2D())*Repel;
      }
     }
     const float Ground=(Frost?Frost->EnemyRate(GetWorld(),B):1.f)*(B.Disrupt>0?.52f:1.f);
     const float Pace=Rate*Calling.Pace(B)*Stitch.Pace(*this,B,Ground)*Profile.Speed*(B.Variant==1?1.33f:1)*FMath::Min(1.5f,1+.018f*P->Wave);
     FVector Step=FluxContact::SafeStep(Nav,B.Pos,D,Route.GetSafeNormal2D(),Dt*Pace);
     const bool TestRoom=B.Mael&&!Pursuing&&!Ordered&&!TakingCover&&!Yielding&&!Raider;
     if(TestRoom&&!Maelstrom::CanStrafe(*this,B,Step))Step=FVector::ZeroVector;
     if(!Ordered&&!TakingCover&&!Yielding&&!Pursuing&&!Splitting&&Step.IsNearlyZero()){
      FVector Reverse=Forward*FireStep.Advance-Right*FireStep.Side;
      Step=FluxContact::SafeStep(Nav,B.Pos,Reverse,Reverse.GetSafeNormal2D(),Dt*Pace);
      if(TestRoom&&!Maelstrom::CanStrafe(*this,B,Step))Step=FVector::ZeroVector;
      if(!Step.IsNearlyZero())B.Lane=-B.Lane;
     }
     if(B.Maneuver.MachineRig)Step=Mech::Step(*this,B,Step);
     if((!Ordered||Orders.Safe(*this,B,Step,Dt))&&(!Yielding||SupportLine.Safe(*this,B,Step))){
      if(Ordered&&!Step.IsNearlyZero())++Orders.Moves;
      B.Pos=Nav.OnFloor(B.Pos+Step);
     }
    }
   }
  }
  // Do not treat sentry duty or a cornered marksman as a failed chase.
  // Planar range can be zero across two separate floors. Start the
  // same timer for room-bound guards even with classic tactics.
  const bool SameRoomRecovery=Doorways.Active||(Dungeon.Active()&&B.VaultGuard>=0)||StageRecovery::Staged(*this);
  if(Pursuing && (Distance>330||SameRoomRecovery) && FVector::DistSquared2D(B.Prev,B.Pos)<80.*80.)B.Blocked+=Dt;
  else {B.Blocked=0;B.Prev=B.Pos;}
  if(SameRoomRecovery)Doorways.Recover(*this,B,Dt);
  else if(B.Blocked>2.5f){
   // Screen the fallback from the player. Never warp into melee range.
   for(int Attempt=0;Attempt<12;Attempt++){
    const FVector Candidate=FluxSpawn(GetWorld(),Dice.RandRange(0,23));
    if(!Nav.Walkable(Candidate)||FVector::DistSquared2D(Candidate,Here)<1800.*1800.)continue;
    if(B.Maneuver.MachineRig&&!Mech::Room(*this,B,Nav.OnFloor(Candidate)))continue;
    if(Attempt<8&&FluxContact::Path(this,Candidate+FVector(0,0,110),Here))continue;
    B.Prev=B.Pos=Nav.OnFloor(Candidate);B.Attack=.85f;
    break;
   }
   B.Blocked=0;
  }
  const FVector Travelled=B.Pos-Start;
  const bool Ordinary=Dt>0&&Travelled.Size2D()<=Dt*950;
  const float Pace=Ordinary?float(Travelled.Size2D()/Dt):0.f;
  float Lateral=Ordinary?FMath::Clamp(float((Travelled|Right)/(Dt*260)),-1.f,1.f):0.f;
  B.Strafe=FMath::FInterpTo(B.Strafe,Lateral,Dt,9);
  if(B.Mael)Maelstrom::Fit(*this,B,Dt);
  Anim(B,Dt,Pace);
  if(B.Diadem)Highcourt::Pose(*this,B);
  if(B.Maneuver.Standard)FluxStandards::Step(*this,B,Dt);
 }
 BreakshoreReads::Present(*this);
#if !UE_BUILD_SHIPPING
 if(TrialStart>0){
  const double Micros=(FPlatformTime::Seconds()-TrialStart)*1000000.;
  ++Doorways.Samples;Doorways.TotalUs+=Micros;
  Doorways.PeakUs=FMath::Max(Doorways.PeakUs,Micros);
 }
#endif
}
void AField::Simulate(float Dt){
 if(Proof.Active)Proof.Current.Step(Dt);
 Lantern.Clock(Dt);
 // Process delayed arcs after the previous damage batch released every target.
 Brands.Resolve(*this,Dt);
 Opening.Pressure.Tick(*this,Dt);
 SpecialFX(Dt);Age+=Dt;SinceHit+=Dt;Relay-=Dt;HuntImpact=FMath::Max(0.f,HuntImpact-Dt);
 Storm-=Dt;
 if(Anomaly==2&&Storm<=0&&!Swarm.Resting(*this)){
  Zone(GetActorLocation(),320,17,1.35f);Storm=7;
  FluxSound(GetWorld(),11);
 }
 for(int32 I=Supplies.Num()-1;I>=0;I--){
  auto& S=Supplies[I];
  if(!Slip.Traveling()&&((S.Type==3&&HP<P->MaxHP())||S.Type==4)&&FVector::Dist2D(S.Pos,GetActorLocation())<155&&
     (Nav.Spans.IsEmpty()||FMath::Abs(S.Pos.Z-GetActorLocation().Z)<187))Trigger(I);
 }
 Evade-=Dt; DashCD-=Dt;
 if(Echo>0){Echo-=Dt;if(Echo<=0)Nova(EchoPos,Vault.EchoForce);}
 LineOps.Tick(*this,Dt);
 Vector.Tick(*this,Dt);
 Kiln.Tick(*this,Dt);
 Glass.Tick(*this,Dt);
 Atelier.Tick(*this,Dt);
 Lode.Tick(*this,Dt);
 Brass.Tick(*this,Dt);
 Aurora.Tick(*this,Dt);
 Courier.Tick(*this,Dt);
 if(Proof.Active){Magic.Tick(*this,Dt);if(Proof.PowersActive())Pets.Tick(*this,Dt);UpdateFX(Dt);Ribbons.Frame(*this,Dt);Proof.Tick(*this,Dt);return;}
 if(Aviary.Active()){
  Magic.Tick(*this,Dt);Pets.Tick(*this,Dt);UpdateFX(Dt);Aviary.Flight(*this,Dt);Ribbons.Frame(*this,Dt);
  Aviary.Resolve(*this,Dt);return;
 }
 Glasshouse::Tick(*this,Dt);
 Soundings.Tick(*this,Dt);
 Magic.Tick(*this,Dt);
 Pets.Tick(*this,Dt);
 UpdateFX(Dt);Meridian.Update(*this,Dt);Foundry.Tick(*this,Dt);UpdateEnemies(Dt);
 if(Lifeline.Active()){
  PaintHunt();Ribbons.Frame(*this,Dt);Lifeline.Tick(*this,Dt);return;
 }
 if(Trek.Mode(*this))Trek.Arch.Tick(*this,Dt);
 BossPact.Tick(*this,Dt);PaintHunt();Ribbons.Frame(*this,Dt);
 Cabinet.Tick(*this,Dt);
 Summit.Tick(*this,Dt);
 if(Vigil.Active)Vigil.Tick(*this,Dt);
 if(!Vigil.Active)Rescue.Step(*this,Dt);
 Skiff.Step(*this,Dt);
 Spillway.Tick(*this,Dt);
 // A player can intercept a charge with their body. Resolve the hit
 // before the shared death transition so no extra input frame can heal it.
 const bool GuardingPost=Redoubt.Active();
 const bool FellOutside=GetActorLocation().Z< -300;
 if(GuardingPost&&!FellOutside&&HP>0)Redoubt.Step(*this,Dt);
 if(FellOutside&&HP>0){
  LastImpact={};LastImpact.Kind=ImpactCue::EKind::Fall;LastImpact.Lethal=true;
 }
 if(HP<=0 || FellOutside){Dead=true;Magic.EndPack();if(Redoubt.Active()){Redoubt.Defeat=true;Redoubt.Briefing=true;}if(Passage.Active())Passage.Fail(*this);if(Dungeon.Active())Dungeon.Die(*this);if(Vigil.Active)Vigil.Death(*this);Wait=2.6f;Store();SavePending=false;}
 else if(Outlands.Step(*this,Dt))return;
 else if(GuardingPost)return;
 else if(Passage.Active()){Passage.Step(*this,Dt);return;}
 else if(Opera.Active()){Opera.Step(*this,Dt);return;}
 else if(Estuary.Active()){Estuary.Step(*this,Dt);return;}
 else if(Lantern.Active()){Lantern.Step(*this,Dt);return;}
 else if(Dungeon.Active()){Dungeon.Tick(*this,Dt);return;}
 else if(FluxSiege::Clearable(BossPending,Left,Bots.Num(),Courier.Running())){
  Clear=true;Magic.EndPack();Wait=2.6f;
  if(Summit.Active()){Summit.Finish(*this);return;}
  if(Opening.Giants.Down)ConvoyGiants::Payout(*this);
  if(Opening.Vow.Down)SaltVow::Payout(*this);
  if(FSwarmRun::Active(*this))Swarm.Award(*this);
  const bool ChapterReward=!Practice&&P->Wave%(Trek.Mode(*this)?12:10)==0;
  if(ChapterReward){
   P->GrantAlloy(90);P->AwardMastery(300);
   BossReport=TEXT("CHAPTER   /   +90 ALLOY   +300 WEAPON XP");BossReportTime=2.6f;
  }
  Soundings.Finish(*this);
  Dossier.Resolve(*this);
  Ward.Advance(*this);
  IsleRun.Finish(*this);
  Trek.Finish(*this);
  int32 Reward=P->Advance();
  if(ChapterReward){
   if(Reward>=0)Prize(Reward,GetActorLocation()+FVector(0,0,90));
   Reward=P->RollLoot(true,VaultTrail::ESource::Chapter);
  }
  FinalBounty=P->CloseTempest(Practice);
  FieldPosts.Settle(*this);
  if(Practice)P->Wave=FluxRun::NextBoss(Seed,P->Wave);
  Store();SavePending=false;
  if(Reward>=0)Prize(Reward,GetActorLocation());
  AfterAction.Finish(*this);
 }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxElevationTest,"Flux.Arena.Elevation",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxElevationTest::RunTest(const FString& Parameters)
{
 for(double Z:{0.,26.,52.,78.,104.,114.,172.}){
  FVector Marker(0,0,FluxContact::MarkerHeight(true,Z));
  TestEqual(TEXT("Visible warning above each step"),Marker.Z,Z+6.);
  TestEqual(TEXT("Blast starts outside the step"),FluxContact::ImpactOrigin(Marker).Z,Z+61.);
 }
 return TestEqual(TEXT("Missing floor falls back to the deck"),FluxContact::MarkerHeight(false,900.),6.);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBossGateTest,"Flux.Arena.DistrictBoss",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBossGateTest::RunTest(const FString& Parameters)
{
 for(bool Warden : {false,true}){
  bool Pending=!Warden;
  int Count=Warden?1:0;
  for(int LeftToSpawn : {3,2,1,0}){
   for(int Alive : {4,3,2,1,0}){
    if(!FluxContact::Due(Pending,LeftToSpawn,Alive))continue;
    if(LeftToSpawn!=0||Alive!=2)return TestTrue(TEXT("District boss timing"),false);
    Pending=false;
    ++Count;
   }
  }
  if(!TestEqual(TEXT("Exactly one boss per sector"),Count,1))return false;
 }
 return true;
}
#endif
