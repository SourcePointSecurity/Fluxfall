// Included by PetTeam.cpp so the regular assist and the charged partner move
// use the same actor lifetime, range, line of sight and Caravan protections.
namespace PetSupport
{
 static bool Allowed(const AField& F,const FPetTeam& Team)
 {
  return Team.Playing(F)&&(!F.Story||F.Proof.PowersActive())&&!F.Showcase&&!Team.Releasing;
 }
 static bool Catalyst(unsigned Mask)
 {
  using namespace BenchRules;
  return Has(Mask,Summon)||Has(Mask,Spark)||Has(Mask,Frost)||Has(Mask,Scorch);
 }
 static void Fan(AField& F,FVector At,int Id,int Beat)
 {
  if(F.Tune[6]<.5f||F.OutputCab.Applied.Flash<=0)return;
  const float Lift=Id==FieldPet::Nori?130.f:56.f;
  for(int I=0;I<7;++I)
  {
   const auto Dir=FVector::ForwardVector.RotateAngleAxis(I*360./7.+Beat*22.,FVector::UpVector);
   F.Particle(At+Dir*32.,Dir*139.+FVector::UpVector*Lift,FVector(8,3,3),.31f,Id!=FieldPet::Faro);
  }
 }
}

void FPetTeam::ArmArt(AField& F,FieldPet::Arts::ECause Cause)
{
 if(!PetSupport::Allowed(F,*this))return;
 const int Bond=FieldPet::Level(FieldPet::XP(*F.P,Id));
 if(Art.Meter.Feed(Bond,Cause))Art.ChargeCue=.52f;
}

void FPetTeam::Shot(AField& F,const FHostile& B,bool Critical,unsigned Effects)
{
 if(!PetSupport::Allowed(F,*this)||B.HP<=0||!IsValid(B.Actor)||B.Cloaked||PetSupport::Protected(F,B))return;
 F.Duets.Note(F,B);
 Observe(F,{PetTraining::EStep::Shot,-1,Critical,F.Aim>.5f},B.Actor,Wildhunt::Body(B));
 // A confirmed shot only schedules effects. No recursive damage while the
 // projectile pipeline still holds an enemy reference or a temporary gun ID.
 if(Art.Aiming()&&Art.Subject.Get()==B.Actor&&Art.Time<Art.Life())Art.Confirmed=Art.Time;
 if(Critical||PetSupport::Catalyst(Effects))ArmArt(F,FieldPet::Arts::ECause::Shot);
}

void FPetTeam::Strike(AField& F,AActor* Contact,FVector Point)
{
 Observe(F,{PetTraining::EStep::Melee},Contact,Point);
 ArmArt(F,FieldPet::Arts::ECause::Strike);
}

void FPetTeam::ArtHit(AField& F,int Beat)
{
 // Clockfire works at the tagged position, Storm hop needs a fresh target
 // at each jump, and High dive can redirect if the player killed its prey.
 constexpr double Nearby=610.;
 const int Lead=PetSupport::Locate(F,Art.Subject);
 const bool Hop=Art.Plan.Jumps();
 const bool Dive=Id==FieldPet::Cirrus;
 const auto Eye=F.Eye->GetComponentLocation();
 const FVector Center=Hop&&Beat?Art.Last:Art.Point;
 const auto Valid=[&](const FHostile& B){
  if(Hop&&Art.Visited.Contains(B.Actor))return false;
  const auto Point=Wildhunt::Body(B);
  return FVector::DistSquared(Center,Point)<=Nearby*Nearby&&
   PetSupport::Within(F,B,FieldPet::Call(Id).Range)&&PetSupport::Clear(F,Center,Point,B.Actor);
 };
 int Chosen=INDEX_NONE;
 if(Lead>=0&&Valid(F.Bots[Lead]))Chosen=Lead;
 else
 {
  double Best=Nearby*Nearby;
  for(int I=0;I<F.Bots.Num();++I)
  {
   const auto& B=F.Bots[I];
   if(!IsValid(B.Actor)||B.HP<=0)continue;
   const double Dist=FVector::DistSquared(Center,Wildhunt::Body(B));
   if(Dist<Best&&Valid(B)){Chosen=I;Best=Dist;}
  }
 }
 if(Chosen<0)return;
 auto& B=F.Bots[Chosen];
 const FVector End=Wildhunt::Body(B);
 FVector Origin=Hop&&Beat?Art.Last:Source(F);
 if(!PetSupport::Clear(F,Origin,End,B.Actor))
 {
  if(Hop&&Beat)return;
  Origin=Eye;
  if(!PetSupport::Clear(F,Origin,End,B.Actor))return;
 }
 const auto Impact=PartnerCombat::Art(Art.Plan,Beat,PetSupport::Surface(F,B));
 float Power=FMath::Min(Impact.Scale*Art.Power,B.Max*Art.Plan.Limit(B.Boss()));
 if(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave)
  Power=FMath::Min(Power,FMath::Max(0.f,B.HP-1.f));
 if(!(Power>0))return;
 Art.Last=End;
 Art.Visited.Add(B.Actor);
 if(FieldPet::Newcomer(Id)){
  if(Deliver(F,Chosen,Power,Origin,Impact,true)){
   ++Art.Hits;++Contacts;
   if(Id==FieldPet::Skip&&F.P&&Art.Gun==F.P->Equipped&&F.Swap<=0&&F.Reload<=0){
    const int Mag=F.P->Magazine();
    const int Share=FMath::Max(1,FMath::RoundToInt(Mag*(Art.Plan.Gift(0)?.18f:.09f)));
    const auto Quota=[&](int N){return (Share*N+2)/3;};
    F.Ammo=FMath::Min(Mag,F.Ammo+Quota(Art.Hits)-Quota(Art.Hits-1));
    F.Mags.Add(Art.Gun,F.Ammo);
   }
  }
  return;
 }
 ++Art.Hits;
 ++Contacts;
 FieldPet::FAction Aid;
 if(Hop)
 {
  if(PetSupport::Ordinary(B))B.Stun=FMath::Max(B.Stun,Art.Plan.Gift(1)?.58f:.33f);
  if(Art.Plan.Gift(2))Aid.Add(FieldPet::EStat::Nova,.6f);
  F.Pyro.Arc(F,Origin,End,.86f,true);
 }
 else if(Dive)
 {
  if(Art.Plan.Gift(2))Aid.Add(FieldPet::EStat::Evade,1.5f);
  const auto Apex=End+FVector::UpVector*168.;
  if(PetSupport::Clear(F,Origin,Apex)&&PetSupport::Clear(F,Apex,End,B.Actor))
  {
   F.TraceLight(Origin,Apex,3,1.9f,.19f);
   Origin=Apex;
  }
 }
 else
 {
  // Accumulate magazine fractions across all three hits. A one-round gun
  // can receive at most one round, and swapping never feeds its replacement.
  if(Art.Gun==F.P->Equipped&&F.Swap<=0&&F.Reload<=0)
  {
   const int Mag=F.P->Magazine();
   const auto Quota=[&](int N){
    const int Max=FMath::Max(1,FMath::RoundToInt(Mag*(Art.Plan.Gift(0)?.18f:.12f)));
    return (Max*N+2)/3;
   };
   const auto Hits=Art.Visited.Num();
   F.Ammo=FMath::Min(Mag,F.Ammo+Quota(Hits)-Quota(Hits-1));
   F.Mags.Add(Art.Gun,F.Ammo);
  }
  if(Art.Plan.Gift(2))Aid.Add(FieldPet::EStat::Mana,3);
  F.Pyro.Fire(F,End,37.f,FVector::UpVector,false);
 }
 Benefit(F,Aid);
 F.TraceLight(Origin,End,Hop||Dive?3:2,1.95f,.16f);
 F.Flare(End,Ink(Id),82,.21f,1);
 PetSupport::Fan(F,End,Id,Beat);
 // Standard damage accounting may swap-remove B. No access after this call.
 TGuardValue<bool> Shield(Releasing,true);
 F.Damage(Chosen,Power);
}

void FPetTeam::ArtBeat(AField& F,int Beat)
{
 ++Art.Beats;
 Art.Cue=.32f;
 if(Id!=FieldPet::Faro&&Id!=FieldPet::Nori)
 {
  ArtHit(F,Beat);
  return;
 }
 FieldPet::FAction Aid;
 const auto Center=F.GetActorLocation();
 const bool Ram=Id==FieldPet::Faro;
 if(Ram)
 {
  // Only the first sweep refreshes the shield, the others catch fire.
  if(!Beat)Aid.Add(FieldPet::EStat::Guard,Art.Plan.Gift(1)?14:9);
  Aid.Add(FieldPet::EStat::Screen,Art.Plan.Gift(2)?3:2);
  if(!Beat&&Art.Plan.Gift(0))
  {
   int Left=3;
   for(auto& B:F.Bots)
   {
    if(B.Wind<=0||!PetSupport::Ordinary(B)||!PetSupport::Within(F,B,5.5f))continue;
    B.Stun=FMath::Max(B.Stun,.69f);
    B.Wind=0;
    F.TraceLight(Center,Wildhunt::Body(B),0,1.55f,.12f);
    if(!--Left)break;
   }
  }
 }
 else
 {
  Aid.Add(FieldPet::EStat::Cure,Art.Plan.Gift(0)?3.5f:2.5f);
  Aid.Add(FieldPet::EStat::Mana,Art.Plan.Gift(1)?7.f:4.f);
  if(Art.Plan.Gift(2))Aid.Add(FieldPet::EStat::Screen,1);
 }
 Benefit(F,Aid);
 const auto Anchor=Source(F);
 if(FVector::DistSquared(Anchor,F.Eye->GetComponentLocation())>146.*146.)
 {
  F.Flare(Anchor,Ink(Id),65,.22f,1);
  PetSupport::Fan(F,Anchor,Id,Beat);
 }
}

void FPetTeam::ArtStep(AField& F,float Dt)
{
 if(F.Menu||Dt<=0)return;
 if(!PetSupport::Allowed(F,*this))
 {
  if(Art.Active())Art.Stop();
  return;
 }
 Art.Meter.Step(Dt);
 Art.Retry=FMath::Max(0.,Art.Retry-Dt);
 Art.Cue=FMath::Max(0.f,Art.Cue-Dt);
 Art.ChargeCue=FMath::Max(0.f,Art.ChargeCue-Dt);
 if(!Art.Active())
 {
  if(Art.Retry>0||!Art.Meter.Ready()||Charge>0||Follow>0)return;
  const int Lead=Target(F);
  if(Lead<0){Art.Retry=.18;return;}
  const auto& B=F.Bots[Lead];
  Art.Plan={Id,FieldPet::Code(*F.P,Id)};
  Art.Subject=B.Actor;
  Art.Point=Art.Last=Wildhunt::Body(B);
  Art.Gun=F.P->Equipped;
  return;
 }
 Art.Time+=Dt;
 if(Art.Winding()||Art.Aiming())
 {
  const int Lead=PetSupport::Locate(F,Art.Subject);
  if(Lead<0||!PetSupport::Within(F,F.Bots[Lead],FieldPet::Call(Id).Range))
  {
   Art.Stop();return;
  }
  Art.Point=Art.Last=Wildhunt::Body(F.Bots[Lead]);
 }
 if(!Art.Paid&&Art.Time>=FieldPet::Arts::Wind)
 {
  const int Bond=FieldPet::Level(FieldPet::XP(*F.P,Id));
  if(!Art.Meter.Pay(Bond)){Art.Stop();return;}
  Art.Paid=true;
  Art.Gun=F.P->Equipped;
  Art.Power=Art.Plan.Strength()*FMath::Max(1.f,F.P->DPSFor(Art.Gun));
  ++Art.Releases;
  const auto At=Source(F);
  FluxWorldSound(F.GetWorld(),FieldPet::Arts::Sound(Id),At,.55f,2200);
  PetSupport::Flourish(F,Id,At,true);
  Joy=.78f;
 }
 if(!Art.Paid)return;
 while(Art.Next<Art.Plan.Count()&&Art.Time>=Art.Plan.Deadline(Art.Next))
 {
  if(Id==FieldPet::Cirrus&&(Art.Confirmed<0||Art.Time<Art.Confirmed+.105))break;
  ArtBeat(F,Art.Next++);
  if(!Art.Active()||!Playing(F)){Art.Stop();return;}
 }
 if(Art.Time>=Art.Life())Art.Stop();
}
