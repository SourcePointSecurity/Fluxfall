#include "FieldContacts.h"
#include "BreakshoreFauna.h"
#include "Mech.h"
#include "Field.h"
#include "IronfoldRig.h"
#include "WildsignalRig.h"
#include "AcousticBank.h"
#include "AudioFX.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace FluxContact
{
 bool Path(AField* F,FVector From,FVector To);
 bool GroundPath(AField* F,FVector From,FVector To);
}

namespace FluxLife {
namespace Stage
{
 static FVector Point(const FHostile& B,double X,double Y,double Height)
 {
  return B.At(Height)+FRotator(0,B.Turn,0).RotateVector(FVector(X,Y,0)*B.Scale);
 }
 static float Clearance(AField& F,FVector Base)
 {
  FHitResult Hit;
  const auto Up=FVector::UpVector;
  if(F.GetWorld()->LineTraceSingleByChannel(Hit,Base+Up*21.,Base+Up*560.,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
   return Hit.bStartPenetrating?0.f:float(Hit.ImpactPoint.Z-Base.Z);
  return 560.f;
 }
 static bool CanStand(AField& F,const FHostile& B)
 {
  const double Reach=B.Maneuver.Kind==EKind::Crawler?84.:65.;
  const FVector X=FRotator(0,B.Turn,0).Vector()*Reach*B.Scale;
  const FVector Y=FVector::UpVector^X;
  const float Height=B.Scale*(B.Maneuver.Kind==EKind::Crawler?331.f:217.f);
  for(const auto& D:{FVector::ZeroVector,X,-X,Y,-Y}){
   const auto P=F.Nav.OnFloor(B.Pos+D);
   if(!F.Nav.Walkable(P)||FMath::Abs(B.Pos.Z-P.Z)>48.||Clearance(F,P)<Height)return false;
  }
  return true;
 }
 static void Sound(AField& F,const FHostile& B,int Step)
 {
  const int K=Number(B.Maneuver.Kind);
  const int Id=Step==3?FluxAcoustic::Morph(K):FluxAcoustic::Fauna(K,Step);
  if(Id<0||FVector::DistSquared2D(F.GetActorLocation(),B.Pos)>4650.*4650.)return;
  FluxWorldSound(F.GetWorld(),Id,Step==2?Muzzle(B):Body(B),
    Step==0?(B.Maneuver.Rear?.38f:.25f):Step==1?.42f:Step==2?.44f:.41f,4850.f);
 }
 static bool FX(const AField& F,const FHostile& B)
 {
  return F.Tune[6]>.5f&&F.OutputCab.Applied.Compact==0&&
    FVector::DistSquared(F.GetActorLocation(),B.Pos)<2600.*2600.;
 }
 static bool Passage(AField& F,const FHostile& B,FVector To,float Apex)
 {
  if(FMath::Abs(B.Pos.Z-To.Z)>45.||!F.Nav.Walkable(To)||!FluxContact::GroundPath(&F,B.Pos,To))return false;
  const int N=FMath::Clamp(FMath::CeilToInt(FVector::Dist2D(B.Pos,To)/67.),2,14);
  const float Top=(B.Maneuver.Kind==EKind::Roller?203.f:77.f)*B.Scale;
  const float Side=(B.Maneuver.Kind==EKind::Roller?56.f:30.f)*B.Scale;
  const auto Across=FVector::UpVector^(To-B.Pos).GetSafeNormal2D();
  auto From=B.Pos;
  for(int I=1;I<=N;++I){
   const float P=float(I)/N;
   const auto End=F.Nav.OnFloor(FMath::Lerp(B.Pos,To,P));
   if(!F.Nav.Walkable(End)||!F.Nav.Walkable(End+Across*Side)||!F.Nav.Walkable(End-Across*Side)||
      FMath::Abs(End.Z-From.Z)>25.||Clearance(F,End)<Top+LineMotion::Height(P,Apex)||
      !FluxContact::Path(&F,From+FVector(0,0,43),End+FVector(0,0,43)))return false;
   From=End;
  }
  return true;
 }
}

// Combat sockets follow the same articulated parts as the visible model.
// Slots 1 (torso) and 3 (critical) keep their meaning for all weapon solvers.
FVector Lens(const FHostile& B){if(B.Maneuver.Coastal)return BreakshoreFauna::Lens(B);if(B.Maneuver.MachineRig)return Mech::Lens(B);return B.Walker?Ironfold::Lens(B):Wildsignal::Lens(B);}
FVector Muzzle(const FHostile& B){if(B.Maneuver.Coastal)return BreakshoreFauna::Port(B,0);if(B.Maneuver.MachineRig)return Mech::Muzzle(B);return B.Walker?Ironfold::Muzzle(B):Wildsignal::Muzzle(B);}
FVector Body(const FHostile& B)
{
 if(B.Maneuver.Coastal)return BreakshoreFauna::Body(B);
 if(B.Maneuver.MachineRig)return Mech::Body(B);
 const auto& U=B.Maneuver;
 if(U.Kind==EKind::Skitter)return Stage::Point(B,-5,0,37);
 if(U.Kind==EKind::Dart)return Stage::Point(B,-4,0,85);
 if(U.Kind==EKind::Kite)return B.At(85);
 return Ironfold::Chest(B);
}
int Samples(const FHostile& B){if(B.Maneuver.Coastal)return BreakshoreFauna::Parts;if(B.Maneuver.MachineRig)return Mech::Samples(B);return B.Walker?8:B.Maneuver.Kind==EKind::Skitter?6:7;}
Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
 if(B.Maneuver.Coastal)return BreakshoreFauna::Sample(B,Slot);
 if(B.Maneuver.MachineRig)return Mech::Sample(B,Slot);
 const auto K=B.Maneuver.Kind;
 const float S=B.Scale;
 const float T=LineMotion::Ease(B.Maneuver.Fold);
 if(Slot==3)return {Lens(B),S*(K==EKind::Dart?17.f:K==EKind::Skitter?18.f:K==EKind::Kite?24.f:K==EKind::Crawler?27.f:22.f),true};
 if(Slot==1)return {Body(B),S*(K==EKind::Dart?26.f:K==EKind::Skitter?36.f:K==EKind::Kite?41.f:K==EKind::Crawler?61.f:44.f),false};
 const int Side=Slot%2?1:-1;
 if(Winged(K)){
  const bool Wide=K==EKind::Kite;
  if(Slot==0)return {Stage::Point(B,Wide?-57.:-41.,0,Wide?87.:86.),(Wide?27.f:17.f)*S,false};
  if(Slot==2)return {Stage::Point(B,Wide?-84.:-22.,0,91.),(Wide?19.f:15.f)*S,false};
  const FVector Wing=Wildsignal::Wing(B,Slot==4);
  if(Slot==6)return {Stage::Point(B,Wide?42.:20.,0,79.),(Wide?28.f:19.f)*S,false};
  return {Wing,S*(Wide?32.f:19.f),false};
 }
 if(K==EKind::Skitter){
  if(Slot==0)return {Stage::Point(B,-38,0,37),S*27.f,false};
  if(Slot==2)return {Stage::Point(B,32,0,31),S*22.f,false};
  return {Stage::Point(B,-1,Side*37,25),S*20.f,false};
 }
 const bool Large=K==EKind::Crawler;
 // Sample the shin assembly between the grounded axles and animated hip.
 // The two walkers rise on different curves when the tracks unfold.
 if(Slot==0)return {FMath::Lerp(B.At(Large?45.f:33.f),Ironfold::Pelvis(B),.72),S*(Large?44.f:34.f),false};
 if(Slot==2)return {Stage::Point(B,Large?-46:-17,0,Large?86+T*140:94+T*43),S*(Large?47.f:38.f),false};
 if(Slot<=5)return {Stage::Point(B,Large?-2:0,Side*(Large?58:43),Large?40:34),S*(Large?39.f:29.f),false};
 return {Stage::Point(B,Large?5:18,Side*(Large?54+T*24:53+T*18),Large?99+T*158:82+T*35),S*(Large?36.f:25.f),false};
}
float RoomHeight(const FHostile& B)
{
 if(B.Maneuver.Coastal)return BreakshoreFauna::Height(Number(B.Maneuver.Kind));
 if(B.Maneuver.MachineRig)return Mech::RoomHeight(B);
 switch(B.Maneuver.Kind){
  case EKind::Dart:return 148;
  case EKind::Kite:return 173;
  case EKind::Skitter:return 102;
  case EKind::Crawler:return 180+179*LineMotion::Ease(B.Maneuver.Fold);
  default:return 173+57*LineMotion::Ease(B.Maneuver.Fold);
 }
}
bool Deploying(const FHostile& B)
{
 const auto& U=B.Maneuver;
 return Machine(U.Kind)&&(U.Open?U.Fold<1:U.Fold>0);
}
void Think(AField& F,FHostile& B,float Dt)
{
 if(B.Maneuver.Coastal)return BreakshoreFauna::Think(F,B,Dt);
 if(B.Maneuver.MachineRig)return Mech::Think(F,B,Dt);
 auto& U=B.Maneuver;
 const auto K=U.Kind;
 U.Shot=FMath::Max(0.f,U.Shot-Dt/.34f);
 U.Engage=FMath::Max(0.f,U.Engage-Dt);
 U.HoldOpen=FMath::Max(0.f,U.HoldOpen-Dt);
 U.Scan-=Dt;
 const auto Here=F.GetActorLocation();
 const float Range=FVector::Dist2D(Here,B.Pos);
 if(!U.Shown&&U.Elapsed>=.09f&&F.Ready&&!F.Dead){
  U.Shown=true;Stage::Sound(F,B,0);
 }
 if(B.Wind>0&&(B.Disrupt>0||B.Stun>0)){
  B.Wind=B.Readiness=0;B.RearTell=false;
  B.Attack=FMath::Max(B.Attack,.62f);
 }
 if(U.Busy()||F.Dead||F.Clear)return;
 if(Winged(K)){
  if(U.Scan<=0){
   U.Scan=.10f;
   const auto Ahead=B.Pos+(Here-B.Pos).GetSafeNormal2D()*125.;
   const float Roof=FMath::Min(Stage::Clearance(F,B.Pos),Stage::Clearance(F,Ahead));
   U.Limit=FMath::Max(0.f,Roof-(K==EKind::Kite?148.f:125.f)*B.Scale-18);
  }
  const bool Wide=K==EKind::Kite;
  const float Tip=B.Wind>0?LineMotion::Ease(1.f-B.Wind/B.WindMax):0;
  const float Rhythm=FMath::Sin(U.Elapsed*(Wide?1.49f:2.12f)+U.Style*1.11f);
  const float Press=FMath::Clamp((Range-320.f)/1210.f,0.f,1.f);
  float Want=(Wide?115.f:57.f)+Press*(Wide?94.f:76.f)+Rhythm*(Wide?47.f:39.f);
  Want-=Tip*(Wide?33.f:72.f);
  Want+=U.Shot*(Wide?51.f:72.f);
  if(B.Stun>0||B.Disrupt>0)Want=7;
  U.Altitude=FMath::FInterpTo(U.Altitude,FMath::Clamp(Want,0.f,U.Limit),Dt,5.4f);
  B.Lift=FMath::Min(U.Altitude,U.Limit);
  return;
 }
 if(!Machine(K)||B.Stun>0||B.Disrupt>0)return;
 if(U.Scan<=0){
  U.Scan=.175f;
  U.Limit=Stage::CanStand(F,B)?1.f:0.f;
 }
 const bool Heavy=K==EKind::Crawler;
 if(B.Wind<=0&&B.Strike<=0){
  bool Want=U.Open;
  const bool Sight=Range<(Heavy?1990.f:970.f)&&!F.Calling.Hidden()&&FluxContact::Path(&F,Body(B),Here);
  if(U.Limit<.5f||B.Door.Narrowing||B.Blocked>.48f)Want=false;
  else if(U.Engage<=0&&U.Elapsed>.47f&&Sight&&U.Fold<=0.f)Want=true;
  else if(U.HoldOpen<=0&&U.Fold>=1.f&&(U.Engage>0||!Sight||Range>(Heavy?2200:1180)))Want=false;
  if(Want!=U.Open){
   U.Open=Want;
   ++F.EnemyMotion.Flips;
   U.HoldOpen=Want?Extension(K)+.89f:0;
   Stage::Sound(F,B,3);
   if(Stage::FX(F,B))F.Burst(B.At(38),5,true);
  }
 }
 if(Deploying(B)){
  const float Delta=Dt/Extension(K);
  U.Fold=FMath::Clamp(U.Fold+(U.Open?Delta:-1.18f*Delta),0.f,1.f);
  B.Readiness=0;B.Attack=FMath::Max(B.Attack,.12f);
 }
}
void Follow(const AField& F,const FHostile& B,bool Pursuing,FVector& Heading,float& Rate)
{
 if(B.Maneuver.Coastal)return BreakshoreFauna::Follow(F,B,Pursuing,Heading,Rate);
 if(B.Maneuver.MachineRig)return Mech::Follow(F,B,Pursuing,Heading,Rate);
 const auto& U=B.Maneuver;
 if(Deploying(B)){Rate*=.09f;return;}
 const FVector Gap=F.GetActorLocation()-B.Pos;
 const auto Ahead=Gap.GetSafeNormal2D();
 const auto Side=FVector::UpVector^Ahead;
 const float Distance=Gap.Size2D();
 const bool Close=Lunges(U.Kind);
 if(Distance<220&&Close&&!Pursuing){Rate*=.26f;return;}
 if(U.Recovery>0||B.Blocked>.27f||B.Door.Narrowing||Heading.IsNearlyZero())return;
 const double Changes=FMath::Sin(U.Elapsed*2.15f+U.Style);
 if(Pursuing&&Distance>=670.f){
  const double Sweep=Winged(U.Kind)?.52:U.Kind==EKind::Skitter?.38:.20;
  if(F.Nav.Walkable(B.Pos+(Heading+Side*U.Direction*Sweep).GetSafeNormal2D()*136.))
   Heading+=Side*U.Direction*Sweep*(.8+.2*Changes);
 }else if(!Pursuing&&!Close){
  const float Ideal=U.Kind==EKind::Crawler?1580.f:U.Kind==EKind::Kite?1260.f:912.f;
  const auto Orbit=Ahead*FMath::Clamp((Distance-Ideal)/515.f,-.79f,.96f)+Side*U.Direction*(.7+.29*Changes);
  if(F.Nav.Walkable(B.Pos+Orbit.GetSafeNormal2D()*105.)){
   Heading=Orbit;
   Rate=Machine(U.Kind)?.44f:U.Kind==EKind::Dart?.95f:.72f;
  }
 }
}

namespace Stage
{
 static void Fire(AField& F,FHostile& B,FVector Target,float Speed,float Power,int Hue)
 {
  const FVector A=Muzzle(B);
  if(!FluxContact::Path(&F,Body(B),A)||(A-Target).SizeSquared()<16.)return;
  F.Bolt(A,Target,Speed,Power);
  auto* Orb=F.Bolts.Last().Orb;
  if(Orb&&F.Paints.IsValidIndex(Hue))Orb->SetMaterial(0,F.Paints[Hue]);
  if(Orb)Orb->SetWorldScale3D(FVector(Hue==0?.69:.53,Hue==0?.16:.12,.12));
  F.TraceLight(A,A+(Target-A).GetSafeNormal()*112.,Hue,3,.11f);
  ++F.EnemyMotion.Darts;
 }
 static void Ring(AField& F,FHostile& B,FVector To,float Radius,float Delay,float Power,bool Electric)
 {
  // Raycast to the actual walked surface first. Never place a marker
  // on the other side of a wall or fall through a raised walkway.
  const auto P=F.Nav.OnFloor(To);
  if(!F.Nav.Walkable(P)||!FluxContact::Path(&F,Muzzle(B),P+FVector(0,0,44)))return;
  F.Zone(P+FVector(0,0,39),Radius,Power,Delay);
  auto& Z=F.Zones.Last();Z.Element=Electric?Sunforge::EMark::Storm:Sunforge::EMark::Fire;
  Z.Thunder=true;
  ++F.EnemyMotion.Bombs;
  if(FX(F,B)){
   if(Electric)F.Pyro.Arc(F,Muzzle(B),Z.Pos+FVector(0,0,31),.55f,true);
   else F.Pyro.Fire(F,Z.Pos,Radius*.26f);
  }
 }
 static void Impact(AField& F,FHostile& B,bool Open)
 {
  auto& U=B.Maneuver;
  const bool Claw=U.Kind==EKind::Roller;
  const auto At=B.Pos+FVector(0,0,14);
  const auto Here=F.GetActorLocation();
  const float Range=FVector::Dist2D(Here,At);
  const auto Gap=(Here-At).GetSafeNormal2D();
  const bool Repeat=(B.Pattern&1)==0;
  const auto Ahead=FRotator(0,B.Turn,0).Vector();
  const float Width=Claw?(Repeat?213.f:182.f):155.f;
  // Single damage event on the way down. A backward dodge, a jump or
  // hard cover can evade it even after the pounce has already launched.
  if(Open&&!U.Contact&&Range<Width&&FMath::Abs(Here.Z-At.Z)<(Claw?171.:132.)&&
    (Range<106.||(Ahead|Gap)>.05)&&FluxContact::GroundPath(&F,B.Pos,Here)&&
    FluxContact::Path(&F,At+FVector(0,0,42),Here)){
   F.TakeHit(Claw?(Repeat?19:16):12,false,{ImpactCue::EKind::Melee,B.Pos-Here});U.Contact=true;
  }
  const bool Vivid=FX(F,B);
  F.Flare(At,Claw?FLinearColor(.11f,1.25f,2.4f):FLinearColor(1.9f,.37f,.05f),
   Width*.6f,.22f,1,1.9f,true);
  if(Claw){
   if(Vivid)F.Pyro.Arc(F,At+(FVector::UpVector^Ahead)*113.,At-(FVector::UpVector^Ahead)*113.,.72f);
   for(int I=-1;I<=1;I+=2)F.TraceLight(Lens(B),At+Ahead*71.+(FVector::UpVector^Ahead)*(I*106.),1,3.f,.13f);
  }else if(Open&&Repeat){
   Ring(F,B,B.Pos,138.f,.83f,9.f,false);
  }else if(Vivid)F.Pyro.Fire(F,At,57);
  if(Vivid)F.Burst(At,8,Claw);
  B.Strike=.38f;U.Shot=1;U.Recovery=.28f;U.Alert=.34f;U.Engage=2.02f;U.HoldOpen=.19f;
 }
}

void Tell(AField& F,FHostile& B)
{
 if(B.Maneuver.Coastal)return BreakshoreFauna::Tell(F,B);
 if(B.Maneuver.MachineRig)return Mech::Tell(F,B);
 auto& U=B.Maneuver;
 U.Contact=false;
 B.Discharges=0;
 B.WindMax=B.Wind=Windup(U.Kind,B.Pattern);
 if(Lunges(U.Kind)){
  const auto Here=F.GetActorLocation();
  const auto To=(Here-B.Pos).GetSafeNormal2D();
  const float Range=FVector::Dist2D(Here,B.Pos);
  B.Lock=F.Nav.OnFloor(Range<120?B.Pos:Here-To*92.);
  // This lock is the advertised landing point. We never home onto the
  // player again once the arrow has been painted.
 }else if(U.Kind==EKind::Kite||U.Kind==EKind::Crawler){
  const auto P=F.Nav.OnFloor(B.Lock);
  if(!F.Nav.Walkable(P)||!FluxContact::Path(&F,Muzzle(B),P+FVector(0,0,50)))B.Lock=F.GetActorLocation();
 }
 Stage::Sound(F,B,1);
 AimLine(F,B,B.WindMax+.15f);
}

void AimLine(AField& F,FHostile& B,float Before)
{
 if(B.Maneuver.Coastal)return BreakshoreFauna::AimLine(F,B,Before);
 if(B.Maneuver.MachineRig)return Mech::AimLine(F,B,Before);
 const auto K=B.Maneuver.Kind;
 if(B.Wind<=0||B.Stun>0||B.Disrupt>0)return;
 if(Before<=B.WindMax&&int(Before*7)==int(B.Wind*7))return;
 const bool Vivid=Stage::FX(F,B);
 const bool Ground=Lunges(K);
 const bool Fire=K==EKind::Skitter||K==EKind::Crawler;
 const float T=FMath::Clamp(1.f-B.Wind/B.WindMax,0.f,1.f);
 const int Hue=Fire?0:1;
 const auto A=Muzzle(B);
 const auto Pin=K==EKind::Dart?B.Lock:F.Nav.OnFloor(B.Lock)+FVector(0,0,12);
 const auto Axis=(Pin-A).GetSafeNormal2D();
 const auto Side=FVector::UpVector^Axis;
 // Draw the aim lane only as far as cover. Another wall cannot conceal
 // the enemy while still projecting a full beam through the room.
 if(!FluxContact::Path(&F,A,Pin+FVector(0,0,4)))return;
 if(Ground){
  const auto From=B.Pos+FVector(0,0,10);
  for(int S:{-1,1}){
   F.TraceLight(From+Side*(23*S),Pin+Side*(23*S),Hue,1.6f,.18f);
   F.TraceLight(Pin,Pin-Axis*73.+Side*(62*S),Hue,3,.18f);
  }
 }else if(K==EKind::Dart){
  const auto Direction=(Pin-A).GetSafeNormal();
  F.TraceLight(A,A+Direction*FMath::Min(560.,(A-Pin).Size()*.56),1,1.25f+T,.18f);
 }else{
  const double Radius=115.-T*54.;
  for(int J=0;J<6;++J){
   const FVector P=Axis.RotateAngleAxis(J*60.+23*T,FVector::UpVector)*Radius;
   F.TraceLight(Pin+P,Pin+P.RotateAngleAxis(45.,FVector::UpVector),Hue,2.1f,.18f);
  }
  if(Vivid)F.TraceLight(Pin,Pin+FVector(0,0,54),Hue,2,.15f);
 }
 if(Vivid){
  F.Flare(A,Fire?FLinearColor(1.75f,.52f,.08f):FLinearColor(.13f,.77f,1.76f),22+23*T,.16f,1,1.26f);
  if(Fire)F.Pyro.Fire(F,A,13+T*4,FVector::UpVector,false);
 }
}

void Attack(AField& F,FHostile& B)
{
 if(B.Maneuver.Coastal)return BreakshoreFauna::Attack(F,B);
 if(B.Maneuver.MachineRig)return Mech::Attack(F,B);
 auto& U=B.Maneuver;
 const auto K=U.Kind;
 const bool Alt=bool(B.Pattern%2);
 const FVector M=Muzzle(B);
 B.Attack=Reload(K,B.Pattern);++B.Pattern;
 B.Wind=B.Readiness=0;
 if(B.Stun>0||B.Disrupt>0||!FluxContact::Path(&F,Body(B),M)){
  B.Attack=.58f;return;
 }
 Stage::Sound(F,B,2);
 const auto Axis=(B.Lock-B.Pos).GetSafeNormal2D();
 const auto Side=FVector::UpVector^Axis;
 const auto Here=F.GetActorLocation();
 if(Lunges(K)){
  const float Dist=FVector::Dist2D(B.Pos,B.Lock);
  const float Peak=K==EKind::Skitter?FMath::Clamp(Dist*.26f,58.f,148.f):0.f;
  if(Dist>38&&Dist<860&&Stage::Passage(F,B,B.Lock,Peak)){
   U.Move=EMove::Bound;U.Goal=B.Lock;U.From=B.Pos;U.Apex=Peak;
   U.Run=U.Delay=0;
   U.Timer=K==EKind::Skitter?FMath::Sqrt(8.f*Peak/1890.f):FMath::Max(.24f,Dist/1180.f);
   B.Dash=U.Timer;B.Attack+=U.Timer;U.Contact=false;
   ++F.EnemyMotion.Bounds;
  }else{
   const bool Clear=Dist<=40&&FluxContact::GroundPath(&F,B.Pos,Here);
   Stage::Impact(F,B,Clear);
   if(!Clear)B.Attack=.69f;
  }
  return;
 }
 B.Strike=.34f;U.Shot=1;
 if(K==EKind::Dart){
  const double Width=FMath::Clamp(FVector::Dist2D(B.Pos,B.Lock)*.126,79.,225.);
  if(Alt)for(int J:{-1,0,1})Stage::Fire(F,B,B.Lock+Side*(J*Width),980.f,7.f,1);
  else Stage::Fire(F,B,B.Lock,1350.f,11.f,1);
  U.Direction=-U.Direction;
 }else if(K==EKind::Kite){
  if(Alt){
   for(int J:{-1,1})Stage::Ring(F,B,B.Lock+Side*(J*186.),167.f,1.04f,14,true);
   Stage::Fire(F,B,B.Lock,935.f,11.f,1);
  }else{
   for(int I=0;I<3;++I)Stage::Ring(F,B,B.Lock+Axis*(I*231.),175.f,.83f+I*.27f,15,true);
  }
  U.Direction=-U.Direction;
 }else if(K==EKind::Crawler){
  if(!Alt){
   Stage::Fire(F,B,B.Lock,1070,17,0);
   for(int J:{-1,1})Stage::Ring(F,B,B.Lock+Side*(J*236.),214,1.14f,18,false);
  }else{
   for(int J:{-1,0,1})Stage::Fire(F,B,B.Lock+Side*(J*236.),880+J*65,12,0);
   Stage::Ring(F,B,B.Lock,217,1.36f,19,false);
  }
  U.Engage=2.69f;U.HoldOpen=.22f;
 }
 if(Stage::FX(F,B)){
  if(K==EKind::Crawler)F.Pyro.Fire(F,M,44,FVector::UpVector,false);
  else F.Pyro.Arc(F,M,M+Axis*115.,.9f,true);
  F.Burst(M,5,K!=EKind::Crawler);
 }
}

bool Charge(AField& F,FHostile& B,float Dt)
{
 if(B.Maneuver.Coastal)return BreakshoreFauna::Charge(F,B,Dt);
 if(B.Maneuver.MachineRig)return Mech::Charge(F,B,Dt);
 auto& U=B.Maneuver;
 U.Run+=Dt;
 const float T=LineMotion::Saturate(U.Run/FMath::Max(.001f,U.Timer));
 B.Dash=FMath::Max(0.f,U.Timer-U.Run);
 const bool Claw=U.Kind==EKind::Roller;
 const auto At=F.Nav.OnFloor(FMath::Lerp(U.From,U.Goal,Claw?LineMotion::Ease(T):T));
 const auto Gap=At-B.Pos;
 // A stagger grounds the dive at its current horizontal position, without
 // warping a pushed creature back onto its old path.
 if(B.Stun>0||B.Disrupt>0||Gap.Size2D()>Dt*1830+23||FMath::Abs(Gap.Z)>32||
    !F.Nav.Walkable(At)||!FluxContact::Path(&F,B.Pos+FVector(0,0,36),At+FVector(0,0,36)))U.Contact=true;
 if(!U.Contact)B.Pos=At;
 B.Lift=LineMotion::Height(T,U.Apex);U.Rise=LineMotion::Vertical(T,U.Apex,U.Timer);
 if(T>=1){
  U.Move=EMove::None;B.Dash=B.Lift=U.Rise=0;
  Stage::Impact(F,B,!U.Contact);U.Contact=false;
 }
 return true;
}

void Flight(AField& F,FHostile& B,float Dt,float Speed)
{
 if(B.Maneuver.MachineRig)return Mech::Flight(F,B,Dt,Speed);
 if(!IsValid(B.Actor))return;
 auto& U=B.Maneuver;
 const bool Air=Winged(U.Kind);
 const auto Here=F.GetActorLocation();
 const auto Drift=(B.Wind>0&&!Lunges(U.Kind))?B.Lock:Here;
 const auto Direction=(Drift-B.At(U.Kind==EKind::Skitter?42:85)).Rotation();
 if(!U.Busy()||U.Run<U.Timer*.82f)B.Turn=FMath::FixedTurn(B.Turn,
  float(U.Busy()?(U.Goal-U.From).Rotation().Yaw:Direction.Yaw),Dt*(Air?345.f:Machine(U.Kind)?219.f:388.f));
 B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
 B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/250.f,0.f,1.f),Dt,13);
 const float StepLength=U.Kind==EKind::Crawler?221.f:U.Kind==EKind::Roller?159.f:97.f;
 if(!U.Busy())B.Phase+=Dt*Speed*(2.f*PI)/(StepLength*B.Scale);
 U.Bank=FMath::FInterpTo(U.Bank,B.Strafe,Dt,8.);
 U.Alert=FMath::Max(0.f,U.Alert-Dt);
 FFrame Frame;
 Frame.Age=U.Elapsed;Frame.Dt=Dt;Frame.Speed=Speed;Frame.Phase=B.Phase;
 Frame.Wind=B.Wind>0?LineMotion::Saturate(1-B.Wind/B.WindMax):0;
 Frame.Shot=U.Shot;Frame.Hit=LineMotion::Saturate(B.Flash/.13f);
 Frame.Launch=Lunges(U.Kind)?Frame.Wind:0;
 Frame.Air=U.Busy()&&U.Apex>0?LineMotion::Saturate(U.Run/FMath::Max(.01f,U.Timer)):0;
 Frame.Land=LineMotion::Saturate(U.Alert/.34f);Frame.Fold=U.Fold;
 Frame.Lean=U.Bank;Frame.Pitch=FMath::Clamp(float(Direction.Pitch),-34.f,38.f);
 Frame.Stun=LineMotion::Saturate(FMath::Max(B.Stun,B.Disrupt)*2.f);
 Frame.Guard=LineMotion::Saturate(B.Guard);Frame.Still=F.Tune[6]<.5f;
 if(U.Coastal)BreakshoreFauna::Pose(B,Frame);
 else if(Machine(U.Kind))Ironfold::Pose(F,B,Frame);
 else Wildsignal::Pose(F,B,Frame);
}
float Hit(AField& F,FHostile& B,float Amount,bool Critical)
{
 if(B.Maneuver.Coastal)return BreakshoreFauna::Hit(F,B,Amount,Critical);
 if(B.Maneuver.MachineRig)return Mech::Hit(F,B,Amount,Critical);
 auto& U=B.Maneuver;
 const bool Robot=Machine(U.Kind);
 if(Amount>0&&Critical&&B.Wind>0&&B.Stun<=0&&B.Disrupt<=0){
  const int Required=Robot&&U.Kind==EKind::Crawler?2:1;
  ++B.Discharges;
  if(B.Discharges>=Required){
   B.Wind=B.Readiness=0;B.RearTell=false;
   B.Stun=FMath::Max(B.Stun,Robot?.76f:.5f);
   B.Attack=FMath::Max(B.Attack,B.Stun+.78f);
   U.Engage=.7f;U.HoldOpen=1.f;
   F.Pyro.Hit(F,Lens(B),43.f,Sunforge::EMark::Storm);
   FluxWorldSound(F.GetWorld(),63,Lens(B),.48f,3600.f);
  }
 }
 return Robot?Amount*DamageWindow(U.Fold,Critical):Amount;
}
void Scatter(AField& F,const FHostile& B)
{
 if(B.Maneuver.Coastal)return BreakshoreFauna::Scatter(F,B);
 if(B.Maneuver.MachineRig)return Mech::Scatter(F,B);
 if(B.Walker)Ironfold::Scatter(F,B);
 else if(B.Wildlife)Wildsignal::Scatter(F,B);
}
}
