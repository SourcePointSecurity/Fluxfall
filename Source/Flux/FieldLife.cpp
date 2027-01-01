#include "FieldLife.h"
#include "FieldMotion.h"
#include "Standard.h"
#include "FieldContacts.h"
#include "Breakshore.h"
#include "BreakshoreFauna.h"
#include "Mech.h"
#include "IronfoldRig.h"
#include "WildsignalRig.h"
#include "Field.h"
#include "Engine/World.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"

namespace FluxLife
{
namespace Lanes
{
 static bool Free(const AField& F,FVector A,FVector B)
 {
  return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
 static bool Room(const AField& F,FVector P,double Margin)
 {
  const FVector X(Margin,0,0),Y(0,Margin,0);
  return F.Nav.Connected(P)&&!Highline::Reserved(F.Nav.Spans,P)&&
    F.Nav.Walkable(P+X)&&F.Nav.Walkable(P-X)&&F.Nav.Walkable(P+Y)&&F.Nav.Walkable(P-Y);
 }
 static bool Special(const FHostile& B)
 {
  return B.Boss()||B.Pursuit.Kind||B.Shell||B.Giant||B.Patrol.Kind||B.Court.Kind||
         B.Caravan.Kind||B.Chorus||B.Mael||B.Moon.Active||B.VaultGuard>=0||B.Captain>=0||
         Wildhunt::New(B.Type)||B.Breach.Heading();
 }
 static bool OrdinaryField(const AField& F)
 {
  return !F.Dungeon.Active()&&!F.Summit.Active()&&!F.Vigil.Active&&!F.Lantern.Active()&&
    !F.Estuary.Active()&&!F.Opera.Active()&&!F.Passage.Active()&&!F.Redoubt.Active()&&
    !F.Trek.Pending&&!F.Foundry.Heat.Work();
 }
 static void Select(AField& F,FHostile& B)
 {
  auto& Traffic=F.EnemyMotion;
  auto& U=B.Maneuver;
  const FVector Here=F.GetActorLocation();
  const float Yaw=F.GetControlRotation().Yaw;
  const bool CanRear=F.Age>6.f&&F.Age-Traffic.LastRear>8.7f&&F.SinceHit>1.1f&&F.HP>.32f*F.P->MaxHP()&&
    !F.Bots.ContainsByPredicate([](const FHostile& O){return O.Boss()||O.Maneuver.Rear||(O.RearTell&&(O.Wind>0||O.Dash>0||O.Strike>0||O.Maneuver.Busy()));});
  int Lane=LineMotion::Formation(U.Ticket,CanRear);
  if(CanRear&&Traffic.Rear==0&&Traffic.Front+Traffic.Flanks>=5&&F.Age>8.5f)Lane=3;
  bool Found=false;
  double Best=-1e8;
  FVector Winner=B.Pos;
  const FVector Forward=FRotator(0,Yaw,0).Vector();
  for(int J=0;J<16;++J){
   // Four preferred bearings, then both flanks and an entrance ahead.
   const int Tilt=J<5?Lane:J<8?1:J<10?2:0;
   const auto W=LineMotion::Mix(U.Ticket+unsigned(J)*151u);
   constexpr float Sweep[]={180,146,214,125,235};
   const float Degrees=Tilt==3?Sweep[J]+float(int(W%15u)-7):LineMotion::ApproachAngle(Tilt,int(W%41u));
   const FVector Direction=FRotator(0,Yaw+Degrees,0).Vector();
   const bool Behind=(Forward|Direction)<-.37;
   if(Behind&&!CanRear)continue;
   const float Range=(Behind?(J>2?2250.f:2610.f):1800.f)+float((W>>6)%1091);
   const auto P=F.Nav.OnFloor(Here+Direction*Range);
   if(FMath::Abs(P.Z-F.Nav.OnFloor(Here).Z)>60||!Room(F,P,76))continue;
   if(U.MachineRig&&!Mech::Room(F,B,P))continue;
   double Score=Tilt==Lane?130.:0.;
   bool Overlap=false;
   for(const auto& Other:F.Bots){
    const auto Offset=Other.Pos-Here;
    const double Gap2=FVector::DistSquared2D(P,Other.Pos);
    if(Gap2<410.*410.){Overlap=true;break;}
    const auto Cone=Offset.GetSafeNormal2D()|Direction;
    if(Cone>.961)Score-=76.;
    if(Behind&&Cone>.67&&FVector::DistSquared2D(Here,Other.Pos)>700.*700.){Overlap=true;break;}
   }
   if(Overlap)continue;
   const bool Hidden=!Free(F,Here+FVector(0,0,42),P+FVector(0,0,108));
   Score+=Hidden?24.:(Tilt==0?18.:0.);
   if(Score>Best){Winner=P;Found=true;Best=Score;}
   if(J>=3&&Best>=114.)break;
  }
  if(Found)B.Prev=B.Pos=Winner;
  const auto To=(B.Pos-Here).GetSafeNormal2D();
  const double Dot=To|Forward;
  U.Rear=Dot<-.37;
  B.RearTell=false;
  U.Approach=U.Rear?2.52f:Dot<.52?1.28f:.89f;
  U.Grace=U.Approach;
  if(U.Rear){
   // A fallback spawn may have originated in an obstructed district. It
   // receives the same warning and grace period as a requested rear entry.
   ++Traffic.Rear;Traffic.LastRear=F.Age;
   U.Grace=FMath::Max(U.Grace,CanRear?2.52f:3.15f);
  }else if(Dot>.52)++Traffic.Front;
  else {++Traffic.Flanks;if((Forward^To).Z>0)++Traffic.Right;else ++Traffic.Left;}
  B.Door.Signal=true;
  U.Approach=U.Grace;
  B.Attack=FMath::Max(B.Attack,U.Grace+.18f);
  B.Turn=(-To).Rotation().Yaw;
 }
 static bool ValidCourse(AField& F,const FHostile& B,FVector Dest,float Apex)
 {
  const auto Start=B.Pos;
  const auto Top=FVector(0,0,179*B.Scale);
  const int Steps=FMath::Clamp(FMath::CeilToInt(FVector::Dist2D(Start,Dest)/65.),2,10);
  if(!Room(F,Dest,48)||FMath::Abs(Start.Z-Dest.Z)>41.)return false;
  if(FVector::DistSquared2D(Dest,F.GetActorLocation())<241.*241.)return false;
  if(F.Bots.ContainsByPredicate([&](const FHostile& Other){
    return &Other!=&B&&FVector::DistSquared2D(Dest,Other.Maneuver.Busy()?Other.Maneuver.Goal:Other.Pos)<145.*145.;
  }))return false;
  auto Prev=Start;
  FVector Head=Start+Top;
  for(int I=1;I<=Steps;++I){
   const float T=float(I)/Steps;
   const auto P=F.Nav.OnFloor(FMath::Lerp(Start,Dest,T));
   if(!F.Nav.Walkable(P)||FMath::Abs(P.Z-Prev.Z)>26.||Highline::Reserved(F.Nav.Spans,P))return false;
   const auto Feet=P+FVector(0,0,LineMotion::Height(T,Apex));
   const auto Next=Feet+Top;
   if(!Free(F,Head,Next)||!Free(F,P+FVector(0,0,18),Next)||
     !Free(F,Prev+FVector(0,0,71),P+FVector(0,0,71)))return false;
   Prev=P;Head=Next;
  }
  return true;
 }
}
void Begin(AField& F)
{
 F.EnemyMotion={};
 F.EnemyMotion.Active=F.Opening.Siege.Enabled&&!F.Practice&&!F.Proof.Active&&
  !FParse::Param(FCommandLine::Get(),TEXT("ClassicMovement"));
}
static bool MountSpecies(AField& F,FHostile& B,float OldHealth,EKind K,int Round)
{
 auto& G=F.EnemyMotion;
 const int Stage=F.P->Wave;
 auto& U=B.Maneuver;
 const auto Ticket=LineMotion::Ticket(F.Seed,Stage,Round,G.Spawned,B.Type);
 const int Paint=int((Ticket>>6)%4u);
 const bool Far=(F.OutputCab.Applied.Compact!=0&&FVector::DistSquared2D(B.Pos,F.GetActorLocation())>2450.*2450.)||
    FVector::DistSquared2D(B.Pos,F.GetActorLocation())>3150.*3150.;
 const bool Coast=BreakshoreFauna::Valid(Number(K));
 const bool Mounted=Coast?BreakshoreFauna::Bind(B,Number(K),Paint,Far):
    Machine(K)?Ironfold::Bind(F,B,Number(K),Paint,Far):Wildsignal::Bind(F,B,Number(K),Paint,Far);
 if(!Mounted)return false;
 U.Kind=K;U.Far=Far;U.Enabled=true;U.Paint=Paint;U.Ticket=Ticket;
 ++G.Released;G.Last=Number(K);G.Variety|=1<<Number(K);
 B.Pack.Natural=false;
 B.Scale=(B.Variant?1.09f:1.f)*(K==EKind::Skitter?1.13f:K==EKind::Crawler?.92f:1.f);
 B.HP=B.Max=B.Max*Health(K)/OldHealth;
 U.Altitude=Coast?BreakshoreFauna::Altitude(Number(K)):Winged(K)?(K==EKind::Kite?158.f:104.f):0.f;
 B.Lift=U.Altitude;
 B.Attack=FMath::Max(1.36f,B.Attack);
 return true;
}
bool RecruitGuest(AField& F,FHostile& B,float StockHP,int32 Kind)
{
 // A mode that owns its spawn order can request an ordinary species without
 // re-rolling another ticket or taking the next scheduled encounter seat.
 if(!F.P||!IsValid(B.Actor)||!Host(B.Type)||StockHP<=0||B.Maneuver.Custom()||
    Lanes::Special(B)||Kind<1||(Kind>5&&!BreakshoreFauna::Valid(Kind)))return false;
 if(!MountSpecies(F,B,StockHP,static_cast<EKind>(Kind),F.Opening.Siege.Round))return false;
 B.Actor->SetActorScale3D(FVector(B.Scale));
 B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
 Flight(F,B,0,0);
 return true;
}
bool Recruit(AField& F,FHostile& B,int Override,float OldHealth)
{
 auto& G=F.EnemyMotion;
 const bool Swarm=F.Swarm.Issuing;
 const bool Formation=Override==3&&F.Opening.Active&&F.Age<=1.61f;
 if(!G.Active||!F.Ready||!IsValid(B.Actor)||OldHealth<=0||Lanes::Special(B)||
    !Lanes::OrdinaryField(F)||!Host(B.Type)||F.Aviary.Active()||
    FParse::Param(FCommandLine::Get(),TEXT("ClassicEcology")))return false;
 const int Stage=F.P->Wave;
 const int Round=Swarm?F.Swarm.Clock.Surge:F.Opening.Siege.Round;
 const int Seats=Capacity(Stage,Swarm);
 if(Mech::Recruit(F,B,Override,OldHealth,Seats))return true;
 EKind K=EKind::Regular;
 bool Forced=false;
#if !UE_BUILD_SHIPPING
 if(F.Test&&F.TrialMode&&G.Pending>=1&&G.Pending<=5&&FParse::Param(FCommandLine::Get(),TEXT("FluxSpecies"))){
  K=static_cast<EKind>(G.Pending);G.Pending=0;Forced=true;
 }
 if(F.Test&&F.TrialMode&&BreakshoreFauna::Valid(G.Pending)&&FParse::Param(FCommandLine::Get(),TEXT("FluxBreakshoreFauna"))){
  K=static_cast<EKind>(G.Pending);G.Pending=0;Forced=true;
 }
#endif
 if(!Forced){
  if(Override>=0&&!Formation)return false;
  if(Swarm?(F.Swarm.Chief||F.Swarm.Clock.Finale):!F.BossPending)return false;
  if(!Formation&&!B.Pack.Natural)return false;
  const int Ordinal=G.Eligible++;
  K=Pick(F.Seed,Stage,Round,Ordinal,G.Released,B.Type,Swarm,Formation,G.Last);
  if(!Formation&&F.P->BreakshoreWave==Stage)if(auto* Shore=Breakshore::Find(F.GetWorld())){
   const bool Sea=Breakshore::Coast(Shore->Sites.District)>0;
   const int Id=BreakshoreFauna::Invite(F.Seed,Stage,Round,Ordinal,G.Released,G.Last,Sea);
   if(Id)K=static_cast<EKind>(Id);
  }
  if(K==EKind::Regular)return false;
  int Count=0,Twins=0;
  for(const auto& Other:F.Bots){
   if(Other.Maneuver.Custom())++Count;
   if(Other.Maneuver.Kind==K)++Twins;
  }
  if(Count>=Seats||Twins>=(K==EKind::Skitter||K==EKind::Dart?2:1))return false;
 }
 return MountSpecies(F,B,OldHealth,K,Round);
}
void Arrive(AField& F,FHostile& B,int Override)
{
 auto& Traffic=F.EnemyMotion;
 if(!Traffic.Active||Lanes::Special(B)||!IsValid(B.Actor)||!Lanes::OrdinaryField(F))return;
 const bool Swarm=F.Swarm.Issuing;
 if(!B.Maneuver.Custom()&&Override>=0&&(F.Age>1.61f||Swarm))return;
 const bool Air=B.Flying();
 if(!B.Maneuver.Custom()&&!Air&&RivetGuardMotion::Index(B.Type)<0)return;
 auto& U=B.Maneuver;
 const int Seat=Traffic.Spawned++;
 U.Enabled=true;
 if(!U.Custom())U.Ticket=LineMotion::Ticket(F.Seed,F.P->Wave,F.Opening.Siege.Round,Seat,B.Type);
 U.Paint=int(U.Ticket>>6)%4;
 U.Build=LineMotion::Size(U.Ticket);U.Direction=(U.Ticket&1)?1:-1;
 U.Style=int((U.Ticket>>11)%4u);
 U.Change=.34f+float(U.Ticket%123)*.01f;
 U.Next=.72f+float(LineMotion::Mix(U.Ticket+17u)%181u)*.01f;
 U.Profile=LineMotion::Run(U.Build);
 B.Scale=FMath::Clamp(B.Scale*LineMotion::Scale(U.Build),.77f,1.53f);
 B.HP=B.Max=B.Max*LineMotion::Health(U.Build);
 if(!Swarm&&Override<0&&F.Age>1.65f)Lanes::Select(F,B);
 B.Actor->SetActorScale3D(FVector(B.Scale));
 B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
 if(U.Custom())Flight(F,B,0,0);
}
void Plan(AField& F,FHostile& B,float Dt)
{
 auto& U=B.Maneuver;
 if(!U.Enabled||Dt<=0)return;
 auto& Body=B.Sight.Body;
 U.Elapsed+=Dt;U.Next-=Dt;U.Change-=Dt;
 U.Grace=FMath::Max(0.f,U.Grace-Dt);
 U.Recovery=FMath::Max(0.f,U.Recovery-Dt);
 Body.Land=FMath::Max(0.f,Body.Land-Dt/.22f);
 if(U.Grace<=0&&U.Elapsed>5.f)U.Rear=false;
 if(U.Custom())Think(F,B,Dt);
 if(U.Busy())return;
 if(U.Change<=0){
  const auto W=LineMotion::Mix(U.Ticket+unsigned(U.Elapsed*13.f));
  U.Change=1.28f+float(W%129)*.01f;
  if(B.Wind<=0&&B.Dash<=0&&B.Strike<=0&&(W&8))U.Direction=-U.Direction;
 }
 if(U.Grace>.05f||B.Flying()||U.Custom()||(U.Standard&&FluxStandards::Charging(B))||B.Sight.Tier==INDEX_NONE||U.Next>0||F.Age-F.EnemyMotion.LastMove<.59f||
    U.Recovery>0||B.Wind>0||B.Strike>0||B.Stun>0||B.Dash>0||B.EvadeTime>0||B.Disrupt>0||
    B.ChilledUntil>F.Age||B.Guard>0||B.Door.Narrowing||B.OrderWind||F.Orders.Slot(B)>=0||
    F.Packs.Holds(B,F.Age)||F.Calling.Hidden()||F.Dead||F.Clear||F.HP<=0||F.Age<.92f)return;
 const auto Here=F.GetActorLocation();
 const float Dist=FVector::Dist2D(B.Pos,Here);
 const auto Axis=(Here-B.Pos).GetSafeNormal2D();
 const auto Side=FVector::CrossProduct(FVector::UpVector,Axis);
 if(Dist<350.f||Dist>2430.f||FMath::Abs(Here.Z-B.Pos.Z)>214.f||!Lanes::Free(F,B.At(113),Here)){
  U.Next=.29f;return;
 }
 const int Class=LineMotion::Pace(B.Type);
 const bool Targeted=F.Aim>.32f&&(F.GetControlRotation().Vector()|-Axis)>.956;
 const unsigned W=LineMotion::Mix(U.Ticket+unsigned(U.Moves)*83u);
 const bool Hop=Class>0&&Dist>590&&((W>>2)%4u<(Class==2?3u:2u)||(!U.Moves&&B.Type==0));
 // A sustained aimed burst prompts a side step. Gunners break to the
 // open side instead of reversing on every frame of player tracking.
 const bool Respond=Targeted&&(F.Firing||B.Flash>0);
 if(!Hop&&!Respond&&B.Attack<.14f&&B.Readiness>0){U.Next=.41f;return;}
 const float Apex=Hop?(Class==2?100.f:77.f)+float(W%39):0.f;
 const float Forward=Hop?(Class==2?322.f:130.f):Dist<800.f?-127.f:Respond?-44.f:81.f;
 const float Width=Hop?(Class==2?144.f:238.f):Class==0?127.f:194.f;
 ++F.EnemyMotion.Checks;
 for(int Sign:{U.Direction,-U.Direction}){
  const auto End=F.Nav.OnFloor(B.Pos+Axis*Forward+Side*Width*Sign);
  if(!Lanes::ValidCourse(F,B,End,Apex))continue;
  U.Apex=Apex;U.Direction=Sign;U.From=B.Pos;U.Goal=End;
  U.Move=Hop?EMove::Hop:EMove::Step;
  U.Run=0;U.Delay=Hop?.14f:.07f;U.Timer=Hop?FMath::Sqrt(8.f*Apex/1790.f):Class==0?.45f:.315f;
  ++U.Moves;
  U.Next=LineMotion::Delay(U.Ticket,U.Moves)+(Class==0?1.12f:0.f);
  F.EnemyMotion.LastMove=F.Age;
  if(Hop)++F.EnemyMotion.Leap;else ++F.EnemyMotion.Slide;
  B.Readiness=0;B.Attack=FMath::Max(B.Attack,U.Timer+U.Delay+.13f);
  return;
 }
 U.Next=.57f;U.Direction=-U.Direction;
}
bool Move(AField& F,FHostile& B,float Dt)
{
 auto& U=B.Maneuver;
 if(!U.Busy())return false;
 if(U.Move==EMove::Bound)return Charge(F,B,Dt);
 auto& Body=B.Sight.Body;
 const bool Jump=U.Apex>0;
 U.Run+=Dt;
 const float P=LineMotion::Saturate((U.Run-U.Delay)/U.Timer);
 const bool Stopped=B.Stun>0||B.Disrupt>0;
 if(!Stopped&&P>0){
  const auto Dest=F.Nav.OnFloor(FMath::Lerp(U.From,U.Goal,Jump?P:LineMotion::Ease(P)));
  const auto Delta=Dest-B.Pos;
  // A spell can push a target after launch. Never snap to a stale landing
  // point, force movement through a door, or step into the player's capsule.
  const bool Open=Delta.Size2D()<=Dt*1250.+18.&&F.Nav.Walkable(Dest)&&FMath::Abs(Delta.Z)<29.&&
   FVector::DistSquared2D(F.GetActorLocation(),Dest)>125.*125.&&
   Lanes::Free(F,B.Pos+FVector(0,0,57),Dest+FVector(0,0,57));
  if(Open)B.Pos=Dest;
 }
 Body.Air=LineMotion::Height(P,U.Apex);B.Lift=Body.Air;
 Body.Climb=LineMotion::Vertical(P,U.Apex,U.Timer);
 Body.Dodge=Jump?0.f:U.Direction*FMath::Sin(P*PI);
 if(P>=1||(Stopped&&U.Run<=U.Delay)){
  Body.Air=Body.Climb=Body.Dodge=B.Lift=0;
  U.Move=EMove::None;U.Recovery=Jump?.21f:.13f;
  B.Attack=FMath::Max(B.Attack,U.Recovery);
  if(Jump&&P>=1){
   Body.Land=1.f;++F.EnemyMotion.Land;
   if(F.Tune[6]>.5f&&F.OutputCab.Applied.Compact==0&&FVector::DistSquared2D(B.Pos,F.GetActorLocation())<2100.*2100.)
    F.Motes.Emit(F,AetherFX::ECue::Skip,B.Pos+FVector(0,0,9));
  }
 }
 return true;
}
void Steer(const AField& F,const FHostile& B,bool Pursuing,FVector& Heading,float& Pace)
{
 const auto& U=B.Maneuver;
 if(!U.Enabled||U.Busy()||B.Door.Narrowing||U.Recovery>0||B.Blocked>.36f)return;
 // Leave a readable silhouette as each contact enters the opening formation.
 // Converging on a shared path cell too early can merge the two center runners.
 if(F.Opening.Active&&F.Age<.94f){
  Heading=(F.GetActorLocation()-B.Pos).GetSafeNormal2D();Pace*=.69f;return;
 }
 Pace*=U.Profile;
 if(U.Custom()){Follow(F,B,Pursuing,Heading,Pace);return;}
 const auto To=F.GetActorLocation()-B.Pos;
 const float Dist=To.Size2D();
 if(Dist<300||Dist>2880||FMath::Abs(To.Z)>220||Heading.IsNearlyZero())return;
 const auto Side=FVector::CrossProduct(FVector::UpVector,To.GetSafeNormal2D());
 const float Form=U.Style==0?.13f:U.Style==1?.24f:U.Style==2?.36f:.45f;
 const float Beat=.72f+.28f*FMath::Sin(2.6f*U.Elapsed+U.Build);
 const auto Swing=Side*U.Direction*Form*Beat*(Pursuing?1.f:.49f);
 if(!F.Nav.Walkable(B.Pos+(Heading+Swing).GetSafeNormal2D()*126.))return;
 Heading+=Swing;
 if(U.Style==1&&Pursuing)Pace*=.88f+.31f*Beat;
}
}


#if !UE_BUILD_SHIPPING
void FluxArrivalProbe(AField& F,FHostile& B,uint32 Key)
{
 // Call the production placement policy. The fixture owns the test candidate
 // and the traffic ledger, and can therefore replay arbitrary approach rolls.
 B.Maneuver.Ticket=Key;
 FluxLife::Lanes::Select(F,B);
}
#endif
