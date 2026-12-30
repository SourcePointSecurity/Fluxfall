#include "Glasswing.h"
#include "ShellBeasts.h"
#include "Field.h"
#include "AudioFX.h"
#include "RailArt.h"
#include "StormWarden.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Glasswing
{
namespace Detail
{
constexpr int WingCall=1444,BellCall=1445,BreakCall=1446,ReleaseCall=1447,FallCall=1448;

static bool Clear(const AField& F,FVector Start,FVector End)
{
 return !F.GetWorld()->LineTraceTestByChannel(Start,End,ECC_Visibility,
  FCollisionQueryParams(NAME_None,false,&F));
}

static bool Quiet(const AField& F)
{
 return F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<100;
}
static FLinearColor Hue(int K)
{
 return K==Bell?FLinearColor(2.2f,.29f,.085f):FLinearColor(.042f,1.47f,2.2f);
}
static FLinearColor Fracture(){return FLinearColor(.16f,2.3f,.85f);}

static FVector Socket(const FHostile& B,int I,const FVector& Offset=FVector::ZeroVector)
{
 const auto* Component=B.Shell->Part[I].Get();
 return Component?Component->GetComponentTransform().TransformPosition(Offset):B.At(85);
}
static FVector Port(const FHostile& B,int Side)
{
 return Socket(B,6+Side,FVector(37,0,0));
}
static bool Bind(FHostile& B,int KindId,bool Target)
{
 static_assert(Parts==22);
 static const TCHAR* const Piece[]={
  TEXT("hull"),TEXT("iris"),TEXT("blade"),TEXT("blade"),TEXT("lace"),TEXT("lace"),
  TEXT("horn"),TEXT("horn"),TEXT("tail"),TEXT("keel"),TEXT("femur"),TEXT("tibia")
 };
 const FString Prefix=KindId==Bell?TEXT("bellwing_"):TEXT("glasswing_");
 auto Rig=MakeShared<ShellBeasts::FRig>();
 Rig->Wings=MakeShared<FFlight>();
 Rig->Wings->Practice=Target;
 Rig->State.Family=KindId;
 Rig->Cycle=B.Phase;
 for(int I=0;I<Parts;++I){
  auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
  M->SetupAttachment(B.Actor->GetRootComponent());
  const auto Key=Prefix+Piece[I<10?I:10+I%2];
  auto* Signal=RailArt::Load(M,Key,Hue(KindId),0,true);
  Rig->Part[I]=M;
  // An incomplete optional model must leave the original actor untouched.
  if(!M->GetNumSections()||(I==1&&!Signal)){
   for(auto& Item:Rig->Part)if(Item.IsValid())Item->DestroyComponent();
   return false;
  }
  if(I<10)Rig->Lamp[I]=Signal;
  M->RegisterComponent();
 }
 B.Shell=MoveTemp(Rig);
 B.Core=B.Shell->Part[1].Get();
 for(int I=0;I<4;++I)B.Limb[I]=B.Shell->Part[10+I].Get();
 B.Type=1;B.Scale=KindId==Glass?1.f:1.025f;
 B.Actor->SetActorScale3D(FVector(B.Scale));
 return true;
}

// The ground director still owns steering, wall checks and crowd separation.
// Only lift in a verified clear volume once the creature has planted its feet.
static bool Room(const AField& F,const FHostile& B)
{
 const FVector Mid=B.Pos+FVector(0,0,180);
 return !F.GetWorld()->OverlapBlockingTestByChannel(Mid,FQuat::Identity,ECC_Visibility,
  FCollisionShape::MakeSphere(167.f*B.Scale),FCollisionQueryParams(NAME_None,false,&F));
}
static bool Floor(const AField& F,FVector Point,FVector At,FVector& Result)
{
 const FVector Ground=F.Nav.OnFloor(Point);
 if(!F.Nav.Walkable(Ground)||FMath::Abs(Ground.Z+94.-At.Z)>131.)return false;
 FHitResult Surface;
 if(!F.GetWorld()->LineTraceSingleByChannel(Surface,Ground+FVector(0,0,65),Ground-FVector(0,0,24),
  ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F))||Surface.bStartPenetrating||
  FMath::Abs(Surface.ImpactPoint.Z-Ground.Z)>26.||Surface.ImpactNormal.Z<.71)return false;
 Result=Surface.ImpactPoint+FVector(0,0,32);
 return Clear(F,At,Result);
}
static unsigned Visible(const AField& F,const FHostile& B)
{
 const auto& W=*B.Shell->Wings;
 const FVector Here=F.GetActorLocation(),Eye=Socket(B,1);
 if(F.Dead||F.Clear||F.HP<=0||F.Calling.Hidden()||
    FVector::DistSquared2D(B.Pos,Here)<228.*228.||FVector::DistSquared2D(B.Pos,B.Lock)<278.*278.||
    !Clear(F,Eye,Here)||!Clear(F,Eye,B.Lock))return 0;
 unsigned Mask=0;
 for(int Side=0;Side<2;++Side){
  const auto Start=Port(B,Side);
  if(Clear(F,Socket(B,0),Start)&&Clear(F,Start,W.End[Side])&&Clear(F,Start,Here))Mask|=1u<<Side;
 }
 return Mask;
}
static void Outline(AField& F,const FVector& Center,bool Loud)
{
 const FVector Up(0,0,-18.);
 const int N=Loud?12:6;
 for(int I=0;I<N;++I){
  const double T=I*360./N;
  F.TraceLight(Center+Up+FVector(161,0,0).RotateAngleAxis(T,FVector::UpVector),
   Center+Up+FVector(161,0,0).RotateAngleAxis(T+237./N,FVector::UpVector),0,2.1f,Loud?.25f:.15f);
 }
}
static void Preview(AField& F,FHostile& B)
{
 auto& W=*B.Shell->Wings;
 W.Cast.Cull(Visible(F,B));
 const bool Ring=B.Shell->State.Family==Bell;
 const bool Minimal=Quiet(F);
 for(int J=0;J<2;++J)if(W.Cast.Can(J)){
  const FVector Start=Port(B,J),Line=W.End[J]-Start;
  F.TraceLight(Start,Start+Line*(Ring?.88:.13+.17*W.Cast.Pulses),Ring?0:1,1.83f,.137f);
  if(Ring)Outline(F,W.End[J],!Minimal&&W.Cast.Pulses==3);
 }
}
static void Cancel(AField&,FHostile& B)
{
 auto& Rig=*B.Shell;
 Rig.State.End(false);
 Rig.Wings->Cast.Cull(0);
 StormWarden::Silence(B);
 B.Wind=0.f;B.Readiness=0.f;B.Door.Aiming=false;
 B.Attack=FMath::Max(B.Attack,1.08f);
 B.Lane=-B.Lane;
}
static void Collapse(AField& F,FHostile& B)
{
 auto& W=*B.Shell->Wings;
 W.Cast.Cull(0);
 StormWarden::Silence(B);
 B.Wind=B.Strike=B.Readiness=0.f;B.Door.Aiming=false;
 B.Attack=FMath::Max(B.Attack,ShellBeasts::Exposure+.38f);
 B.Stun=FMath::Max(B.Stun,Pause);
 const auto Eye=Socket(B,1);
 FluxWorldSound(F.GetWorld(),BreakCall,Eye,.65f);
 F.Flare(Eye,Fracture(),Quiet(F)?48:81,.23f,1,1.4f);
 if(!Quiet(F)){
  for(int Side=0;Side<2;++Side){
   const auto Edge=Socket(B,2+Side,FVector(65,0,10));
   F.TraceLight(Edge,Eye,1,3.6f,.12f);
   F.Burst(Edge,4,true);
  }
 }
}
}

bool Recruit(AField& F,FHostile& B,float Stock)
{
 // Called only after the existing shell seat, ordinary stock, mode and
 // route checks. Keep every captain, variant, patrol and boss appointment.
 if(!F.P||F.Practice||F.Proof.Active||F.Swarm.District>0||F.Foundry.Heat.Work()||
    F.Trek.Pending||F.Pursuers.Active()||F.Pursuers.Warning()||F.Dead||F.Clear||
    F.HP<=0||B.Pursuit.Kind||B.Breach.Heading()||!B.Actor||Stock<=0)return false;
 const int Round=F.Opening.Siege.Round;
 const int K=Appointment(uint32(F.LayoutSeed),F.P->Wave,F.P->JourneyId,Round);
 if(!K||!Detail::Bind(B,K,false))return false;
 F.Opening.LastShell=Round;
 B.Pack.Natural=false;
 B.HP=B.Max=B.Max*Armor(K)/Stock;
 B.Attack=FMath::Max(1.12f,B.Attack);
 Animate(F,B,0.f,0.f);
 return true;
}

Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
 using Detail::Socket;
 // Preserve the canonical torso (1) and critical (3) slots for all guns.
 // Nothing in the empty gap between the two vanes takes a wing hit.
 const float S=B.Scale;
 if(Slot==3)return {Socket(B,1,FVector(11,0,0)),21.f*S,true};
 if(Slot==1)return {Socket(B,0),35.f*S,false};
 if(Slot==0)return {Socket(B,0,FVector(-24,0,0)),27.f*S,false};
 if(Slot==2)return {Socket(B,8,FVector(24,0,0)),21.f*S,false};
 if(Slot>=4&&Slot<6)return {Socket(B,Slot+2,FVector(22,0,0)),15.f*S,false};
 if(Slot>=6&&Slot<18){
  const int Part=2+(Slot-6)/3,Segment=(Slot-6)%3;
  const bool Upper=Part<4;
  const bool BellShape=B.Shell->State.Family==Bell;
  const int X=Upper?28+35*Segment:20+27*Segment;
  const int Z=Upper?(BellShape?9:6):Segment==2?(BellShape?-4:-9):-3;
  const float Radius=Upper?(BellShape?25.f:21.f):18.f;
  return {Socket(B,Part,FVector(X,0,Z)),S*Radius,false};
 }
 if(Slot>=18&&Slot<Samples)return {Socket(B,11+2*(Slot-18),FVector(10,0,0)),14.f*S,false};
 return {Socket(B,0),21.f*S,false};
}

void Tell(AField& F,FHostile& B)
{
 auto& Rig=*B.Shell;
 auto& W=*Rig.Wings;
 auto& State=Rig.State;
 if(State.Telling)return;
 State.Begin();
 B.Wind=B.WindMax=FMath::Max(B.WindMax,Tell(State.Family));
 W.Axis=(B.Lock-B.Pos).GetSafeNormal2D();
 W.Compact=!Detail::Room(F,B);
 W.Offer=W.Compact?.38f:1.f;
 const FVector Right=FVector::CrossProduct(FVector::UpVector,W.Axis);
 const bool Ring=State.Family==Bell;
 unsigned Mask=Both;
 for(int I=0;I<2;++I){
  const double Sign=I*2.-1.;
  W.End[I]=B.Lock+Right*Sign*(Ring?94.:-14.);
  if(!Ring)continue;
  if(W.Practice){W.End[I].Z=B.Pos.Z+32.;continue;}
  if(!Detail::Floor(F,W.End[I],B.Lock,W.End[I]))Mask&=~(1u<<I);
 }
 W.Cast.Lock(Mask&Detail::Visible(F,B));
 if(!W.Cast.Lanes){Detail::Cancel(F,B);return;}
 const auto Point=Detail::Socket(B,1);
 B.WarningVoice=FluxWorldSound(F.GetWorld(),Ring?Detail::BellCall:Detail::WingCall,Point,.69f,4000.f);
 if(!Detail::Quiet(F))F.Flare(Point,Detail::Hue(State.Family),49,.23f,1,1.14f);
}

void Prepare(AField& F,FHostile& B,float Dt)
{
 auto& Rig=*B.Shell;
 auto& State=Rig.State;
 auto& W=*Rig.Wings;
 State.Advance(Dt);
 if(State.Telling){
  if(B.Stun>0||B.Disrupt>0){
   if(Break(State,0.f,false,false,true))Detail::Collapse(F,B);
   return;
  }
  if(B.Wind<=0){Detail::Cancel(F,B);return;}
  if(W.Cast.Begin(State.Family,B.Wind)>0){
   Detail::Preview(F,B);
   if(!W.Cast.Lanes)Detail::Cancel(F,B);
  }
  return;
 }
 if(B.Stun>0||B.Wind>0||B.Strike>0||W.Practice)return;
 // Probe the next sidestep, never teleport to it. The main encounter
 // scheduler still controls enemy caps, traversal and time between tells.
 Rig.Decide-=Dt;
 if(Rig.Decide>0)return;
 Rig.Decide=.46f;
 const auto Here=F.GetActorLocation();
 const auto Across=FVector::CrossProduct(FVector::UpVector,(Here-B.Pos).GetSafeNormal2D());
 auto ClearSide=[&](int Sign){
  FVector Step=Across*double(Sign*186);
  auto Next=F.Nav.OnFloor(B.Pos+Step);
  return F.Nav.Walkable(Next)&&F.Nav.Walkable(B.Pos+Step*.5)&&FMath::Abs(Next.Z-B.Pos.Z)<32.&&
   Detail::Clear(F,B.At(82),Next+FVector(0,0,82))&&Detail::Clear(F,Next+FVector(0,0,106),Here);
 };
 const int Preferred=B.Lane?B.Lane:1;
 B.Lane=ClearSide(Preferred)||!ClearSide(-Preferred)?Preferred:-Preferred;
}

void Release(AField& F,FHostile& B)
{
 auto& Rig=*B.Shell;
 auto& State=Rig.State;
 if(!State.Telling)return;
 auto& W=*Rig.Wings;
 W.Cast.Cull(Detail::Visible(F,B));
 const unsigned Mask=W.Cast.Consume();
 if(!Mask){Detail::Cancel(F,B);return;}
 const bool Ring=State.Family==Bell;
 const bool Safe=W.Practice||F.Proof.Active||F.Practice;
 TGuardValue<bool> Ordinary(F.Opening.Siege.FromBoss,false);
 State.End(true);
 B.Strike=.39f;++B.Pattern;
 B.Wind=0;B.Readiness=0;B.Lane=-B.Lane;
 B.Attack=Recovery(State.Family);Rig.Decide=0;
 for(int I=0;I<2;++I){
  if((Mask&(1u<<I))==0)continue;
  const auto Port=Detail::Port(B,I),Goal=W.End[I];
  if(Safe){
   // At the range only the witness beams fire. No hostile projectile,
   // damaging zone, persistent currency or drop ever enters a loan.
   F.TraceLight(Port,Port+(Goal-Port)*(Ring?.94:.69),Ring?0:1,3.86f,.154f);
   if(Ring)Detail::Outline(F,Goal,true);
  }else if(Ring){
   F.Zone(Goal,161,15,.99f);
   F.TraceLight(Port,Goal,0,2.72f,.133f);
  }else{
   F.Bolt(Port,Goal,1125.f,13.f);
  }
  if(!Detail::Quiet(F))F.Flare(Port,Detail::Hue(State.Family),53,.13f,1);
 }
 FluxWorldSound(F.GetWorld(),Detail::ReleaseCall,Detail::Socket(B,1),.61f);
}

float Hit(AField& F,FHostile& B,float Damage,bool Crit)
{
 auto& Rig=*B.Shell;
 auto& State=Rig.State;
 if(!(Damage>0.f)||!(B.Max>0.f))return Damage;
 if(State.Open>0)return Damage*ShellBeasts::Bonus;
 const bool Marked=(F.Pets.MarkTime>0&&F.Pets.Marked.Get()==B.Actor)||B.Marked>0||B.Burn>0||
  B.ArcUntil>F.Age||B.ChilledUntil>F.Age||B.FresnelUntil>F.Age;
 if(Break(State,Damage/B.Max,Crit,Marked,B.Stun>0||B.Disrupt>0))Detail::Collapse(F,B);
 return Damage;
}

bool BonusPart(const AField& F,const FHostile& B)
{
 return B.Shell&&B.Shell->Wings&&!B.Shell->Wings->Practice&&Earned(B.Shell->State)&&
  !F.Practice&&!F.Proof.Active&&F.Ready&&!F.Dead&&!F.Clear&&F.HP>0&&F.P&&!F.P->Bench.Loan;
}

void Death(AField& F,FHostile& B)
{
 auto& Rig=*B.Shell;
 StormWarden::Silence(B);
 const FVector Core=Detail::Socket(B,1);
 FluxWorldSound(F.GetWorld(),Detail::FallCall,Core,.56f);
 F.Flare(Core,Detail::Hue(Rig.State.Family),Detail::Quiet(F)?60:105,.25f,2);
 if(!Detail::Quiet(F)){
  for(int I=2;I<=5;++I){
   const auto Edge=Detail::Socket(B,I,FVector(62,0,0));
   const auto Side=(Edge-Core).GetSafeNormal();
   for(int J=-1;J<=1;++J){
    const auto V=Side.RotateAngleAxis(J*24.,FVector::UpVector)*(128+I*16)+FVector(0,0,42+J*93);
    F.Particle(Edge,V,FVector(13.,3.,4.),.34f+.05f*J,Rig.State.Family==Glass);
   }
  }
 }
 for(auto& Lamp:Rig.Lamp)if(Lamp.IsValid())
  Lamp->SetVectorParameterValue(TEXT("Color"),FLinearColor(.025f,.008f,.014f));
}

void Animate(AField& F,FHostile& B,float Dt,float Speed)
{
 auto& R=*B.Shell;
 auto& W=*R.Wings;
 auto& S=R.State;
 const bool Ring=S.Family==Bell;
 const bool Quiet=Detail::Quiet(F);
 const bool Down=S.Open>0;
 const float Charged=S.Telling?FMath::Clamp(1.f-B.Wind/FMath::Max(.01f,B.WindMax),0.f,1.f):0.f;
 const float Previous=W.Altitude;
 if(S.Telling){
  W.Spread=Ease(Charged/.36f)*W.Offer;
  W.Altitude=W.Compact?0.f:Ease((Charged-.12f)/.4f);
 }else{
  W.Spread=FMath::FInterpConstantTo(W.Spread,0.f,Dt,Down?3.95f:2.75f);
  W.Altitude=FMath::FInterpConstantTo(W.Altitude,0.f,Dt,Down?4.16f:1.f/Landing);
 }
 W.Peak=FMath::Max(W.Peak,W.Altitude);
 W.Slump=FMath::FInterpTo(W.Slump,Down?FMath::Min(S.Open*6.f,1.f):0.f,Dt,11.f);
 const float Spread=W.Spread,Flight=W.Altitude,Fold=Ease(Flight*1.4f);
 const float Target=float(((S.Telling?B.Lock:F.GetActorLocation())-B.Pos).Rotation().Yaw);
 B.Turn=Dt<=0?Target:FMath::FixedTurn(B.Turn,Target,Dt*354.f);
 B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/220.f,0.f,1.f),Dt,10.f);
 B.Lift=Lift(S.Family)*Flight;
 B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
 if(!W.Cast.Impact&&Previous>.085f&&Flight<=.085f){
  W.Cast.Impact=true;
  if(!Quiet)F.Flare(B.Pos+FVector(0,0,8),Down?Detail::Fracture():Detail::Hue(S.Family),
                     Down?116:69,.27f,2,1.4f,true);
 }
 R.Cycle+=Dt*Speed*.052f/B.Scale;
 const float Beat=S.Time*3.1f+B.Phase;
 const float Stride=B.Stride*(1-Spread)*(1-W.Slump);
 const float Lean=FMath::Sin(R.Cycle)*Stride;
 const float Idle=FMath::Sin(Beat),Sway=FMath::Sin(Beat*2);
 const float Ripple=FMath::Sin(Beat*4);
 const float Flap=FMath::Sin(Beat*7)*Spread*(Quiet?.34f:1.f);
 const float Kick=FMath::Sin(FMath::Clamp(B.Strike/.39f,0.f,1.f)*UE_PI);
 const float Drop=W.Slump;
 const auto Body=FVector(-7*Kick,3*Lean,-11+1.7*Idle+5*Flight*Ripple-20*Drop);
 auto Place=[&](int Index,FVector Where,FRotator Angle,double Stretch=1.){
  if(auto* Part=R.Part[Index].Get()){
   Part->SetRelativeLocationAndRotation(Where,Angle);
   if(Index>=10)Part->SetRelativeScale3D(FVector(Stretch,1.,1.));
  }
 };
 auto Connect=[&](int Index,FVector From,FVector To,double Length){
  const FVector Delta=To-From;
  Place(Index,From,Delta.Rotation(),FMath::Max(.01,Delta.Size()/Length));
 };
 Place(0,Body,FRotator(3*Lean+8*Kick-9*Drop,1.5*Idle,4*Lean+6*Flight*Sway+17*Drop));
 Place(1,Body+FVector(39+10*Spread+13*Drop,-2*Sway,5+16*Spread-3*Drop),FRotator(0,0,11*Idle+145*Spread+72*Drop));
 for(int J=0;J<2;++J){
  const int Side=2*J-1;
  Place(2+J,Body+FVector(15,30*Side,16),
   FRotator(3.+Spread*(24+7*Flap+(Ring?4:0))-6*Drop,Side*(165.-69.*Spread+6.*Kick),Side*(58.-53.*Spread+4.*Sway)));
  Place(4+J,Body+FVector(-17,27*Side,11),
   FRotator(1.-Spread*(23+3*Flap)+7*Drop,Side*(166.-68.*Spread+7.*Kick),Side*(47.-54.*Spread-3.*Sway)));
  Place(6+J,Body+FVector(22+7*Spread-9*Kick,Side*(26+24*Spread),-5+11*Spread),
   FRotator(-24.+(Ring?-4:17)*Spread+18*Kick,Side*(18-22*Spread),0.));
 }
 const auto Root=Body+FVector(-34,0,-4);
 const FRotator Abdomen(-12-23*Spread+6*Sway,180+9*Lean,0);
 Place(8,Root,Abdomen);
 Place(9,Root+Abdomen.RotateVector(FVector(39,0,0)),FRotator(-10-(Ring?33:18)*Spread+6*Ripple,180+7*Sway,0));

 // A tripod gait while folded. The planted feet follow the current
 // elevation independently until they tuck against the raised abdomen.
 const auto World=B.Actor->GetActorTransform();
 for(int I=0;I<6;++I){
  const int Pair=I/2,Side=2*(I%2)-1,Ax=Pair-1;
  FVector Hip=Body+FVector(23*Ax,28*Side,-7);
  const double T=R.Cycle+UE_PI*((I+Pair)%2);
  FVector Foot(Ax*61+17*Stride*FMath::Cos(T),Side*(Ax?62:69),-82-B.Lift/B.Scale+19*Stride*FMath::Max(0.,FMath::Sin(T)));
  if(Fold<.99f&&!W.Practice){
   auto Point=World.TransformPosition(Foot);
   if(F.Nav.Walkable(Point)){
    const double Rise=F.Nav.OnFloor(Point).Z-B.Pos.Z;
    if(FMath::Abs(Rise)<25.)Foot.Z+=Rise/B.Scale;
   }
  }
  Foot=FMath::Lerp(Foot,Body+FVector(Ax*26-54,Side*(31+9*Ax),-36+5*Idle+3*Ax),double(Fold));
  const auto Diff=Foot-Hip,Axis=Diff.GetSafeNormal();
  const FVector Across(.27*Ax,Side,0);
  const auto Out=(Across-Axis*(Across|Axis)).GetSafeNormal();
  const double Run=(49*49-67*67+Diff.SizeSquared())/(2.*FMath::Max(1.,Diff.Size()));
  const auto Knee=Hip+Axis*Run+Out*FMath::Sqrt(FMath::Max(0.,49*49-Run*Run));
  Connect(10+I*2,Hip,Knee,49.);
  Connect(11+I*2,Knee,Foot,67.);
 }

 // The central iris and the port lights share a timed, shaped cue.
 // The larger enamel panels stay dim, especially in reduced effects mode.
 const float Level=B.Flash>0?1.16f:S.Telling?.19f+.81f*Charged:0.f;
 if(FMath::Abs(R.Light-Level)>.021f||R.Cracked!=Down){
  R.Light=Level;R.Cracked=Down;
  const auto Color=Detail::Hue(S.Family);
  const auto Warm=FLinearColor(1.8f,.31f,.045f)+FLinearColor(1.43f,1.34f,.23f)*Level;
  const auto Heart=Down?Detail::Fracture():Level>.05f?Warm:Color;
  for(int I=0;I<10;++I)if(auto* Glow=R.Lamp[I].Get()){
   const auto Tint=I==1?Heart:(I==6||I==7)?Heart*.54f:Color*(.19f+.23f*Charged);
   Glow->SetVectorParameterValue(TEXT("Color"),Tint*(Quiet?.66f:1.f));
  }
 }
}

// Range copies bind exactly the same shell and animated hit samples.
// No AI spawn, target tracker, live drop or hostile attack is registered.
bool Practice(AField& F,FHostile& B,int K)
{
 if(!Kind(K)||!F.Practice||!F.Proof.Active||F.Story==F.P||F.Proof.Exercise.Enabled||
    F.Proof.GardenActive()||F.Proof.ClassLabActive()||F.Proof.Setup.Drill()||IsValid(B.Actor))return false;
 B.Actor=F.GetWorld()->SpawnActor<AActor>();
 if(!B.Actor)return false;
 auto* Root=NewObject<USceneComponent>(B.Actor);
 B.Actor->SetRootComponent(Root);Root->RegisterComponent();
 if(!Detail::Bind(B,K,true)){
  B.Actor->Destroy();B.Actor=nullptr;return false;
 }
 B.HP=B.Max=Armor(K)*1.6f;
 B.Attack=1000.f;
 Animate(F,B,0.f,0.f);
 return true;
}
void Drill(AField& F,FHostile& B,float Dt,double Clock)
{
 auto& Rig=*B.Shell;
 auto& W=*Rig.Wings;
 if(!W.Practice||!F.Proof.Active||!F.Practice)return;
 auto& S=Rig.State;
 const bool Live=F.Proof.Current.Live();
 const int Pass=RangeIndex(Clock);
 if(!Live&&S.Telling)Detail::Cancel(F,B);
 if(Live&&Pass>=0&&Pass>W.PracticeIndex&&!S.Telling){
  W.PracticeIndex=Pass;
  B.Wind=B.WindMax=0.f;
  B.Lock=F.GetActorLocation();
  Tell(F,B);
 }
 Prepare(F,B,Dt);
 if(S.Telling){B.Wind-=Dt;if(B.Wind<=0)Release(F,B);}
 B.Strike=FMath::Max(0.f,B.Strike-Dt);
 const float Speed=Dt>0?float(FVector::Dist2D(B.Prev,B.Pos)/Dt):0.f;
 Animate(F,B,Dt,Speed);
}
FString Progress(const FHostile& B,bool Started,bool Complete)
{
 if(!B.Shell||!B.Shell->Wings)return TEXT("Plate fallback");
 auto& S=B.Shell->State;
 if(!Started)return TEXT("Shoot to start. Watch the iris.");
 if(Complete)return FString::Printf(TEXT("Interrupted   %d of 3"),S.Cracks);
 return FString::Printf(TEXT("%d / 3   %s"),S.Cracks,S.Telling?TEXT("Hit the bright iris"):
  S.Open>0?TEXT("Grounded   +35%"):TEXT("Wait for the wings"));
}
}
