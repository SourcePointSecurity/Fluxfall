#include "Redoubt.h"
#include "Field.h"
#include "WatchPlan.h"
#include "RedoubtRig.h"
#include "AudioFX.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace FluxContact
{
 bool Path(AField* Field,FVector From,FVector To);
 bool GuardPost(AField& F,FVector Old,FVector Travel,FVector& PreviousPawn,float Dt,float Seconds,float Damage,bool Final);
 FVector SafeStep(const FFluxNav& Nav,FVector Pos,FVector Desired,FVector Route,double Distance);
}
namespace WatchPosts
{
 const FLinearColor Amber{2.38f,.78f,.12f},Aqua{.10f,2.1f,1.62f},Rose{2.66f,.32f,.56f},Iris{1.76f,.6f,2.42f};
 const FVector Cap(0,0,139);
 struct FCharge{FVector A,B;float Age=0,Duration=.6f,Flash=0;int Loss=0;FVector PreviousPawn=FVector::ZeroVector;};
 bool Line(AField& F,FVector From,FVector To){return FluxContact::Path(&F,From,To);}
}
struct FRedoubtSite
{
 FFluxNav Path;
 RedoubtRig::FMachine Motor[6];
 TArray<WatchPosts::FCharge,TInlineAllocator<10>> Shells;
 FRotator Look{0,0,0};
 float Time=0,Fire[6]{},User[3]{},Glow=0;
 bool Bound=true;
};

void FRedoubt::Clear()
{
 if(Stand){
  for(auto& M:Stand->Motor)M.Clear();
  Stand.Reset();
 }
}

#if !UE_BUILD_SHIPPING
bool FRedoubt::DelayPostsForImpactTrial(const AField& F)
{
 if(!F.Test||!F.TrialMode||!Stand||!Active()||Shop)return false;
 for(float& Timer:Stand->User)Timer=FMath::Max(Timer,4.f);
 return true;
}
bool FRedoubt::ArtReady()const
{
 if(!Stand||!Stand->Bound)return false;
 for(auto& M:Stand->Motor)if(!M.Alive())return false;
 return true;
}
#endif

void FRedoubt::Start(AField& F)
{
 const auto* S=WatchPlan::Read(F.GetWorld());
 F.Left=0;F.Spawn=99999;F.BossPending=false;
 if(!S||S->Id!=Area||!Valid(F)){
  Closing=true;F.Clear=true;F.Wait=2.2f;Shop=false;
  Say(TEXT("The site is unavailable. Your checkpoint is safe."));return;
 }
 Stand=MakeShared<FRedoubtSite>();
 auto& A=*Stand;
 // A private flow map stays pointed at the generator even if the player
 // retreats to another floor. The regular enemies use the player map.
 A.Path=F.Nav;A.Path.Update(S->Center);
 for(int I=0;I<6;++I){
  const FVector Anchor=I==0?S->Center:I==4?S->Console:I==5?S->Chest:S->Defense[I-1];
  const float Yaw=I==2?135.f:I==3?-135.f:I>=4?-90.f:0.f;
  if(!A.Motor[I].Bind(F,static_cast<RedoubtRig::EUnit>(I),Anchor,Yaw))A.Bound=false;
 }
 const FRotator Start(0,0,0);
 F.SetActorLocationAndRotation(S->Player+FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),Start,
    false,nullptr,ETeleportType::TeleportPhysics);
 if(F.Controller)F.Controller->SetControlRotation(Start);
 F.GetCharacterMovement()->StopMovementImmediately();
 F.Chart=F.Menu=Shop;
 F.Nav.Update(F.GetActorLocation());
 Delay=Plan.Delay(-1);Core=Ticket.Core;
 WatchPlan::Set(F.GetWorld(),Plan.Lanes,Ticket.Wave,!Shop,false);
 Pose(F,0);
}

void FRedoubt::Pose(AField& F,float Dt)
{
 if(!Stand)return;
 auto& A=*Stand;
 A.Time+=Dt;
 for(int I=0;I<6;++I){
  auto& M=A.Motor[I];
  if(!M.Alive())continue;
  const int Grade=I==0?1+(Ticket.Wave-1)/6:I>=4?1:Ticket.Rank[I-1];
  A.Fire[I]=FMath::Max(0.f,A.Fire[I]-Dt*(I==1?4.6f:2.9f));
  const bool Charge=I==0?Core>0:I==4?Shop:I==5?Receipt.Id>=0:Grade>0;
  M.Update(A.Time,Grade,I==1?A.Look:FRotator::ZeroRotator,A.Fire[I],I==0?Core*.01f:1.f,Charge?1.f:0.f);
 }
 if(A.Bound||A.Glow>0){A.Glow-=Dt;return;}
 // Missing optional meshes never hide an active defense.
 A.Glow=.29f;
 const auto* S=WatchPlan::Read(F.GetWorld());if(!S)return;
 for(int I=0;I<4;++I)if(!A.Motor[I].Alive()&&(!I||Ticket.Rank[I-1]))
  F.Flare((I?S->Defense[I-1]:S->Center)+WatchPosts::Cap,WatchPosts::Aqua,I?62:156,.35f,1,.91f);
}

void FRedoubt::Place(AField& F,FHostile& B)
{
 using namespace RedoubtWave;
 const auto* S=WatchPlan::Read(F.GetWorld());
 if(!S)return;
 const int Lane=Arrival.Gate,Index=2*Lane;
 FVector At=Arrival.Job==Commander?S->Boss:Arrival.Anchor==2?S->Flank[Lane]:S->Spawn[Index+Arrival.Anchor];
 auto Crowded=[&F](const FVector& Point){
  if(FVector::DistSquared2D(Point,F.GetActorLocation())<740.*740.)return true;
  return F.Bots.ContainsByPredicate([&](const FHostile& Other){return FVector::DistSquared(Point,Other.Pos)<195.*195.;});
 };
 if(Arrival.Job!=Commander&&Crowded(At)){
  for(FVector Offer:{S->Spawn[Index],S->Spawn[Index+1],S->Flank[Lane]})if(!Crowded(Offer)){At=Offer;break;}
 }
 B.Breach.Role=Arrival.Job;B.Breach.Door=Lane;
 B.Pos=B.Prev=At;B.Turn=float((S->Center-At).Rotation().Yaw);
 B.Lock=S->Center+WatchPosts::Cap;
 const int Wave=Ticket.Wave;
 const float Grow=B.Boss()?1.11f+.022f*Wave:.90f+.037f*Wave;
 B.HP=B.Max=B.Max*Grow;
 if(Arrival.Running()){B.StitchProtected=true;B.Variant=1;B.Scale*=.92f;}
 else if(!B.Boss()&&!Arrival.Breach()&&Wave>4&&Issued%4==3)B.Variant=1+(Issued+Wave+Area)%3;
 if(B.Breach.Heading())B.Attack=0;
 F.Flare(At+FVector(0,0,98),Arrival.Running()?WatchPosts::Amber:B.Boss()?WatchPosts::Iris:WatchPosts::Rose,
   B.Boss()?310:128,.5f,1,1.28f);
 if(Arrival.Running()){
  FluxWorldSound(F.GetWorld(),719,B.At(120),.66f,10500);
  Say(TEXT("Gold runner     /     Stop its first shot for +6 scrap"),2.85f);
 }
}

void FRedoubt::Down(AField& F,const FHostile& B)
{
 if(B.Breach.Door<0)return;
 ++Downed;
 if(B.Breach.Role==RedoubtWave::Carrier&&!Slipped){
  Runner=true;
  FluxSoundAtGain(F.GetWorld(),719,.62f);
  F.Flare(B.At(120),WatchPosts::Amber,144,.41f,2,1.5f);
  Say(TEXT("Runner stopped     +6 scrap if you hold"),2.45f);
 }
 if(B.Boss())Say(TEXT("Commander down     /     Clear the remaining lanes"),2.5f);
}

bool FRedoubt::March(AField& F,FHostile& B,float Dt)
{
 using namespace WatchPosts;
 using namespace RedoubtWave;
 if(!Stand)return false;
 auto& A=*Stand;auto& R=B.Breach;
 const FVector Origin=B.Pos;
 B.Flash=FMath::Max(0.f,B.Flash-Dt);B.Strike=FMath::Max(0.f,B.Strike-Dt);
 R.Recovery=FMath::Max(0.f,R.Recovery-Dt);R.Light-=Dt;
 if(R.Broken(B.HP,B.Max,B.Stun)){
  ++Stops;R.Interrupt(.85f);B.Wind=0;
  F.Flare(B.At(132),Aqua,96,.22f,1,1.6f);
  FluxWorldSound(F.GetWorld(),721,B.At(135),.33f,3200);
 }
 B.Stun=FMath::Max(0.f,B.Stun-Dt);
 auto& Rig=A.Motor[3];
 const auto* Site=WatchPlan::Read(F.GetWorld());
 if(!Site)return false;
 const FVector Target=Site->Center+Cap;
 const float Distance=float(FVector::Dist2D(B.Pos,Target));
 B.Lock=Target;
 if(B.Stun<=0&&R.Recovery<=0&&R.Active<=0&&Distance<=Range(R.Role)&&
     FMath::Abs(B.Pos.Z-Site->Center.Z)<100&&Line(F,B.At(95),Target)){
  R.Active=.001f;R.Locked=B.HP;
  B.WindMax=Channel(R.Role);B.Wind=B.WindMax;
  const int Tier=Ticket.Rank[2];
  if(Tier>0&&A.User[2]<=0){
   const FVector Decoy=Rig.Alive()?Rig.Muzzle():Site->Defense[2]+Cap;
   if(FVector::DistSquared(Decoy,B.At(94))<FMath::Square(1750.+400.*Tier)&&Line(F,B.At(94),Decoy)){
    R.Decoy=true;A.User[2]=9.7f-2.f*Tier;A.Fire[3]=1;
    F.Flare(Decoy,Iris,135,.49f,1,1.35f);
    FluxWorldSound(F.GetWorld(),713,Decoy,.65f);
#if !UE_BUILD_SHIPPING
    ++Diverted;
#endif
   }
  }
  R.Light=0;
  if(!R.Decoy)FluxWorldSound(F.GetWorld(),714,B.At(135),.52f,5500);
 }
 if(R.Active>0&&B.Stun<=0){
  const FVector Mark=R.Decoy?(Rig.Alive()?Rig.Muzzle():Site->Defense[2]+Cap):Target;
  B.Lock=Mark;R.Active+=Dt;
  B.Wind=FMath::Max(0.f,B.WindMax-R.Active);
  if(R.Light<=0){
   const float Power=FMath::Clamp(R.Active/B.WindMax,0.f,1.f);
   R.Light=.095f;
   F.TraceLight(B.At(114),Mark,R.Decoy?1:3,1.25f+Power*1.1f,.112f);
   F.Flare(B.At(125),R.Decoy?Iris:Rose,34+Power*38,.13f,2,1.25f);
  }
  if(B.Wind<=0){
   if(R.Decoy){
    A.Fire[3]=1;F.Flare(Mark,Iris,184,.4f,2,1.29f);
    B.Stun=.32f+.24f*Ticket.Rank[2];++Stops;
   }else if(Line(F,B.At(99),Mark)){
    const FVector Source=B.At(99);
    A.Shells.Add(FCharge{Source,Mark,0,FMath::Clamp(float(FVector::Dist(Source,Mark))/746.f,.47f,1.48f),
       0,Punch(R.Role,Ticket.Wave),F.GetActorLocation()});
    if(R.Role==Carrier)Slipped=true;
   }
   B.Strike=.36f;R.Interrupt(1.62f);
  }
 }else if(B.Stun<=0&&Distance>Range(R.Role)*.83f){
  const FVector Goal=A.Path.Direction(B.Pos);
  FVector Dir=Goal;
  // Allow a blocked pair to separate, then fall back to the tested path.
  if(R.Idle<.6f)for(const auto& Other:F.Bots){
   if(&Other==&B)continue;
   const FVector Gap=B.Pos-Other.Pos;
   if(Gap.SizeSquared()<134.*134.)Dir+=Gap.GetSafeNormal2D()*.47f;
  }
  const float SpeedNow=Speed(R.Role,Ticket.Wave)*(B.Disrupt>0?.52f:1.f);
  const FVector Shift=FluxContact::SafeStep(A.Path,B.Pos,Dir,Goal,Dt*SpeedNow);
  B.Pos=A.Path.OnFloor(B.Pos+Shift);
  if(Shift.SizeSquared2D()<Dt*Dt*1600.)R.Idle+=Dt;else R.Idle=0;
  if(R.Idle>1.8f){
   // A nav seam must not trap the final survivor. It will challenge the
   // player via the ordinary combat AI, without returning to a blocked lane.
   R.Past=true;R.Role=Pressure;B.Attack=.89f;B.Wind=0;
  }
  if(!Shift.IsNearlyZero())B.Lock=B.Pos+Shift.GetSafeNormal2D()*770.;
 }
 if(R.Role==Carrier&&!Slipped&&R.Active<=0&&R.Light<=0){
  F.Flare(B.At(194),Amber,52,.29f,1,1.25f);R.Light=.21f;
 }
 F.Anim(B,Dt,Dt>0?float(FVector::Dist2D(B.Pos,Origin)/Dt):0.f);
 return true;
}

void FRedoubt::Engine(AField& F,float Dt)
{
 using namespace WatchPosts;
 if(!Stand||!Active())return;
 const auto* S=WatchPlan::Read(F.GetWorld());
 if(!S)return;
 auto& A=*Stand;
 for(float& T:A.User)T=FMath::Max(0.f,T-Dt);
 Alarm=FMath::Max(0.f,Alarm-Dt);
 for(int N=A.Shells.Num()-1;N>=0;--N){
  auto& Bolt=A.Shells[N];
  const FVector Old=FMath::Lerp(Bolt.A,Bolt.B,Bolt.Age/Bolt.Duration);
  const float Seconds=FMath::Min(Bolt.Duration-Bolt.Age,Dt);
  Bolt.Age=FMath::Min(Bolt.Duration,Bolt.Age+Dt);Bolt.Flash-=Dt;
  const FVector Spot=FMath::Lerp(Bolt.A,Bolt.B,Bolt.Age/Bolt.Duration);
  if(FluxContact::GuardPost(F,Old,Spot-Old,Bolt.PreviousPawn,Dt,Seconds,5.85f+Bolt.Loss*.38f,Bolt.Age>=Bolt.Duration)){
   FluxSoundAtGain(F.GetWorld(),721,.42f);
   ++Stops;Say(TEXT("Intercepted    /    Generator safe"),1.2f);
   A.Shells.RemoveAtSwap(N);continue;
  }
  if(Bolt.Age>=Bolt.Duration){
   Core=RedoubtWave::ClampCore(Core,Bolt.Loss);
   A.Fire[0]=1;F.Flare(Spot,Rose,221,.47f,1,1.44f);
   F.Burst(Spot,15);FluxSoundAtGain(F.GetWorld(),715,.69f);
#if !UE_BUILD_SHIPPING
   ++Smashed;
#endif
   Say(FString::Printf(TEXT("Generator hit     /     %d%% remaining"),Core),1.66f);
   if(Alarm<=0&&Core<=35){Alarm=5;FluxSoundAtGain(F.GetWorld(),716,.63f);}
   A.Shells.RemoveAtSwap(N);continue;
  }
  if(Bolt.Flash<=0){
   const FVector Tail=(Spot-Bolt.A).GetClampedToMaxSize(62.);
   F.TraceLight(Spot-Tail,Spot,3,9,.082f);F.Flare(Spot,Rose,48,.08f,0,1.12f);Bolt.Flash=.049f;
  }
 }
 if(Core<=0||F.HP<=0)return;
 // Compute defense target priorities after every enemy has moved. A
 // closer charger gets precedence over a distant marksman, never a boss.
 const int FrozenRank=Ticket.Rank[1];
 if(FrozenRank>0&&A.User[1]<=0){
  const auto& Rig=A.Motor[2];
  const FVector Home=Rig.Alive()?Rig.Muzzle():S->Defense[1]+FVector(0,0,105);
  const double Range=1760.+FrozenRank*513.;
  TArray<int,TInlineAllocator<16>> Hits;
  for(int I=0;I<F.Bots.Num();++I){
   const auto& B=F.Bots[I];
   if(B.Boss()||B.Stun>.25f||FVector::DistSquared(Home,B.At(95))>Range*Range||!Line(F,Home,B.At(95)))continue;
   Hits.Add(I);
  }
  Hits.Sort([&](int I,int J){
   const auto& X=F.Bots[I];const auto& Y=F.Bots[J];
   if((X.Breach.Active>0)!=(Y.Breach.Active>0))return X.Breach.Active>0;
   return FVector::DistSquared(X.Pos,S->Center)<FVector::DistSquared(Y.Pos,S->Center);
  });
  if(Hits.Num()){
   A.Fire[2]=1;A.User[1]=7.1f-FrozenRank*.83f;
   F.Flare(Home,Aqua,137,.31f,1,1.97f);
   FluxWorldSound(F.GetWorld(),FrozenRank<3?711:712,Home,.52f);
   for(int I=0;I<FMath::Min(Hits.Num(),FrozenRank+1);++I){
    auto& B=F.Bots[Hits[I]];
    B.Stun=FMath::Max(B.Stun,.67f+.38f*FrozenRank);
    B.Disrupt=FMath::Max(B.Disrupt,1.9f+.55f*FrozenRank);
    F.TraceLight(Home,B.At(95),1,4,.18f);
    F.Flare(B.At(80),Aqua,72,.27f,2,1.7f);
#if !UE_BUILD_SHIPPING
    ++Frozen;
#endif
   }
  }else A.User[1]=.135f;
 }
 const int Tier=Ticket.Rank[0];
 if(Tier<=0)return;
 const FVector Pivot=S->Defense[0]+FVector(0,0,136.6);
 const double Scope=2480.+685.*Tier;
 int Picked=-1;double Low=1.e18;
 for(int I=0;I<F.Bots.Num();++I){
  const auto& B=F.Bots[I];
  if(B.Boss())continue;
  const FVector Target=B.At(114);
  const double Size=FVector::DistSquared(Pivot,Target);
  if(Size>Scope*Scope||Size<148.*148.)continue;
  const double Cost=FVector::Dist(Target,S->Center)+(B.Breach.Heading()?0:4010.)-(B.Breach.Active>0?3020.:0.);
  if(Cost>=Low)continue;
  const double Pitch=(Target-Pivot).Rotation().Pitch;
  if(Pitch< -42.||Pitch>72.||!Line(F,Pivot,Target))continue;
  Picked=I;Low=Cost;
 }
 if(Picked<0){
  A.Look=FMath::RInterpConstantTo(A.Look,FRotator(6.,FMath::Sin(A.Time*.53f)*63.,0.),Dt,91.f);
  return;
 }
 const FVector Spot=F.Bots[Picked].At(114);
 const FRotator Aim=(Spot-Pivot).Rotation();
 A.Look=FMath::RInterpConstantTo(A.Look,Aim,Dt,215.f+Tier*34.f);
 if(A.User[0]<=0&&A.Look.Equals(Aim,3.8f)){
  auto& Turret=A.Motor[1];
  if(Turret.Alive())Turret.Update(A.Time,Tier,A.Look,0,1,1);
  const FVector Bore=Turret.Alive()?Turret.Muzzle():Pivot+A.Look.Vector()*60;
  if(!Line(F,Bore,Spot))return;
  A.User[0]=RedoubtWave::FirePeriod(Tier);A.Fire[1]=1;
  F.TraceLight(Bore,Spot,0,2.2f,.076f);
  F.Flare(Bore,Amber,73,.085f,2,1.29f);
  F.Flare(Spot,Amber,38,.115f,1,1.41f);
  FluxWorldSound(F.GetWorld(),Tier<3?709:710,Bore,.31f,4800);
#if !UE_BUILD_SHIPPING
  ++Fired;
#endif
  // Keep fixed hit counts across operator levels without one-shotting
  // prepared raiders. Kills use normal experience and pickup handling.
  F.Damage(Picked,F.Bots[Picked].Max*(.101f+.024f*Tier));
 }
}

void FRedoubt::Finish(AField& F)
{
 if(Closing||Cashed)return;
 const auto TraceSlip=Confluence::Observe(*F.P,Confluence::Battery);
 if(!Valid(F)||!RedoubtBank::Bank(*F.P,Ticket,Core,Runner,Receipt)){
  Closing=true;Say(TEXT("Unchanged checkpoint. Return to the Atlas."),4.1f);
 }else{
  F.Trek.BonusCard.Deposit(F,TraceSlip);
  Cashed=true;Closing=Receipt.Final;
  F.Store();F.SavePending=false;
  if(F.SaveFail)Say(TEXT("Save failed. Retry from your next briefing."),4.4f);
  FluxSoundAtGain(F.GetWorld(),Receipt.Id>=0?720:718,.78f);
  if(Stand)Stand->Fire[5]=1;
  const auto* S=WatchPlan::Read(F.GetWorld());
  if(S){
   F.Flare(S->Center+WatchPosts::Cap,WatchPosts::Aqua,325,.86f,1,1.74f);
   F.Flare(S->Chest+FVector(0,0,98),WatchPosts::Amber,164,.93f,1,1.34f);
  }
  WatchPlan::Set(F.GetWorld(),0,Ticket.Wave,false,true);
  Briefing=!Closing;
 }
 F.Magic.EndPack();F.Clear=true;
 F.Wait=Closing?5.8f:Receipt.Id>=0?3.9f:1.95f;
 Pose(F,0);
}

void FRedoubt::Step(AField& F,float Dt)
{
 if(!Stand||Closing||Cashed||Defeat||Shop||F.Dead||F.Clear||Dt<=0)return;
 Since+=Dt;Delay-=Dt;Hint=FMath::Max(0.f,Hint-Dt);
 Engine(F,Dt);Pose(F,Dt);
 if(F.HP<=0)return;
 if(Core<=0){
  Defeat=Briefing=F.Dead=true;
  F.Wait=3.9f;F.Magic.EndPack();
  WatchPlan::Set(F.GetWorld(),0,Ticket.Wave,false,false);
  FluxSoundAtGain(F.GetWorld(),717,.84f);
  F.Burst(WatchPosts::Cap,38);F.Flare(WatchPosts::Cap,WatchPosts::Rose,435,.72f,2,1.71f);
  // Individual XP and pickups survive. No wave reward or core loss is banked.
  F.Store();F.SavePending=false;
  return;
 }
 if(Issued<Plan.Total&&Delay<=0&&F.Bots.Num()<Plan.Live()){
  Arrival=Plan.Pick(Issued);
  F.Left=1;F.AddBot(Arrival.Actor);F.Left=0;
  if(Arrival.Job==RedoubtWave::Commander){
   FluxSoundAtGain(F.GetWorld(),714,.7f);
   Say(TEXT("Commander on site    /    Watch for a breach"),2.7f);
  }
  Delay=Plan.Delay(Issued++);
 }
 int Attacking=0,Mask=0;
 for(const auto& B:F.Bots)if(B.Breach.Door>=0){
  Mask|=1<<B.Breach.Door;
  Attacking+=int(B.Breach.Active>0&&!B.Breach.Decoy);
 }
 Threat=Attacking+Stand->Shells.Num();
 if(Issued<Plan.Total){
  Mask|=1<<Plan.Lane(Issued);
  if(!Issued)Mask=Plan.Lanes;
 }
 WatchPlan::Set(F.GetWorld(),Mask,Ticket.Wave,true,false);
 if(Issued==Plan.Total&&!F.Bots.Num()&&!Stand->Shells.Num()){
  Quiet+=Dt;
  if(Quiet>=.42f)Finish(F);
 }else Quiet=0;
}
