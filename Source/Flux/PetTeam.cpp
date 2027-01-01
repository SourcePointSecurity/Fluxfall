#include "PetTeam.h"
#include "PetLaurel.h"
#include "PetReplyPose.h"
#include "Field.h"
#include "AudioFX.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

namespace PetSupport
{
 static bool Clear(const AField& F,FVector A,FVector B,AActor* Target=nullptr)
 {
  const auto Span=B-A;
  if(!Span.IsNearlyZero()&&F.Squad.PanelHit(A,Span.GetSafeNormal(),float(Span.Size()))>=0.f)return false;
  FCollisionQueryParams Params(NAME_None,false,&F);
  if(Target)Params.AddIgnoredActor(Target);
  return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,Params);
 }
 static int32 Locate(const AField& F,const TWeakObjectPtr<AActor>& Owner)
 {
  return !Owner.IsValid()?INDEX_NONE:F.Bots.IndexOfByPredicate([&](const FHostile& B){
   return Owner.Get()==B.Actor&&B.HP>0;
  });
 }
 // An interrupt-only Caravan target stops taking partner damage at one
 // health. Leave its windup for the player and keep the assist available.
 static bool Protected(const AField& F,const FHostile& B)
 {
  return B.HP<=1.f&&B.Caravan.Kind&&!B.Caravan.Earned&&F.P&&F.P->CaravanPaid<F.P->Wave;
 }
 static bool Within(const AField& F,const FHostile& B,float Range)
 {
  if(B.HP<=0||!IsValid(B.Actor)||B.Cloaked||Protected(F,B))return false;
  const auto Start=F.Eye->GetComponentLocation();
  const auto End=Wildhunt::Body(B);
  if(FVector::DistSquared(Start,End)>FMath::Square(Range*100.))return false;
  return Clear(F,Start,End,B.Actor);
 }
 static bool Ordinary(const FHostile& B)
 {
  return !B.Boss()&&!B.Patrol.Kind&&!B.Pursuit.Kind&&!B.Caravan.Kind;
 }
 static PartnerCombat::FState Surface(const AField& F,const FHostile& B)
 {
  const bool Plate=B.Variant==3||B.Armor>0.f||B.Guard>0.f||B.Shell.IsValid()||
   B.Court.GuardedBy.IsValid()||B.Maneuver.ShelteredUntil>F.Age;
  return {Ordinary(B)&&!B.Court.Kind&&!B.Moon.Active,Plate,B.SoakedUntil>F.Age};
 }
 static bool Grouped(const AField& F,int32 Lead)
 {
  const auto Place=Wildhunt::Body(F.Bots[Lead]);
  for(int32 I=0;I<F.Bots.Num();I++){
   const FHostile& B=F.Bots[I];
   if(I==Lead||B.HP<=0||B.Cloaked||!IsValid(B.Actor)||Protected(F,B))continue;
   const auto End=Wildhunt::Body(B);
   if(FVector::DistSquared(Place,End)<=600.*600.&&Clear(F,Place,End,B.Actor))return true;
  }
  return false;
 }
 struct FHit{TWeakObjectPtr<AActor> Actor;double Range;};

 // Fin's wave jumps from the previous target. Every leg has a six metre
 // limit and both the operator and prior contact must have a clear lane.
 static void Conduct(const AField& F,FVector Point,float Range,int Limit,TArray<FHit,TInlineAllocator<24>>& Chain)
 {
  while(Chain.Num()<Limit){
   const FHostile* Best=nullptr;
   double Distance=600.*600.;
   for(const auto& B:F.Bots){
    if(B.HP<=0||!IsValid(B.Actor)||B.Cloaked||
      Chain.ContainsByPredicate([&](const FHit& Entry){return Entry.Actor.Get()==B.Actor;}))continue;
    const auto End=Wildhunt::Body(B);
    const double Gap=FVector::DistSquared(Point,End);
    if(Gap<=Distance&&Clear(F,Point,End,B.Actor)&&Within(F,B,Range)){Best=&B;Distance=Gap;}
   }
   if(!Best)break;
   Chain.Add(FHit{Best->Actor,Distance});Point=Wildhunt::Body(*Best);
  }
 }
 // A short, species-shaped flourish at the companion's muzzle. Everything
 // uses the bounded shared pool. Fallback shots at eye level skip the cue.
 static void Flourish(AField& F,int Id,FVector Origin,bool Linked)
 {
  if(F.OutputCab.Applied.Compact||F.Tune[6]<.5f||F.OutputCab.Applied.Flash<=0||
     FVector::DistSquared(F.Eye->GetComponentLocation(),Origin)<145.*145.)return;
  const FVector Side=F.Eye->GetRightVector(),Up=FVector::UpVector;
  const int Hue=Id==FieldPet::Faro?0:Id==FieldPet::Nori?4:Id==FieldPet::Gasket?2:3;
  const int Count=Linked?8:4;
  for(int J=0;J<Count;++J){
   const double Angle=2.*PI*J/Count+Id*.4;
   const FVector Dir=Side*FMath::Cos(Angle)+Up*FMath::Sin(Angle);
   const FVector Across=Up*FMath::Cos(Angle)-Side*FMath::Sin(Angle);
   const double Span=Linked?24.:16.;
   const FVector At=Origin+Dir*Span;
   F.TraceLight(At,At+(Id==FieldPet::Faro||Id==FieldPet::Cirrus?Dir:Across)*8.,Hue,.92f,.14f);
   if(Linked)F.Particle(At,Dir*66.+Across*96.+Up*97.,FVector(6,2,2),.28f,Id!=FieldPet::Faro);
  }
 }
}

bool FPetTeam::Playing(const AField& F)const
{
 return F.P&&FieldPet::Valid(Id)&&F.P->PetSlot==Id&&((!F.Practice&&!F.Proof.Active)||F.Proof.PowersActive())&&
  !F.Proof.Leaving&&F.Ready&&!F.Dead&&!F.Clear&&F.HP>0&&!F.Menu&&!F.AirGate.Open&&F.Wait<=0&&
  !F.Trek.Choosing(F)&&!F.Swarm.Resting(F);
}

void FPetTeam::Reset(AField& F)
{
 *this={};Sync(F);
}

void FPetTeam::Sync(AField& F)
{
 const int NewId=F.P&&FieldPet::Valid(F.P->PetSlot)&&((!F.Practice&&!F.Proof.Active)||F.Proof.PowersActive())?F.P->PetSlot:0;
 const int Raw=NewId&&F.P->PetTrees.IsValidIndex(NewId-1)?F.P->PetTrees[NewId-1]:0;
 const int Level=NewId?FieldPet::Level(FieldPet::XP(*F.P,NewId)):0;
 Training.Select(NewId,Raw,Level);
 if(NewId==Id)return;
 F.Duets.Stop();
 // A new partner inherits the shared recovery even after dismissal.
 const float Kept=Cooldown,SpellRest=Link.Rest;
 auto Stored=Art.Meter;
 Stored.Swap();
 const auto Trained=Training;
 *this={};
 Id=NewId;
 Training=Trained;
 Art.Meter=Stored;
 Link.Rest=SpellRest;
 Cooldown=FMath::Max(Kept,FieldPet::Initial(Id));
 Period=Cooldown;
}

void FPetTeam::LinkCast(AField& F,int School)
{
 if(!Playing(F)||(F.Story&&!F.Proof.PowersActive())||F.Showcase)return;
 // Paid casts count even while the separate partner reply is recovering.
 if(School>=0)Observe(F,{PetTraining::EStep::Cast,School});
 if(!Link.Arm(Id,Cooldown,School))return;
 const FVector At=Source(F);
 Joy=.78f;
 FluxWorldSound(F.GetWorld(),FieldPet::AnswerCue(Id),At,.45f,2200);
 PetSupport::Flourish(F,Id,At,true);
}

int32 FPetTeam::Credit(AField& F,bool Boss,bool Storm,bool Relay,bool Chain)
{
 if(!Playing(F)||F.P->ReadOnly()||F.Story||F.Showcase)return 0;
 const auto Up=FieldPet::Credit(*F.P,Boss,Storm,Relay,Chain);
 if(Up.Promotion()){
  LastLevel=Up.After;Toast=3.6f;Joy=.78f;
  FluxSoundAtGain(F.GetWorld(),823,.49f);
  FluxWorldSound(F.GetWorld(),Voice(Id,3),Source(F),.37f,2200);
 }
 return Up.Gain;
}

float FPetTeam::Amplify(const FHostile& B,float Original)const
{
 if(Releasing||!FieldPet::Valid(Id)||MarkTime<=0||MarkScale<=0||Original<=0||!Marked.IsValid()||B.Actor!=Marked.Get())
  return Original;
 return Original*(1+MarkScale);
}

FVector FPetTeam::Source(const AField& F)const
{
 const FVector Muzzle=F.PetEscort.Source(F);
 if(!Muzzle.IsNearlyZero())return Muzzle;
 const FTransform T=F.Eye->GetComponentTransform();
 const auto At=T.TransformPosition(FVector(65,-77,-27));
 return PetSupport::Clear(F,T.GetLocation(),At)?At:T.GetLocation();
}

int32 FPetTeam::Target(const AField& F)const
{
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Look=F.GetControlRotation().Vector();
 const float MaxRange=FieldPet::Call(Id).Range;
 TArray<PetSupport::FHit,TInlineAllocator<32>> Picks;
 for(const auto& B:F.Bots){
  if(B.HP<=0||!IsValid(B.Actor)||B.Cloaked||PetSupport::Protected(F,B))continue;
  const auto Delta=Wildhunt::Body(B)-Eye;
  const double Dist=Delta.Size();
  if(Dist>MaxRange*100.)continue;
  const double Angle=Look|Delta.GetSafeNormal();
  // Don't pull distant enemies behind the operator. Faro prefers an active
  // windup. Cirrus and aimed firing prefer the target in the crosshair.
  if(Angle<-.19&&Dist>620)continue;
  double Value=Dist+(1-Angle)*(Id==FieldPet::Cirrus||F.Aim>.5f?4600.:820.);
  if(B.Wind>0)Value-=Id==FieldPet::Faro?3200.:330.;
  if(B.Boss()&&Id==FieldPet::Cirrus)Value-=500.;
  if(FieldPet::Newcomer(Id)){
   const auto State=PetSupport::Surface(F,B);
   if(Id==FieldPet::Rime&&B.ChilledUntil>F.Age)Value+=390.;
   if(Id==FieldPet::Brim&&B.Burn>0)Value+=360.;
   if(Id==FieldPet::Fin&&State.Wet)Value-=520.;
   if(Id==FieldPet::Mica&&State.Armor)Value-=1850.;
   if(Id==FieldPet::Lux&&State.Ordinary&&B.Wind>0)Value-=1450.;
   // Pet priorities break ties within line of sight. Each result must
   // still pass the same visibility, range and protected-enemy checks.
   if(FieldPet::Shore(Id)){
    const bool Tell=State.Ordinary&&B.Wind>0;
    switch(Id){
     case FieldPet::Nacre:if(Tell)Value-=1960.;break;
     case FieldPet::Ora:Value+=B.Disrupt>0?720.:(Tell?-1770.:-Dist*.36);break;
     case FieldPet::Skip:Value+=B.ChilledUntil>F.Age?760.:-Angle*760.;break;
     case FieldPet::Rasp:Value-=1930.*(1.-FMath::Clamp(B.HP/FMath::Max(1.f,B.Max),0.f,1.f));break;
     case FieldPet::Chit:if(Tell)Value-=2210.;else if(Dist<400.)Value-=525.;break;
     case FieldPet::Flit:Value-=Dist*1.57+Angle*1550.;break;
     case FieldPet::Pogo:if(State.Armor)Value-=2100.;break;
     case FieldPet::Coil:Value+=B.Disrupt>0?850.:B.Boss()?480.:-Angle*520.;break;
     case FieldPet::Burr:Value+=B.Burn>0?850.:-Dist*.56;break;
     case FieldPet::Silt:if(State.Wet)Value-=1670.;break;
     default:break;
    }
   }
  }
  Picks.Add(PetSupport::FHit{B.Actor,Value});
 }
 Picks.Sort([](const auto& A,const auto& B){return A.Range<B.Range;});
 for(const auto& Pick:Picks){
  const int32 I=PetSupport::Locate(F,Pick.Actor);
  if(I!=INDEX_NONE&&PetSupport::Within(F,F.Bots[I],MaxRange))return I;
 }
 return INDEX_NONE;
}

void FPetTeam::Benefit(AField& F,const FieldPet::FAction& Action)
{
 using S=FieldPet::EStat;
 const float Full=F.P->MaxHP();
 const auto World=F.GetWorld();
 const int Mag=F.P->Magazine();
 if(Action.Read(S::Rounds)>0&&F.Ammo<Mag&&F.Swap<=0){
  const int Amount=FMath::Max(1,FMath::RoundToInt(Mag*Action.Read(S::Rounds)*.01f));
  F.Ammo=FMath::Min(F.Ammo+Amount,Mag);
  F.Mags.Add(F.P->Equipped,F.Ammo);
 }
 if(Action.Read(S::Cure)>0)F.HP=FMath::Min(Full,F.HP+Full*Action.Read(S::Cure)*.01f);
 if(Action.Read(S::Guard)>0)F.Shield=FMath::Max(F.Shield,Full*Action.Read(S::Guard)*.01f);
 if(Action.Read(S::Mana)>0)F.Magic.Mana+=FMath::Min(Action.Read(S::Mana),FMath::Max(0.f,F.Magic.MaxMana-F.Magic.Mana));
 if(F.Heal>0)F.Heal=FMath::Max(0.f,F.Heal-Action.Read(S::Mend));
 if(F.Pulse>0)F.Pulse=FMath::Max(0.f,F.Pulse-Action.Read(S::Nova));
 if(F.DashCD>0)F.DashCD=FMath::Max(0.f,F.DashCD-Action.Read(S::Evade));
 int Count=FMath::RoundToInt(Action.Read(S::Screen));
 if(Count>0&&World){
  const auto Center=F.GetActorLocation();
  for(int32 I=F.Bolts.Num()-1;I>=0&&Count>0;--I){
   const auto& B=F.Bolts[I];
   if(B.StitchProtected||B.Life<=0||FVector::DistSquared(Center,B.Pos)>540.*540.||
     (B.Velocity|(Center-B.Pos))<=0||!PetSupport::Clear(F,Center,B.Pos))continue;
   F.TraceLight(Center,B.Pos,3,1.7f,.10f);
   if(B.Orb)F.Recycle(B.Orb);
   F.Bolts.RemoveAtSwap(I);
   ++Stops;--Count;
  }
 }
}

void FPetTeam::Release(AField& F,int32 Lead,bool Echo)
{
 using S=FieldPet::EStat;
 if(!Playing(F)||!F.Bots.IsValidIndex(Lead))return;
 const auto Species=FieldPet::Call(Id);
 const auto& First=F.Bots[Lead];
 if(!PetSupport::Within(F,First,Species.Range))return;
 const FVector Point=Wildhunt::Body(First);
 FVector Origin=Source(F);
 // A strafe can tuck the pet behind cover after telegraphing. Keep the assist
 // on the player's clear lane, testing each segment before emitting any beam.
 if(!PetSupport::Clear(F,Origin,Point,First.Actor)){
  const FTransform T=F.Eye->GetComponentTransform();
  const FVector Aim=T.GetLocation();
  const FVector Palm=T.TransformPosition(FVector(38,-20,-16));
  if(PetSupport::Clear(F,Aim,Palm)&&PetSupport::Clear(F,Palm,Point,First.Actor))Origin=Palm;
  else if(PetSupport::Clear(F,Aim,Point,First.Actor))Origin=Aim;
  else return;
 }
 bool Linked=false;
 if(!Echo){
  FieldPet::FSignal State;
  State.HP=F.HP/FMath::Max(1.f,F.P->MaxHP());
  State.Mana=F.Magic.Mana/FMath::Max(1.f,F.Magic.MaxMana);
  State.Magazine=F.Ammo/float(FMath::Max(1,F.P->Magazine()));
  State.Enemy=First.HP/FMath::Max(1.f,First.Max);
  State.Distance=float(FVector::Distance(F.Eye->GetComponentLocation(),Point)*.01);
  State.Winding=First.Wind>0;
  State.Hurt=RecentHit>0;State.Loaded=RecentLoad>0;State.Aimed=F.Aim>.5f;
  State.Dodged=RecentDodge>0;State.Spell=RecentSpell>0;
  State.Warden=First.Boss();State.Crowd=PetSupport::Grouped(F,Lead);
  State.Plated=PetSupport::Surface(F,First).Armor;
  const int Code=FieldPet::Code(*F.P,Id);
  Trigger=FieldPet::Prepare(Id,Code,State);
  const float JustBefore=Link.Left;
  const bool Suited=FieldPet::Suits(Id,Link.School);
  Linked=Link.Answer(Id,Trigger);
  Matched=Linked&&Suited;
  if(Matched)++Affinities;
  if(Linked){
   ++Answers;AnswerTime=FieldPet::FReplyPose::ReplySpan;ChargeAtHit=JustBefore;
  }
  Pair=PetLaurel::Apply(Trigger,Id,Code,PetLaurel::Medals(*F.P,Id));
  Period=Cooldown=Trigger.Period(Id);
  Follow=Trigger.Read(S::Echo)>0?.62f:0;
  ++Assists;
  if(F.P->Plate==UndertowPlate::Accord)F.Ward.Cue(F,UndertowPlate::EEvent::Assist);
  Benefit(F,Trigger);
 }
 const auto Boost=Echo?PetTraining::FBoost{}:Training.Boost();
 const int HitLimit=FMath::Min(4,Trigger.Hits()+Boost.Extras);
 const float Ceiling=Trigger.Strength(Id)*(Echo?Trigger.Read(S::Echo):1.f+Boost.Power);
 const float Power=Ceiling*FMath::Max(1.f,F.P->DPSFor(F.P->Equipped));
 TArray<PetSupport::FHit,TInlineAllocator<24>> List;
 List.Add(PetSupport::FHit{First.Actor,-1});
 if(HitLimit>1&&PartnerCombat::Conducts(Id))PetSupport::Conduct(F,Point,Species.Range,HitLimit,List);
 else if(HitLimit>1){
  for(const FHostile& B:F.Bots){
   if(B.Actor==First.Actor||B.HP<=0||!IsValid(B.Actor)||B.Cloaked)continue;
   const auto End=Wildhunt::Body(B);
   const double D2=FVector::DistSquared(Point,End);
   if(D2<=600.*600.&&PetSupport::Clear(F,Point,End,B.Actor)&&PetSupport::Within(F,B,Species.Range))
    List.Add(PetSupport::FHit{B.Actor,D2});
  }
  List.Sort([](const auto& A,const auto& B){return A.Range<B.Range;});
 }
 const FLinearColor Color=Ink(Id);
 Flash=.32f;Destination=Point;
 const int Style=Id==FieldPet::Faro?0:Id==FieldPet::Nori?4:3;
 FluxWorldSound(F.GetWorld(),Voice(Id,2),Origin,Echo?.22f:.43f,2200);
 F.Flare(Origin,Color,64,.17f,1);
 if(Linked)PetSupport::Flourish(F,Id,Origin,true);
 int Hit=0;
 FVector Previous=Origin;
 {
 TGuardValue<bool> Suppress(Releasing,true);
 for(const auto& Item:List){
  if(Hit>=HitLimit||F.HP<=0||F.Clear||F.Dead||!F.P||F.P->PetSlot!=Id)break;
  const int Index=PetSupport::Locate(F,Item.Actor);
  if(Index==INDEX_NONE)continue;
  FHostile& B=F.Bots[Index];
  const auto End=Wildhunt::Body(B);
  const bool Secondary=Item.Range>=0;
  const auto Start=Secondary&&!PartnerCombat::Conducts(Id)?Point:Previous;
  if(!PetSupport::Clear(F,Start,End,B.Actor))continue;
  if(Secondary&&PartnerCombat::Conducts(Id)&&FVector::DistSquared(Start,End)>600.*600.)break;
  // Every target passes through the existing damage accounting and boss
  // gates. Don't finish an unpaid carrier before its interrupt window.
  const bool Boss=B.Boss();
  const auto State=PetSupport::Surface(F,B);
  auto Impact=PartnerCombat::Assist(Id,Trigger,State,Echo,Secondary);
  if(State.Ordinary&&!Echo)Impact.Stun+=Boost.Stun;
  float Amount=FMath::Min(Impact.Scale*Power*(Secondary?.65f:1.f),B.Max*(Boss?.019f:.55f));
  if(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave)
   Amount=FMath::Min(Amount,FMath::Max(0.f,B.HP-1.f));
  if(Amount<=0)continue;
  const float Stagger=Trigger.Read(S::Stun)+(B.Pursuit.Kind||B.Caravan.Kind?0.f:Boost.Stun);
  if(!FieldPet::Newcomer(Id)&&!Echo&&!Boss&&!B.Patrol.Kind&&Stagger>0)B.Stun=FMath::Max(B.Stun,Stagger);
  if(!FieldPet::Newcomer(Id)&&!Echo&&!Secondary&&Trigger.Read(S::Mark)>0)
   Paint(B.Actor,Trigger.Read(S::Mark)*.01f,3.2f+Trigger.Read(S::Duration));
  if(FieldPet::Newcomer(Id)){
   if(!Echo&&!Secondary&&Impact.Mark<=0&&Trigger.Read(S::Mark)>0){
    Impact.Mark=Trigger.Read(S::Mark)*.01f;Impact.Time=3.2f+Trigger.Read(S::Duration);
   }
   if(!Echo&&!Hit)F.Calling.Assist(F,B);
   if(Deliver(F,Index,Amount,Start,Impact,false)){++Contacts;++Hit;Previous=End;}
   else if(PartnerCombat::Conducts(Id))break;
   continue;
  }
  if(Id==FieldPet::Tock)F.Pyro.Arc(F,Secondary?Point:Origin,End,Secondary?.64f:.96f,true);
  if(Id==FieldPet::Faro&&!Secondary)F.Pyro.Fire(F,End,46.f,FVector::UpVector,false);
  F.TraceLight(Secondary?Point:Origin,End,Style,Secondary?1.6f:2.5f,.16f);
  F.Flare(End,Color,88,.16f,1);
  for(int J=0;J<(Secondary?2:5);J++){
   const auto Dir=FVector(1,0,.48).RotateAngleAxis(72.*J+Id*23.,FVector::UpVector);
   F.Particle(End+12.*Dir,Dir*176.,FVector(9,3,3),.21f,true);
  }
  if(!Echo&&!Hit)F.Calling.Assist(F,B);
  ++Contacts;++Hit;
  F.Damage(Index,Amount);
 }
 }
 if(!Echo&&Hit){
  Training.Spent();
  Observe(F,{PetTraining::EStep::Assist});
  ArmArt(F,FieldPet::Arts::ECause::Assist);
  Result=FString::Printf(TEXT("%s    /    %d hit"),ANSI_TO_TCHAR(FieldPet::Card(Id).Signature),Hit);
  if(Pair>=0){
   Result=ANSI_TO_TCHAR(PetLaurel::Gift(Id,Pair).Name);
   // Brief linked chevrons next to the companion. Never obscure the reticle.
   const auto Up=FVector::UpVector;
   const auto Right=F.Eye->GetRightVector();
   if(!F.OutputCab.Applied.Compact&&FVector::DistSquared(Origin,F.Eye->GetComponentLocation())>118.*118.){
    for(int Row=0;Row<2;++Row){
     const auto Rim=Origin+Up*(18.+Row*5.);
     for(int Side:{-1,1})F.TraceLight(Rim+Right*(Side*6.)+Up*3.,Rim,Style,.96f,.18f);
    }
   }
  }
  if(Linked)Result=ANSI_TO_TCHAR(FieldPet::Reply(Id));
  Focus=Linked?FieldPet::FReplyPose::ReplySpan:1.3f;
 }
}

void FPetTeam::Tick(AField& F,float Dt)
{
 Sync(F);
 if(Dt<=0||F.Menu)return;
 F.Duets.Tick(F,Dt);
 ArtStep(F,Dt);
 Link.Advance(Dt);
 Cooldown=FMath::Max(0.f,Cooldown-Dt);
 Training.Advance(Dt);
 if(!Playing(F)){Training.Cancel();for(auto& Trail:Trails)Trail={};return;}
 if(TrailLive()){Embers(F,Dt);if(!Playing(F))return;}
 const bool Arriving=TravelTime<.32f;
 TravelTime+=Dt;
 if(Arriving&&TravelTime>=.32f){
  const auto At=Source(F);
  FluxWorldSound(F.GetWorld(),FieldPet::ArriveCue(Id),At,.39f,2200);
  PetSupport::Flourish(F,Id,At,false);
 }
 auto Decay=[Dt](float& Timer){Timer=FMath::Max(0.f,Timer-Dt);};
 Decay(AnswerTime);
 Decay(MarkTime);Decay(Flash);Decay(Toast);Decay(Joy);Decay(Focus);
 Decay(RecentDodge);Decay(RecentHit);Decay(RecentLoad);Decay(RecentSpell);
 if(!MarkTime||PetSupport::Locate(F,Marked)==INDEX_NONE){Marked.Reset();MarkScale=MarkTime=0;}
 if(Training.Mask)TrainingStep(F);
 if(F.Hurt>0)RecentHit=3;
 if(F.Cast>0)RecentSpell=4;
 if(F.Evade>0)RecentDodge=4;
 if(Follow>0){
  Decay(Follow);
  if(Follow<=0)Release(F,Target(F),true);
  return;
 }
 if(Charge>0){
  Decay(Charge);
  const int I=PetSupport::Locate(F,Pending);
  if(I!=INDEX_NONE)Destination=Wildhunt::Body(F.Bots[I]);
  if(Charge<=0){
   Pending.Reset();
   if(I!=INDEX_NONE){
    const int Ready=PetSupport::Protected(F,F.Bots[I])?Target(F):I;
    if(Ready!=INDEX_NONE)Release(F,Ready,false);
   }
   if(Cooldown<=0)Cooldown=.38f;
  }
  return;
 }
 if(Cooldown>0)return;
 const int Lead=Target(F);
 if(Lead==INDEX_NONE){Cooldown=.14f;return;}
 Pending=F.Bots[Lead].Actor;
 Destination=Wildhunt::Body(F.Bots[Lead]);
 Charge=.33f;
 FluxWorldSound(F.GetWorld(),Voice(Id,1),Source(F),.32f,2200);
}

#include "PartnerHits.inl"
#include "PetArts.inl"
#include "PetTraining.inl"
