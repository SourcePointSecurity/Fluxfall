#include "SpellEvolution.h"
#if FLUX_SPELL_EVOLUTIONS
#include "Field.h"
#include "Wildhunt.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"

namespace SpellEvo
{
 static bool Kit(const AField& F)
 {
  if(!F.P||!F.Eye||!F.Ready||F.Menu||F.Dead||F.Clear||F.HP<=0||F.Wait>0||F.Showcase||
    F.AirGate.Open||F.Proof.Leaving||F.Proof.Console||F.Proof.Pending||F.Proof.Exercise.Enabled||
    F.Trek.Choosing(F)||F.Swarm.Resting(F)||!F.GetWorld())return false;
  if(!F.Proof.Active)return true;
  return F.P!=F.Story&&(F.Proof.GardenActive()||
   (F.Proof.ClassLabActive()&&!F.Proof.Current.Interrupted&&!F.Proof.Current.Done));
 }
 static FPlot Lay(AField& F,FVector Where,FVector Way)
 {
  FPlot Plot;
  Plot.Center=Where;
  Plot.Ahead=Way.GetSafeNormal2D();
  if(Plot.Ahead.IsNearlyZero())Plot.Ahead=F.GetControlRotation().Vector().GetSafeNormal2D();
  if(Plot.Ahead.IsNearlyZero())Plot.Ahead=FVector::ForwardVector;
  Plot.Right=FVector(-Plot.Ahead.Y,Plot.Ahead.X,0);
  Plot.Floor=FMath::Clamp(F.Nav.OnFloor(Where).Z-Where.Z,-162.,-34.);
  return Plot;
 }
 static FContact Sample(AField& F,const FHostile& B,FVector Where)
 {
  const bool Protected=B.Boss()||B.Giant||B.Patrol.Kind||B.Pursuit.Kind||B.Caravan.Kind||B.Court.Kind;
  return {B.HP,B.Max,float(FVector::Dist(Where,F.Eye->GetComponentLocation())),Protected,
          B.ChilledUntil>F.Age,false};
 }
}

bool FSpellEvolution::IsCurrent(const AField& F)const
{
 return Owner.IsValid()&&F.P.Get()==Owner.Get()&&F.P->Hero==Hero&&F.P->Wave==Wave&&
  F.Proof.Active==Training&&F.P->SpellSlot(0)==Left&&F.P->SpellSlot(1)==Right&&
  F.P->EvolutionCode(Left)==LeftCode&&F.P->EvolutionCode(Right)==RightCode;
}
bool FSpellEvolution::Playing(const AField& F)const
{
 return IsCurrent(F)&&SpellEvo::Kit(F)&&(!F.Proof.ClassLabActive()||F.Proof.Current.Live());
}
bool FSpellEvolution::Target(const AField& F,const FHostile& B)const
{
 return F.P&&IsValid(B.Actor)&&B.HP>0&&B.Max>0&&!B.Cloaked&&!B.Moon.Active&&B.Pos.Z> -1400.&&
  !(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave);
}
void FSpellEvolution::Cancel()
{
 ++Generation;
 if(!Generation)Generation=1;
 Owner.Reset();Passes.Reset();Link={};Ring={};
 Issued=0;NoteTime=0;Receipt.Reset();
 Hide();
}
SpellEvo::FSeed FSpellEvolution::Pay(AField& F,int Id,float Power,FVector Direction)
{
 if(Resolving||!SpellEvo::Valid(Id)||!SpellEvo::Kit(F)||!(Power>0&&FMath::IsFinite(Power)))return {};
 const int First=F.P->SpellSlot(0),Second=F.P->SpellSlot(1);
 if(Id!=First&&Id!=Second)return {};
 if(!IsCurrent(F)||Issued==MAX_uint32){
  if(Owner.IsValid()||Issued||Pending()||Link.Live())Cancel();
  const int FirstScript=F.P->EvolutionCode(First),SecondScript=F.P->EvolutionCode(Second);
  if(!FirstScript&&!SecondScript)return {};
  Owner=F.P.Get();Wave=F.P->Wave;Hero=F.P->Hero;
  Training=F.Proof.Active;Left=First;Right=Second;
  LeftCode=FirstScript;RightCode=SecondScript;
 }
 const SpellEvo::FPlan Plan{Id,Id==Left?LeftCode:RightCode};
 return {{Plan,++Issued,Power},Direction,Generation};
}
void FSpellEvolution::Queue(AField& F,SpellEvo::FPlan Plan,float Power,const SpellEvo::FPlot& Plot,
                            TWeakObjectPtr<AActor> Actor,bool Reply,double Span)
{
 if(Passes.Num()>=MaxPasses||!Plan.Set()||(Reply&&!Plan.Relay()))return;
 auto& Pass=Passes.AddDefaulted_GetRef();
 Pass.Action.Move={Plan,Reply,Span};
 Pass.Power=Power;Pass.Source=Actor;Pass.Place=Plot;
 if(Reply){
  ++Linked;
  Receipt=FString(ANSI_TO_TCHAR(Plan.Name(true)));
  NoteTime=1.42f;
 }else{
  ++Fired;
  if(auto* CueSource=FluxWorldSound(F.GetWorld(),Plan.Sound(),Plot.Center,.46f,3370))
   if(Plan.Speed()!=1.)CueSource->SetPitchMultiplier(float(1./Plan.Speed()));
 }
}
void FSpellEvolution::Touch(AField& F,SpellEvo::FSeed& Seed,TWeakObjectPtr<AActor> Actor,FVector Contact)
{
 // This is called only after positive loss from a primary spell hit.
 // No nested damage is dispatched from here. Spheres, wolves and sustained
 // casts all share the same ticket, including their later impacts.
 auto& Ticket=Seed.Ticket;
 if(Resolving||!Ticket.Fresh()||!Seed.Generation||Seed.Generation!=Generation||
    !Playing(F)||Contact.ContainsNaN()||!Ticket.Take())return;
 const auto Plot=SpellEvo::Lay(F,Contact,Seed.Bearing);
 const auto Gap=Plot.Center-Ring.Center;
 bool Answered=false;
 if(Link.Answers(Ticket,Gap.SizeSquared())&&F.Calling.Visible(F,Ring.Center,Contact,Actor.Get())){
  const auto From=SpellEvo::Lay(F,Contact,Gap);
  Queue(F,Link.Plan,Link.Power,From,Actor,true,Gap.Size2D());
  Link={};Answered=true;
 }
 if(!Ticket.Plan.Set())return;
 ++Started;
 Queue(F,Ticket.Plan,Ticket.Power,Plot,Actor,false,0.);
 // A reply cannot also open an infinite relay. Count casts already in
 // flight when the mark is placed, even if they have yet to land.
 if(!Answered&&Link.Open(Ticket,Issued))Ring=Plot;
}
void FSpellEvolution::Sweep(AField& F,SpellEvo::FPass& Pass,int Step)
{
 const auto& Action=Pass.Action.Move;
 const auto& Plan=Action.Plan;
 const auto Area=Action.Trace(Step);
 const auto& Here=Pass.Place;
 const int Count=Plan.Count(Action.Reply);
 if(!Area.Count||Pass.Result.Hits>=Count)return;
 auto Includes=[&](const FHostile& B){
  if(!Target(F,B)||Pass.Used(B.Actor))return false;
  const FVector End=Wildhunt::Body(B);
  if(!Area.Contains(Here.Local(End),End.Z-Here.Center.Z))return false;
  if(!F.Calling.Visible(F,Here.Center,End,B.Actor)||
     !F.Calling.Visible(F,F.Eye->GetComponentLocation(),End,B.Actor)){
   ++Blocked;return false;
  }
  return true;
 };
 struct FPick {TWeakObjectPtr<AActor> Actor;double Weight;};
 TArray<FPick,TInlineAllocator<16>> Targets;
 for(const auto& Bot:F.Bots){
  if(!Includes(Bot))continue;
  const auto Dist=FVector::DistSquared(Here.Center,Wildhunt::Body(Bot));
  Targets.Add(FPick{Bot.Actor,Pass.Source.Get()==Bot.Actor?-1.:Dist});
 }
 Targets.StableSort([](const FPick& A,const FPick& B){return A.Weight<B.Weight;});
 for(const auto& Pick:Targets){
  if(!Playing(F)||Pass.Result.Hits>=Count)break;
  const int Index=F.Calling.Find(Pick.Actor,F);
  if(Index==INDEX_NONE||!Includes(F.Bots[Index]))continue;
  const auto At=Wildhunt::Body(F.Bots[Index]);
  const auto Victim=SpellEvo::Sample(F,F.Bots[Index],At);
  const float Power=SpellEvo::Damage(Plan,Pass.Power,Victim,Action.Reply);
  if(Power<=0)continue;
  const int K=Plan.School;
  const float Before=F.Magic.DamageDone[K];
  bool Confirmed=false;
  {
   TGuardValue<bool> Guard(Resolving,true);
   TGuardValue<bool> NoProcs(F.Calling.Resolving,true);
   TGuardValue<bool> NoPet(F.Pets.Releasing,true);
   // Existing secondary spell attribution respects real enemy guards,
   // credits the school and cannot trigger another spell, echo or pair.
   Confirmed=F.Magic.RecastHit(F,K,Index,Power);
  }
  if(!Confirmed){++Blocked;continue;}
  if(!Pass.Result.Confirm(Victim,Power))continue;
  Pass.Seen[Pass.Result.Hits-1]=Pick.Actor;
  ++Contacts;if(Action.Reply)++LinkHits;
  DamageDone+=FMath::Max(0.f,F.Magic.DamageDone[K]-Before);
  // Damage can remove the victim or move the last enemy into its place.
  if(!Playing(F))break;
  const int After=F.Calling.Find(Pick.Actor,F);
  if(After==INDEX_NONE)continue;
  const auto Status=SpellEvo::Status(Plan,Action.Reply);
  FCallingCombat::FGrant Modifier;
  Modifier.Stun=Status.Bind;Modifier.Impulse=Status.Pull;
  Modifier.Chill=Status.Chill;Modifier.Arc=Status.Volt;
  FVector Center=Here.Center;
  if(Status.Pull>0&&FVector::DistSquared2D(F.Bots[After].Pos,Center)<4.)Center-=Here.Ahead*82.;
  F.Calling.ApplyStatus(F,F.Bots[After],{Pick.Actor,Center,0.f,Modifier});
 }
}
void FSpellEvolution::Finish(AField& F,SpellEvo::FPass& Pass)
{
 if(Pass.Finished)return;
 Pass.Finished=true;
 const auto& Pattern=Pass.Action.Move;
 const auto Reward=Pass.Result.Finish(Pattern.Plan,Pattern.Reply);
 if(!Reward.Any()||!Playing(F))return;
 ++Awards;
 const float Max=F.P->MaxHP();
 F.HP+=FMath::Min(Reward.Health*Max,FMath::Max(0.f,Max-F.HP));
 F.Shield+=FMath::Min(Reward.Ward*Max,FMath::Max(0.f,.25f*Max-F.Shield));
 F.Magic.Mana+=FMath::Min(Reward.Mana,FMath::Max(0.f,F.Magic.MaxMana-F.Magic.Mana));
 if(Reward.Dash>0&&F.DashCD>0)F.DashCD=FMath::Max(0.f,F.DashCD-Reward.Dash);
 auto& Wait=F.Magic.Cooldown[Pattern.Plan.School];
 if(Reward.Cool>0&&Wait>0)Wait=FMath::Max(0.f,Wait-Reward.Cool);
 if(NoteTime<=0){
  Receipt=FString(ANSI_TO_TCHAR(SpellEvo::Choice(Pattern.Plan.School,4).Name));
  NoteTime=1.2f;
 }
}
void FSpellEvolution::Tick(AField& F,float Dt)
{
 if(F.Menu||Resolving||!Issued||!(Dt>0&&FMath::IsFinite(Dt)))return;
 if(!Playing(F)){Cancel();return;}
 NoteTime=FMath::Max(0.f,NoteTime-Dt);
 Link.Age(Dt);
 for(int I=Passes.Num()-1;I>=0;--I){
  auto& Pass=Passes[I];
  auto& Time=Pass.Action;
  Time.Step(Dt);
  for(int J=Time.Take();J>=0;J=Time.Take()){
   ++Steps;
   Sweep(F,Pass,J);
   if(!Playing(F)){Cancel();return;}
  }
  if(Time.NextStep==Time.Move.Steps())Finish(F,Pass);
  if(Time.Done())Passes.RemoveAtSwap(I,1,EAllowShrinking::No);
 }
}
FString FSpellEvolution::Cue(const AField& F)const
{
 if(!Issued||!Playing(F))return {};
 if(Link.Live()){
  const int Other=Left==Link.Plan.School?Right:Left;
  if(!SpellEvo::Valid(Other))return {};
  if(F.Magic.Cooldown[Other]>0)return FString::Printf(TEXT("Ring %.1fs   /   wait %.1fs"),Link.Left,F.Magic.Cooldown[Other]);
  if(F.Magic.Mana<F.P->Spell(Other).Cost)
   return FString::Printf(TEXT("Ring %.1fs   /   %d mana"),Link.Left,FMath::CeilToInt(F.P->Spell(Other).Cost));
  return FString::Printf(TEXT("Ring %.1fs   %s"),Link.Left,Other==Left?TEXT("LT+LB / 1"):TEXT("LT+RB / 2"));
 }
 return NoteTime>0?Receipt:FString{};
}
#endif
