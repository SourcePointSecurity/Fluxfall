#include "VocationAction.h"
#include "SignatureLens.h"
#include "Field.h"
#include "Wildhunt.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

bool FCallingCombat::Valid(const AField& F)const
{
 return F.P&&F.Ready&&!F.Menu&&!F.Clear&&!F.Dead&&F.HP>0&&F.Wait<=0&&!F.Proof.Console&&!F.Proof.Leaving;
}
float FCallingCombat::Cooldown(const UFluxSave& P)const
{
 return FluxClasses::Roster[P.Calling()].Cooldown*(1-.01f*Tree.Value(FluxTalents::EStat::Haste,true))*(1-.03f*P.ClassCrest());
}
float FCallingCombat::Life()const
{
 return FluxClasses::Valid(Id())?FluxClasses::Roster[Id()].Duration*(1+.01f*Tree.Value(FluxTalents::EStat::Life,true)):0;
}
void FCallingCombat::Cancel(AField& F)
{
 if(Owner.IsValid())Owner->Vocation.PoweredId=INDEX_NONE;
 if(F.P)F.P->Vocation.PoweredId=INDEX_NONE;
 Work.Reset();Marks.Reset();Partner.Reset();LastTarget.Reset();
 Sequence={};AspectTargets.Reset();AspectPlate.Hide();
 for(auto& Ally:Allies)Ally=FAlly{};
 for(auto& Rig:Rigs)Rig.Hide();
 Time=Span=Elapsed=Beat=Glimmer=Lock=Grace=Aegis=Bonus=Until=Reprise=0;
 Stage=Charge=Count=Chain=Element=0;
 BeatIndex=Previous=-1;Ambush=Parry=false;Recent=0;
}
void FCallingCombat::Reset(AField& F)
{
 Cancel(F);AspectPlate.Destroy();for(auto& Rig:Rigs)Rig.Destroy();
 *this=FCallingCombat{};
}
void FCallingCombat::Bind(AField& F)
{
 if(!F.P)return;
 const auto& P=*F.P;
 if(Owner.Get()!=&P){Reset(F);Owner=F.P.Get();}
 if(Tree.Id!=P.Calling()||Tree.Build!=P.CallingBuild()){
  const float Fraction=CD/FMath::Max(1.f,Period);
  Cancel(F);NextLoad=0;Tree.Bind(P.Calling(),P.CallingBuild());
  Period=Cooldown(P);CD=Period*Fraction;
  const unsigned V=FluxClasses::Roster[Id()].Color;
  Ink=FLinearColor::FromSRGBColor(FColor((V>>16)&255,(V>>8)&255,V&255));
 }
}
bool FCallingCombat::Launch(AField& F)
{
 if(!Valid(F)||Resolving||F.Proof.Pending||!F.Eye)return false;
 Bind(F);
 if(Active()||CD>0){
  if(LastWarn<=0){LastWarn=.68f;FluxSoundAtGain(F.GetWorld(),958,.17f);}
  return false;
 }
 if(F.Proof.Active)F.Proof.Start(F);
 Cancel(F);
 F.P->Vocation.PoweredId=Id();
 Time=Span=Life();Period=CD=Cooldown(*F.P);
 Strength=1+.01f*(Tree.Value(FluxTalents::EStat::Power,true)+FluxMastery::Strength(F.P->ClassRank()));
 PowerAtStart=84.f*(1+.044f*FMath::Max(0,F.P->Level-1))*F.P->Attire.Current.Gain(FluxAttire::Tempo);
 Center=F.Nav.OnFloor(F.GetActorLocation())+FVector(0,0,9);
 Forward=F.GetControlRotation().Vector().GetSafeNormal2D();
 if(Forward.IsNearlyZero())Forward=F.GetActorForwardVector().GetSafeNormal2D();
 if(Forward.IsNearlyZero())Forward=FVector::ForwardVector;
 ++Starts;
 const bool Hand=Drive()==FluxClasses::Monk||Drive()==FluxClasses::Paladin||Drive()==FluxClasses::Cryomancer;
 F.Hands.Cue(Hand?FFluxHandRig::Cup:Id()%2?FFluxHandRig::Point:FFluxHandRig::CastOpen,Spellhand::Operator);
 // Placing a power is independent of the operator action and its cooldown.
 Start(F);
 BeginAspect(F);
 Signal(F,EWhen::Start);
 F.Flare(F.Eye->GetComponentLocation()+F.Eye->GetForwardVector()*106-F.Eye->GetRightVector()*38-F.Eye->GetUpVector()*31,
  Ink*1.6f,32,.26f,2,1.44f);
 FluxSoundAtGain(F.GetWorld(),FluxAspects::Cue(Id(),0),.64f);
 F.Duets.Arm(F);
 return true;
}
void FCallingCombat::Tick(AField& F,float Dt)
{
 if(!Valid(F)||Dt<=0)return;
 Bind(F);
 auto Drop=[Dt](float& Left){Left=FMath::Max(0.f,Left-Dt);};
 Drop(CD);Drop(LastWarn);Drop(Grace);Drop(Aegis);Drop(Lock);Drop(Until);Drop(Reprise);
 Tree.Tick(Dt);
 if(NextLoad>0&&F.Reload>0){
  // Crossing zero here would bypass the normal magazine completion path.
  F.Reload=FMath::Min(F.Reload,FMath::Max(.046f,F.Reload-NextLoad));
  NextLoad=0;
 }
 if(!Active())return;
 Elapsed+=Dt;Beat-=Dt;Glimmer-=Dt;
 for(auto& Ally:Allies)Drop(Ally.Pulse);
 Step(F,Dt);TickAspect(F,Dt);Show(F,Dt);
 if(Elapsed>=Span){
  // The end grant is paid only for a natural expiry, never on changing role.
  End(F);Signal(F,EWhen::Finish);++Ends;
  F.P->Vocation.PoweredId=INDEX_NONE;Time=0;Ambush=Parry=false;
  Marks.Reset();Partner.Reset();LastTarget.Reset();
  for(auto& Rig:Rigs)Rig.Hide();
  CD=FMath::Max(CD,1.15f);
  Sequence={};AspectPlate.Hide();AspectTargets.Reset();
  FluxSoundAtGain(F.GetWorld(),FluxAspects::Cue(Id(),3),.5f);
 }else Time=Span-Elapsed;
}

void FCallingCombat::Recover(AField& F,float Health,float Ward)const
{
 if(F.HP<=0||F.Dead)return;
 const float Max=F.P->MaxHP();
 if(Health>0&&F.HP<Max)F.HP=FMath::Min(Max,F.HP+Health*Max);
 if(Ward>0)F.Shield=FMath::Max(F.Shield,FMath::Min(.58f,Ward)*Max);
}
void FCallingCombat::Mana(AField& F,float Amount)const
{
 F.Magic.Mana=FMath::Clamp(F.Magic.Mana+Amount,0.f,F.Magic.MaxMana);
}
void FCallingCombat::Signal(AField& F,EWhen What,int School)
{
 if(!Valid(F)||Resolving)return;
 Bind(F);
 if(Active()){Act(F,What,School);AdvanceAspect(F,What);}
 if(!Tree.Build)return;
 const auto Grant=Tree.Signal(What,Active());
 if(Grant.Any())Effect(F,Grant);
}
void FCallingCombat::Effect(AField& F,const FGrant& G)
{
 ++Procs;Activated|=G.Triggered;
 Recent=G.Triggered;Until=1.45f;
 if(F.Proof.ClassLabActive())F.Proof.Talent(G.Triggered);
 Supply(F,G);
 Aegis=FMath::Max(Aegis,G.Barrier);
 if(G.Damage||G.Stun>0||G.Burn>0||G.Chill>0||G.Arc>0||G.Impulse>0||G.Soak>0||G.Blind>0||G.Draw>0){
  const auto From=F.GetActorLocation();
  Sweep(F,From,600,G.Damage*.01f,G);
  Light(F,F.Nav.OnFloor(From)+FVector(0,0,13),105,.24f,2);
 }
}
void FCallingCombat::Supply(AField& F,const FGrant& G)
{
 Recover(F,G.HP*.01f,G.Guard*.01f);
 if(G.Ammo>0){
  const int Max=F.P->Magazine();
  F.Ammo=FMath::Min(Max,F.Ammo+FMath::CeilToInt(Max*.01f*G.Ammo));
  F.Mags.Add(F.P->Equipped,F.Ammo);
 }
 if(G.Mana)Mana(F,G.Mana);
 auto Cut=[](float& Left,float Tranche){if(Left>0&&Tranche>0)Left=FMath::Max(0.f,Left-Tranche);};
 if(G.Spell>0)for(float& Wait:F.Magic.Cooldown)Cut(Wait,G.Spell);
 Cut(F.Heal,G.Heal);Cut(F.Pulse,G.Nova);Cut(F.DashCD,G.Dash);
 Cut(F.HeroCD,G.Hero);Cut(CD,G.Class);Cut(F.Pets.Cooldown,G.Pet);
 NextLoad=FMath::Max(NextLoad,G.Reload);
 auto& Weave=F.Ward.Kit.Weave;
 if(G.Cape>0&&Weave.Equipped(F)&&Weave.Rest>F.Age)Weave.Rest=FMath::Max(F.Age,Weave.Rest-G.Cape);
 if(F.Pets.Playing(F)){
  Cut(F.Pets.Link.Rest,G.Reply);
  if(G.Bond>0)F.Pets.Art.Meter.Recovery=FMath::Max(0.,F.Pets.Art.Meter.Recovery-G.Bond);
  if(G.Duet>0)F.Duets.Clock.Rest=FMath::Max(0.,F.Duets.Clock.Rest-G.Duet);
 }
 if(G.Art>0)for(auto& Slot:F.Arts.Slots)Cut(Slot.CD,G.Art);
}
void FCallingCombat::LabHit(AField& F,float Incoming)
{
 if(!F.Proof.ClassLabActive()||Incoming<=0||!Valid(F))return;
 Guard(F,Incoming);
}
void FCallingCombat::LabBreak(AField& F,FHostile& B)
{
 if(F.Proof.ClassLabActive()&&Valid(F)&&!Resolving)Down(F,B);
}

int FCallingCombat::Find(const FTarget& Actor,const AField& F)const
{
 if(!Actor.IsValid())return INDEX_NONE;
 return F.Bots.IndexOfByPredicate([&](const FHostile& B){return B.HP>0&&B.Actor==Actor.Get()&&B.Pos.Z> -1400.;});
}
bool FCallingCombat::Visible(AField& F,FVector From,FVector To,AActor* Target)const
{
 const FVector Delta=To-From;
 if(!Delta.IsNearlyZero()&&F.Squad.PanelHit(From,Delta.GetSafeNormal(),float(Delta.Size()))>=0)return false;
 FCollisionQueryParams Q(NAME_None,false,&F);
 if(Target)Q.AddIgnoredActor(Target);
 return !F.GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,Q);
}
int FCallingCombat::Look(AField& F,float Reach,float Dot,FVector Origin)const
{
 if(Origin.IsNearlyZero())Origin=F.Eye->GetComponentLocation();
 const FVector Aim=F.GetControlRotation().Vector();
 int Best=INDEX_NONE;
 double Score=4;
 for(int I=0;I<F.Bots.Num();++I){
  const auto& B=F.Bots[I];
  if(!B.Actor||B.HP<=0||B.Pos.Z< -1400.)continue;
  const auto Target=Wildhunt::Body(B),Line=Target-Origin;
  const float Distance=float(Line.Size());
  const float Facing=float(Line.GetSafeNormal()|Aim);
  if(Distance>Reach||Facing<Dot)continue;
  const double Value=Dot<=-1?Distance/Reach:(1.-Facing)*2.1+Distance/Reach*.12;
  if(Value<Score&&Visible(F,Origin,Target,B.Actor)){Best=I;Score=Value;}
 }
 return Best;
}
FVector FCallingCombat::Place(AField& F,FVector Goal)const
{
 const FVector Home=F.Nav.OnFloor(F.GetActorLocation());
 const FVector Eye=F.Eye->GetComponentLocation();
 for(int I=10;I>0;--I){
  const auto At=F.Nav.OnFloor(FMath::Lerp(Home,Goal,I*.1));
  if(F.Nav.Walkable(At)&&Visible(F,Eye,At+FVector(0,0,58)))return At+FVector(0,0,10);
 }
 return Home+FVector(0,0,10);
}
int FCallingCombat::Brand(const FHostile& B)const
{
 return Marks.IndexOfByPredicate([&](const FBrand& Tag){return Tag.Target.Get()==B.Actor;});
}
int FCallingCombat::Mark(const FHostile& B)
{
 const int N=Brand(B);
 if(N>=0)return N;
 if(!B.Actor||B.HP<=0||Marks.Num()>=8)return -1;
 FBrand Tag;Tag.Target=B.Actor;
 return Marks.Add(Tag);
}
int FCallingCombat::Pack(AField& F,FVector From,float Reach,int Max,bool AimFirst)
{
 if(AimFirst){
  const int Lead=Look(F,Reach,.18f,From);
  if(Lead>=0)Mark(F.Bots[Lead]);
 }
 while(Marks.Num()<Max&&Marks.Num()<8){
  int Pick=-1;double Best=Reach*Reach;
  for(int I=0;I<F.Bots.Num();++I){
   const auto& B=F.Bots[I];
   if(!B.Actor||B.HP<=0||B.Pos.Z< -1400.||Brand(B)>=0)continue;
   const auto T=Wildhunt::Body(B);
   const double Cost=FVector::DistSquared(T,From);
   if(Cost<Best&&Visible(F,From,T,B.Actor)){Best=Cost;Pick=I;}
  }
  if(Pick<0||Mark(F.Bots[Pick])<0)break;
 }
 return Marks.Num();
}
void FCallingCombat::Light(AField& F,FVector Point,float Radius,float Seconds,int Shape)const
{
 Radius=SignatureLens::ClipSize(Radius,float(FVector::Dist(Point,F.Eye->GetComponentLocation())),F.Eye->FieldOfView);
 if(Radius<2.f)return;
 F.Flare(Point,Ink*2.2f,Radius,Seconds,Shape,1.55f);
}
void FCallingCombat::Link(AField& F,FVector A,FVector B,float Width)const
{
 if(FVector::DistSquared(A,B)<16.)return;
 // Aim rays start at the eye. Draw their effects from the casting hand,
 // retaining the authoritative source and visibility checks for gameplay.
 const auto Eye=F.Eye->GetComponentLocation();
 if(FVector::DistSquared(A,Eye)<9.)
  A=Eye+F.Eye->GetForwardVector()*123.-F.Eye->GetRightVector()*37.-F.Eye->GetUpVector()*22.;
 if(!SignatureLens::Fit(F,A,B,Width,.14))return;
 if(Drive()==FluxClasses::Stormcaller||(Drive()==FluxClasses::Sorcerer&&Element==2))
  F.Pyro.Arc(F,A,B,FMath::Clamp(Width*.37f,.35f,1.1f),true);
 else F.TraceLight(A,B,FluxClasses::Extended(Id())?FluxArts::TraceTint(FluxAspects::Rule(Id()).Tone):(Id()+2)%5,Width,.14f);
}
void FCallingCombat::Enqueue(const FHostile& B,FVector From,float Factor,const FGrant& Status)
{
 if(Resolving||Work.Num()>=48||!B.Actor||B.HP<=0||B.Pos.Z< -1400.)return;
 const float Base=Active()?Power():84.f*(Owner.IsValid()?Owner->Attire.Current.Gain(FluxAttire::Tempo):1.f)*(1+.044f*FMath::Max(0,Owner.IsValid()?Owner->Level-1:0))*
  (1+.01f*(Tree.Value(FluxTalents::EStat::Power)+FluxMastery::Strength(Owner.IsValid()?Owner->ClassRank():1)));
 Work.Add(FWork{FTarget(B.Actor),From,Base*FMath::Max(0.f,Factor),Status});
}
int FCallingCombat::Sweep(AField& F,FVector Source,float Radius,float Factor,const FGrant& Status,float Dot,int Limit)
{
 int Taken=0;
 const auto Aim=F.GetControlRotation().Vector().GetSafeNormal2D();
 for(const auto& B:F.Bots){
  if(!B.Actor||B.HP<=0||B.Pos.Z< -1400.)continue;
  const auto End=Wildhunt::Body(B);
  const auto Delta=End-Source;
  if(Delta.SizeSquared()>double(Radius)*Radius||(Delta.GetSafeNormal2D()|Aim)<Dot)continue;
  if(!Visible(F,Source,End,B.Actor))continue;
  Enqueue(B,Source,Factor,Status);
  if(++Taken>=Limit)break;
 }
 return Taken;
}
void FCallingCombat::ApplyStatus(AField& F,FHostile& B,const FWork& Task)
{
 const auto& G=Task.Status;
 const bool Protected=B.Boss()||B.Giant||B.Pursuit.Kind||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind;
 if(G.Stun>0&&!Protected&&!F.Proof.Active){
  B.Stun=FMath::Max(B.Stun,G.Stun);B.Wind=B.Dash=0;
 }
 if(G.Chill>0)B.ChilledUntil=FMath::Max(B.ChilledUntil,F.Age+G.Chill);
 if(G.Arc>0)B.ArcUntil=FMath::Max(B.ArcUntil,F.Age+G.Arc);
 if(G.Soak>0)B.SoakedUntil=FMath::Max(B.SoakedUntil,F.Age+G.Soak);
 if(G.Blind>0&&!Protected&&!B.Moon.Active&&!F.Proof.Active){
  B.Disrupt=FMath::Max(B.Disrupt,G.Blind);
  B.Attack=FMath::Max(B.Attack,G.Blind);
  B.Wind=B.Readiness=0;B.OrderWind=false;
 }
 if(G.Burn>0){
  const float Heat=(6.f+.34f*F.P->Level)*Strength;
  if(B.Burn<=0||B.HeatDamage<=Heat){B.HeatSource=INDEX_NONE;B.HeatDamage=Heat;}
  B.Burn=FMath::Max(B.Burn,G.Burn);
 }
 const float Impulse=G.Draw>FMath::Abs(G.Impulse)?-G.Draw:G.Impulse;
 if(Impulse!=0&&!Protected&&!B.Flying()&&!F.Proof.Active){
  const auto Dir=(B.Pos-Task.Origin).GetSafeNormal2D()*(Impulse<0?-1.:1.);
  float Distance=FMath::Min(400.f,FMath::Abs(Impulse)*100.f);
  if(Impulse<0)Distance=FMath::Min(Distance,FMath::Max(0.f,float(FVector::Dist2D(B.Pos,Task.Origin))-64.f));
  for(int I=0;I<16&&Distance>.01f;++I){
   const auto Next=F.Nav.OnFloor(B.Pos+Dir*FMath::Min(25.f,Distance));
   Distance-=25.f;
   if(!F.Nav.Walkable(Next)||FMath::Abs(Next.Z-B.Pos.Z)>28.||
    !Visible(F,B.Pos+FVector(0,0,75),Next+FVector(0,0,75),B.Actor))break;
   B.Pos=Next;
  }
 }
}
void FCallingCombat::Flush(AField& F)
{
 if(Resolving||Work.IsEmpty())return;
 if(!Valid(F)){Work.Reset();return;}
 TGuardValue<bool> Fence(Resolving,true);
 TGuardValue<bool> Spell(F.Proof.SpellContact,true);
 for(const auto& Task:Work){
  if(!Valid(F))break;
  const int I=Find(Task.Target,F);
  if(I<0)continue;
  auto& B=F.Bots[I];
  const auto EndAt=Wildhunt::Body(B);
  if(!Visible(F,Task.Origin,EndAt,B.Actor)){++Misses;continue;}
  ApplyStatus(F,B,Task);
  if(Task.Power<=0)continue;
  float Hit=B.Boss()?FMath::Min(Task.Power,B.Max*.033f):Task.Power;
  if(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave)
   Hit=FMath::Min(Hit,B.HP-1.f);
  if(Hit<=0)continue;
  ++Assaults;Delivered+=Hit;
  if(Assaults%3==1)Light(F,EndAt,35,.17f);
  F.Damage(I,Hit);
 }
 Work.Reset();
}
