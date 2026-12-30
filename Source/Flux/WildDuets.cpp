#include "WildDuets.h"
#include "Field.h"
#include "Wildhunt.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

namespace WildDuet
{
 static bool Allowed(const AField& F)
 {
  if(!F.Pets.Playing(F)||!F.Eye||!F.GetWorld()||F.Showcase||F.Proof.Console||
     F.Proof.Pending||F.Proof.Exercise.Enabled)return false;
  // The spell garden is unscored. In the class lab only an active sample
  // counts. The range desk and ordinary gun comparisons never arm a duet.
  if(F.Proof.Active)return F.P!=F.Story&&
   (F.Proof.GardenActive()||(F.Proof.ClassLabActive()&&F.Proof.Current.Live()));
  return !F.Story&&!F.Practice;
 }
 static FVictim Victim(const AField& F,const FHostile& B,float Life)
 {
  const bool Key=B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave;
  const bool Major=B.Boss()||B.Giant||B.Pursuit.Kind||B.Patrol.Kind||B.Court.Kind||B.Caravan.Kind;
  return {Life,B.Max,Major,Key||!IsValid(B.Actor)||B.Cloaked||B.Moon.Active||B.Pos.Z< -1400.};
 }
 static bool Overhead(AField& F,int Pet,const FVector& End,AActor* Ignore)
 {
  const auto Eye=F.Eye->GetComponentLocation();
  return FVector::DistSquared(Eye,End)<=FMath::Square(P::Call(Pet).Range*100.)&&
   F.Calling.Visible(F,Eye,End,Ignore);
 }
 static FHit Conditions(AField& F,const FHostile& B,float Before,bool Crit,int Role)
 {
  FHit H;
  if(C::Extended(Role)){
   H.Prepared=Encore::Prepared(Role,F.Calling.Sequence);
   H.Aiming=F.Aim>=.5f;
   H.Moving=F.GetVelocity().SizeSquared2D()>=100.*100.;
   H.Soaked=B.SoakedUntil>F.Age;
  }
  Role=FluxAspects::Drive(Role);
  H.Magazine=F.Ammo/float(FMath::Max(1,F.P->Magazine()));
  H.HP=F.HP/FMath::Max(1.f,F.P->MaxHP());
  H.Mana=F.Magic.Mana/FMath::Max(1.f,F.Magic.MaxMana);
  H.HealthBefore=Before/B.Max;
  H.Shield=F.Shield>0;
  H.Burning=B.Burn>0;
  H.Cold=B.ChilledUntil>F.Age||(Role==C::Cryomancer&&F.Calling.Lock>0);
  H.Charged=B.ArcUntil>F.Age;
  H.Bound=F.Calling.Brand(B)>=0;
  H.Kill=B.HP<=0;
  H.Still=F.GetVelocity().SizeSquared2D()<20.*20.;
  H.Crit=Crit;H.Melee=F.Blades.Applying;
  H.Partner=F.Calling.Grace>0&&F.Calling.Partner.Get()==B.Actor;
  H.Duel=F.Calling.Partner.Get()==B.Actor;
  const auto Here=F.GetActorLocation(),Point=Wildhunt::Body(B);
  H.Distance=float(FVector::Dist(F.Eye->GetComponentLocation(),Point));
  if(Role==C::Bard){
   const float T=F.Calling.Elapsed;
   H.OnBeat=FMath::Abs(T-FMath::RoundToInt(T/.75f)*.75f)<=.155f;
  }
  if(Role==C::Druid){
   const auto Garden=F.Calling.Center+FVector(0,0,79);
   const auto R=FMath::Min(634.f,680*(.33f+F.Calling.Elapsed/4.f));
   H.Inside=FVector::DistSquared(Here,Garden)<R*R&&F.Calling.Visible(F,Here,Garden);
  }
  if(Role==C::Demolitionist){
   int Count=1;
   for(const auto& Near:F.Bots){
    if(B.Actor==Near.Actor||!Victim(F,Near,Near.HP).Available())continue;
    const auto To=Wildhunt::Body(Near);
    if(FVector::DistSquared(Point,To)<=600.*600.&&F.Calling.Visible(F,Point,To,Near.Actor)&&++Count>=3){
     H.Pack=true;break;
    }
   }
  }
  return H;
 }
}

bool FWildDuets::Eligible(const AField& F)const
{
 return Owner.IsValid()&&Owner.Get()==F.P.Get()&&F.P->Hero==Hero&&F.P->Wave==Stage&&
  F.Proof.Active==Practice&&F.Pets.Id==Clock.Plan.Pet&&F.P->Calling()==Clock.Plan.Role&&WildDuet::Allowed(F);
}
void FWildDuets::Stop()
{
 Clock.Stop();
 Owner.Reset();Candidate.Reset();Subject.Reset();Payee.Reset();
 for(auto& Key:Taken)Key.Reset();
 TaggedAt=-1;Feedback=0;Success=ExtraPaid=false;
 Hide();
}
void FWildDuets::Arm(AField& F,const FluxArts::FPlan* Path,bool Loan)
{
 if(Issuing||!Clock.Ready()||!WildDuet::Allowed(F)||F.Pets.Releasing||F.Calling.Resolving)return;
 const auto Plan=Path?WildDuet::PathPlan(F.Pets.Id,*Path,Loan):
  WildDuet::SignaturePlan(F.Pets.Id,F.P->Calling());
 if(Plan.Role!=F.P->Calling()||!Clock.Arm(Plan))return;
 Owner=F.P.Get();Hero=F.P->Hero;Stage=F.P->Wave;Practice=F.Proof.Active;
 Candidate.Reset();Subject.Reset();TaggedAt=-1;Feedback=0;Success=ExtraPaid=false;
 for(auto& Key:Taken)Key.Reset();
 ++Openings;
}
void FWildDuets::Note(const AField& F,const FHostile& B)
{
 // One direct bullet contact per real release (same gate as partner
 // training), never the later chained hits, damage over time or echoes.
 if(!Clock.Primed()||Issuing||F.Pets.Releasing||F.Calling.Resolving||!Eligible(F))return;
 Candidate=B.Actor;TaggedAt=F.Clock;
}
bool FWildDuets::Match(const AField& F,const FHostile& B)
{
 if(!Clock.Primed())return false;
 const bool Shot=TaggedAt==F.Clock&&Candidate.IsValid()&&Candidate.Get()==B.Actor;
 Candidate.Reset();TaggedAt=-1;
 return (Shot||F.Blades.Applying)&&!Issuing&&!F.Pets.Releasing&&!F.Calling.Resolving;
}
void FWildDuets::Receive(AField& F,const FHostile& B,float Before,float Amount,bool Crit,bool Direct)
{
 // Called after the last armor, boss transition, ward and range filters.
 // Read actual loss. Even a positive request can leave the health unchanged.
 if(!(Before>0&&Amount>0&&B.HP<Before)||!FMath::IsFinite(Amount)||!FMath::IsFinite(B.HP))return;
 if(Issuing){
  if(Acknowledged<=0&&Payee.IsValid()&&Payee.Get()==B.Actor)
   Acknowledged=FMath::Min(Before,Before-B.HP);
  return;
 }
 if(!Direct||!Clock.Primed()||!Eligible(F)||!WildDuet::Victim(F,B,Before).Available())return;
 const auto End=Wildhunt::Body(B);
 if(!WildDuet::Overhead(F,Clock.Plan.Pet,End,B.Actor))return;
 const float Cycle=F.P->DPSFor(F.P->Equipped);
 if(!(Cycle>0&&FMath::IsFinite(Cycle)))return;
 const int Pet=Clock.Plan.Pet;
 const int Tree=F.P->PetTrees.IsValidIndex(Pet-1)?F.P->PetTrees[Pet-1]:0;
 const auto H=Clock.Plan.Col==WildDuet::Signature?
  WildDuet::Conditions(F,B,Before,Crit,Clock.Plan.Role):WildDuet::FHit{};
 if(!Clock.Fire(true,WildDuet::Bonus(Clock.Plan.Role,Clock.Plan.Col,Tree,Clock.Left,H)))return;
 ++Launches;Weapon=F.P->Equipped;DPS=Cycle;
 Subject=B.Actor;Aim=End;
 Origin=F.Pets.Source(F);
 if(Origin.IsNearlyZero()||!F.Calling.Visible(F,Origin,Aim,B.Actor))
  Origin=F.Eye->GetComponentLocation();
 Forward=(Aim-Origin).GetSafeNormal2D();
 if(Forward.IsNearlyZero())Forward=F.GetControlRotation().Vector().GetSafeNormal2D();
 if(Forward.IsNearlyZero())Forward=FVector::ForwardVector;
 Side=FVector(-Forward.Y,Forward.X,0);
 F.Pets.Joy=FMath::Max(.78f,F.Pets.Joy);
 FluxWorldSound(F.GetWorld(),WildDuet::Sound(Pet),Origin,.53f,2200);
}
void FWildDuets::Strike(AField& F,int Beat)
{
 using namespace WildDuet;
 const FPlan Plan=Clock.Plan;
 const int Pet=Plan.Pet;
 if(Clock.Hits>=Plan.Move().Targets||(Pet==P::Nori&&Beat>0))return;
 const auto Span=FVector::Dist2D(Origin,Aim);
 // Every pulse tests its actual geometry and current cover. Secondary
 // targets must be visible from the impact as well as the operator.
 auto InReach=[&](const FHostile& B){
  if(!Victim(F,B,B.HP).Available())return false;
  for(const auto& Key:Taken)if(Key.Get()==B.Actor)return false;
  const auto End=Wildhunt::Body(B),Delta=End-Origin;
  const double X=Delta|Forward;
  const double Z=Lane(Pet)&&Span>1.?
   Delta.Z-(Aim.Z-Origin.Z)*FMath::Clamp(X/Span,0.,1.):End.Z-Aim.Z;
  if(!Plan.Reaches(Beat,Span,X,Delta|Side,Z)||!Overhead(F,Pet,End,B.Actor))return false;
  return F.Calling.Visible(F,Lane(Pet)?Origin:Aim,End,B.Actor);
 };
 struct FPick { FActorKey Target;double Rank; };
 TArray<FPick,TInlineAllocator<12>> List;
 for(const auto& B:F.Bots){
  if(!InReach(B))continue;
  const double D=FVector::DistSquared(Wildhunt::Body(B),Aim);
  List.Add(FPick{B.Actor,Subject.Get()==B.Actor?-1.:D});
 }
 List.StableSort([](const FPick& A,const FPick& B){return A.Rank<B.Rank;});
 for(const auto& Pick:List){
  if(!Clock.Active()||!Eligible(F)||Clock.Hits>=Plan.Move().Targets)break;
  const int Index=F.Calling.Find(Pick.Target,F);
  if(Index==INDEX_NONE||!InReach(F.Bots[Index]))continue;
  const auto Target=Victim(F,F.Bots[Index],F.Bots[Index].HP);
  const auto Amount=Plan.Damage(DPS,Target,Pick.Target==Subject,Clock.Strong);
  if(!(Amount>0))continue;
  Acknowledged=0;Payee=Pick.Target;
  {
   TGuardValue<bool> Mark(Issuing,true);
   TGuardValue<bool> Echo(F.Pets.Releasing,true);
   TGuardValue<bool> Secondary(F.Calling.Resolving,true);
   F.Damage(Index,Amount);
  }
  Payee.Reset();
  if(!Clock.Confirm(Acknowledged)){++Blocked;continue;}
  ++Contacts;Delivered+=Acknowledged;
  Taken[Clock.Hits-1]=Pick.Target;
  // Kills can remove-at-swap the enemy array. Reacquire by actor identity.
  const int Live=F.Calling.Find(Pick.Target,F);
  if(Live==INDEX_NONE||!Eligible(F))continue;
  auto& B=F.Bots[Live];
  FCallingCombat::FGrant G;
  if(Pet==P::Faro)G.Stun=.22f;
  if(Pet==P::Tock)G.Stun=.48f;
  if(Pet==P::Rime){G.Stun=.32f;G.Chill=2.4f;}
  if(Pet==P::Brim&&!Target.Major)G.Burn=1.1f;
  if(Pet==P::Fin){G.Arc=2.f;B.SoakedUntil=FMath::Max(B.SoakedUntil,F.Age+2.4f);}
  if(Pet==P::Mica)G.Stun=.38f;
  if(Pet==P::Lux&&!Target.Major){
   B.Disrupt=FMath::Max(B.Disrupt,.73f);B.Attack=FMath::Max(B.Attack,.8f);
  }
  if(Plan.Hue==Tone::Water)G.Soak=2.6f;
  if(Plan.Hue==Tone::Frost)G.Chill=FMath::Max(G.Chill,1.6f);
  if(Plan.Hue==Tone::Volt)G.Arc=FMath::Max(G.Arc,1.8f);
  if(Plan.Hue==Tone::Gravity)G.Impulse=-.75f;
  F.Calling.ApplyStatus(F,B,{Pick.Target,Aim,0,G});
 }
}
void FWildDuets::Reward(AField& F)
{
 auto G=Clock.Collect(Eligible(F));
 if(!G.Any())return;
 ++Grants;
 // This runs only after the partner dealt positive damage. Reuse the
 // class's resource rules without firing talents or another attack.
 if(G.Extra.Value>0){
  ExtraPaid=true;
  FCallingCombat::FGrant Extra;
  Extra.Award(G.Extra);
  // Ammunition and shields share the existing duet limits below.
  if(Extra.Ammo>0)G.Rounds+=Extra.Ammo;
  else if(Extra.Guard>0)G.Ward+=.01f*Extra.Guard;
  // These two may already be live from completing the signature with
  // this very hit. Extend the earned effect instead of overwriting it.
  else if(Extra.Barrier>0)F.Calling.Aegis+=Extra.Barrier;
  else if(Extra.Reload>0)F.Calling.NextLoad=FMath::Max(F.Calling.NextLoad,
    FMath::Min(2.f,F.Calling.NextLoad+Extra.Reload));
  else F.Calling.Supply(F,Extra);
 }
 const float Max=F.P->MaxHP();
 F.HP+=FMath::Min(Max*G.Health,FMath::Max(0.f,Max-F.HP));
 F.Shield+=FMath::Min(Max*G.Ward,FMath::Max(0.f,.18f*Max-F.Shield));
 F.Magic.Mana+=FMath::Min(G.Mana,FMath::Max(0.f,F.Magic.MaxMana-F.Magic.Mana));
 if(G.Dash>0&&F.DashCD>0)F.DashCD=FMath::Max(0.f,F.DashCD-G.Dash);
 if(G.Nova>0&&F.Pulse>0)F.Pulse=FMath::Max(0.f,F.Pulse-G.Nova);
 if(G.Rounds>0&&F.P->Equipped==Weapon&&F.Swap<=0&&F.Reload<=0){
  const int Mag=F.P->Magazine();
  if(F.Ammo>=0&&F.Ammo<Mag){
   F.Ammo=FMath::Min(Mag,F.Ammo+FMath::Max(1,FMath::RoundToInt(Mag*G.Rounds*.01f)));
   F.Mags.Add(Weapon,F.Ammo);
  }
 }
}
void FWildDuets::Tick(AField& F,float Dt)
{
 if(F.Menu||Issuing||!(Dt>0&&FMath::IsFinite(Dt)))return;
 Candidate.Reset();TaggedAt=-1;
 if(Feedback>0){
  Feedback=FMath::Max(0.f,Feedback-Dt);
  if(Feedback<=0)Stop();
 }
 if((Clock.Primed()||Clock.Active()||Feedback>0)&&!Eligible(F))Stop();
 Clock.Step(Dt);
 if(!Clock.Active())return;
 for(int Beat=Clock.Take();Beat>=0;Beat=Clock.Take()){
  if(!Eligible(F)){Stop();return;}
  ++Beats;
  if(!WildDuet::Overhead(F,Clock.Plan.Pet,Aim,Subject.Get())||
     !F.Calling.Visible(F,Origin,Aim,Subject.Get())){++Blocked;continue;}
  Strike(F,Beat);
  if(!Clock.Active()||!Eligible(F)){Stop();return;}
  Reward(F);
 }
 if(Clock.Over()){
  Success=Clock.Paid;Feedback=.86f;
  // Keep the completed pairing during the brief HUD receipt. Eligibility
  // still needs its school and pet so changing either clears the message.
  const auto Finished=Clock.Plan;
  Clock.Stop();Clock.Plan=Finished;Hide();
 }
}
FString FWildDuets::Label()const
{
 if(Clock.Primed())return FString::Printf(TEXT("HIT %.1fs"),Clock.Left);
 if(Clock.Active())return Clock.Strong?TEXT("DUET +"):TEXT("DUET");
 return Success?TEXT("IN SYNC"):TEXT("MISSED");
}
FString FWildDuets::Detail()const
{
 if(Clock.Primed())return TEXT("Shoot or melee");
 if(Clock.Active())return FString(ANSI_TO_TCHAR(Clock.Plan.Move().Name));
 return Success?TEXT("Duet landed"):TEXT("Duet spent");
}
