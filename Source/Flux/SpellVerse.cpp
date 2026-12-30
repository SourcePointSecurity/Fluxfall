#include "SpellVerse.h"
#if FLUX_SPELL_VERSES
#include "Field.h"
#include "Wildhunt.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

namespace FluxVerses
{
 static FPoint Point(FVector Position){return {Position.X,Position.Y,Position.Z};}
 static FVector World(FPoint Position){return {Position.X,Position.Y,Position.Z};}
 static bool Mode(const AField& F)
 {
  if(!F.P||!F.Ready||!F.Eye||!F.GetWorld()||F.Dead||F.Clear||F.HP<=0||F.Wait>0||F.Showcase||
     F.AirGate.Open||F.Trek.Choosing(F)||F.Swarm.Resting(F)||F.Proof.Leaving)return false;
  if(!F.Proof.Active)return true;
  if(F.P==F.Story||F.Proof.Console||F.Proof.Pending)return false;
  return F.Proof.GardenActive()||F.Proof.Exercise.Enabled||(!F.Proof.Current.Interrupted&&!F.Proof.Current.Done);
 }
 static bool Senior(const FHostile& B)
 {
  return B.Boss()||B.Giant||B.Pursuit.Kind||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind;
 }
 static bool Threat(const FHostile& B){return B.Wind>0&&B.Stun<=0;}
 const FHit* FVoice::Find(const AActor* Actor)const
 {
  if(!Actor)return nullptr;
  for(const auto& Hit:Hits)if(Hit.Target.Get()==Actor)return &Hit;
  return nullptr;
 }
 static int Seek(AField& F,const FTrack& Track,const FView& View,const FVoice* Voice)
 {
  const bool Opening=!Voice;
  const auto Kind=Track.Plan.Kind();
  const auto Eye=World(View.Player);
  // A handoff is a real line through the scene. It cannot jump through
  // a wall even if the player happens to see both openings.
  const bool Jump=!Opening&&Track.NextBeat>0&&
      ((Kind==EKind::Storm&&Track.Plan.B())||Kind==EKind::Seed);
  const bool Post=!Opening&&Kind==EKind::Wolf&&Track.Plan.B();
  const auto Origin=World(Post?Track.Anchor:Track.Previous);
  int Best=INDEX_NONE;
  double Score=Skip;
  for(int I=0;I<F.Bots.Num();++I){
   const auto& B=F.Bots[I];
   if(!F.Magic.Evolution.Target(F,B))continue;
   const auto Where=Wildhunt::Body(B);
   const bool Hit=Jump&&Voice->Find(B.Actor);
   const double Price=Priority(Track,View,I,Point(Where),Hit,Threat(B),Opening);
   if(Price>=Score||!F.Calling.Visible(F,Eye,Where,B.Actor))continue;
   if((Jump||Post)&&!F.Calling.Visible(F,Origin,Where,B.Actor))continue;
   Best=I;Score=Price;
  }
  return Best;
 }
 static bool Ground(AField& F,const FView& View,double Reach,FPoint& Result)
 {
  const auto Eye=World(View.Player);
  const auto Finish=Eye+World(View.Aim)*Clamp(Reach,180.,1640.);
  FHitResult Trace;
  FCollisionQueryParams Query(NAME_None,false,&F);
  const bool Blocked=F.GetWorld()->LineTraceSingleByChannel(Trace,Eye,Finish,ECC_Visibility,Query);
  if(Blocked&&Trace.bStartPenetrating)return false;
  const auto Goal=Blocked?Trace.ImpactPoint+Trace.ImpactNormal*67.:Finish;
  const auto At=F.Nav.OnFloor(Goal);
  if(!F.Nav.Walkable(At))return false;
  const auto Anchor=At+FVector(0,0,79);
  if(!F.Calling.Visible(F,Eye,Anchor))return false;
  Result=Point(Anchor);
  return Result.Sane()&&(Result-View.Player).Size2()<=(Reach+66.)*(Reach+66.);
 }
}

bool FSpellVerse::Pending()const
{
 for(const auto& Voice:Voices)if(Voice.Active())return true;
 return false;
}
bool FSpellVerse::Current(const AField& F,int School)const
{
 if(!FluxVerses::School(School)||!FluxVerses::Mode(F))return false;
 const auto& Voice=Voices[School];
 return Voice.Running&&Voice.Owner.Get()==F.P.Get()&&Voice.Stage==F.P->Wave&&
   Voice.Hero==F.P->Hero&&Voice.Practice==F.Proof.Active&&
   F.P->SpellSlot(Voice.Slot)==School&&F.P->VerseChoice(School)==Voice.Track.Plan.Form&&
   F.Magic.VersePayload[School].IsValid();
}
bool FSpellVerse::Prepare(AField& F,int School,FluxVerses::FTicket& Ticket)
{
 namespace V=FluxVerses;
 Ticket={};
 if(!V::School(School)||!V::Mode(F)||F.Menu||Voices[School].Running||
    (F.P->SpellSlot(0)!=School&&F.P->SpellSlot(1)!=School))return false;
 const auto Recipe=V::Plan(*F.P,School,F.P->VerseChoice(School),F.P->VerseMK(School));
 if(!Recipe.Ready())return false;
 const V::FView View{V::Point(F.Eye->GetComponentLocation()),V::Point(F.GetControlRotation().Vector()),INDEX_NONE};
 V::FSample State{View.Player,View.Aim,{},false,false,false};
 if(!State.Sane())return false;
 V::FPoint Where=View.Player+View.Aim*V::Clamp(Recipe.Reach()*.54,250.,896.);
 Ticket.Track.Plan=Recipe;
 const int Selected=Recipe.LockOn()||Recipe.Anchored()||School==3?
   V::Seek(F,Ticket.Track,View,nullptr):INDEX_NONE;
 if(Selected>=0){
  const auto& B=F.Bots[Selected];
  Ticket.Target=B.Actor;
  State.Found=true;State.Fresh=true;State.Wind=V::Threat(B);
  State.Target=Where=V::Point(Wildhunt::Body(B));
 }else if(Recipe.LockOn()||(Recipe.Anchored()&&!V::Ground(F,View,Recipe.Reach(),Where))){
  ++Misses;Ticket={};return false;
 }
 return Ticket.Track.Begin(Recipe,State,Where);
}
void FSpellVerse::Start(AField& F,const FluxVerses::FTicket& Ticket)
{
 const auto& Recipe=Ticket.Track.Plan;
 const int Id=Recipe.Id;
 if(!F.P||!Recipe.Ready()||!F.Magic.VersePayload[Id]||Voices[Id].Running)return;
 auto& Voice=Voices[Id];
 Voice.Track=Ticket.Track;
 Voice.Target=Ticket.Target;
 Voice.Owner=F.P.Get();Voice.Stage=F.P->Wave;Voice.Hero=F.P->Hero;
 Voice.Practice=F.Proof.Active;Voice.Slot=F.P->SpellSlot(0)==Id?0:1;
 Voice.Hits.Reset(FluxVerses::Victims);
 Voice.PickedAt=0;Voice.Running=true;++Launches;
 // Local cast sound stays audible when the marker is at maximum reach.
 FluxWorldSound(F.GetWorld(),FluxVerses::Sound(Id,Recipe.Form),
    FluxVerses::World(FluxVerses::Mix(Voice.Track.Player,Voice.Track.Focus,.18)),Id==3?.31f:.45f,2700);
}
FluxVerses::FSample FSpellVerse::Observe(AField& F,FluxVerses::FVoice& Voice)
{
 namespace V=FluxVerses;
 const auto& State=Voice.Track;
 const auto& Recipe=State.Plan;
 const V::FPoint Origin=V::Point(F.Eye->GetComponentLocation()),Dir=V::Point(F.GetControlRotation().Vector());
 V::FSample Sample{Origin,Dir,{},false,false,false};
 if(!Recipe.Selects()||State.Locked||!State.Pending())return Sample;
 const auto Kind=Recipe.Kind();
 const bool Handoff=(Kind==V::EKind::Storm&&Recipe.B())||Kind==V::EKind::Seed;
 const bool Free=Kind==V::EKind::Wolf||(Kind==V::EKind::Storm&&!Recipe.B());
 const int Previous=F.Calling.Find(Voice.Target,F);
 int Chosen=Previous;
 const bool Replant=Handoff&&Voice.PickedAt!=State.NextBeat;
 if(Free||Replant){
  Chosen=V::Seek(F,State,{Origin,Dir,Previous},&Voice);
  Voice.PickedAt=State.NextBeat;
 }else if(Previous>=0){
  const auto& B=F.Bots[Previous];
  const auto Body=Wildhunt::Body(B);
  const auto Bound=Recipe.Reach()+(Handoff?Recipe.Jump():0.);
  if(!F.Magic.Evolution.Target(F,B)||(V::Point(Body)-Origin).Size2()>Bound*Bound||
     !F.Calling.Visible(F,V::World(Origin),Body,B.Actor))Chosen=INDEX_NONE;
 }
 if(Chosen<0){Voice.Target.Reset();return Sample;}
 const auto& Bot=F.Bots[Chosen];
 Voice.Target=Bot.Actor;
 Sample.Target=V::Point(Wildhunt::Body(Bot));
 Sample.Found=true;Sample.Fresh=Previous!=Chosen||Replant;Sample.Wind=V::Threat(Bot);
 Sample.Unpaid=Handoff&&!Voice.Find(Bot.Actor);
 return Sample;
}
bool FSpellVerse::Pulse(AField& F,FluxVerses::FVoice& Voice,const FluxVerses::FMap& Hit)
{
 namespace V=FluxVerses;
 const auto& Recipe=Voice.Track.Plan;
 const int Id=Recipe.Id;
 const auto Payload=F.Magic.VersePayload[Id];
 if(!Payload||!Current(F,Id)||F.Menu)return false;
 ++Pulses;
 if(Hit.Used<=0)return true;
 const auto Eye=F.Eye->GetComponentLocation();
 auto Price=[&](const FHostile& B,int Zone){
  const V::FEnemy New{};
  const auto* Before=Voice.Find(B.Actor);
  return Voice.Track.Book.Amount(Recipe,Before?Before->Record:New,Hit.Index,B.Max,V::Senior(B))*
   Hit.Weight(Recipe,Zone);
 };
 struct FCandidate {TWeakObjectPtr<AActor> Actor;double Cost;};
 TArray<FCandidate,TInlineAllocator<16>> Queue;
 // Snapshot weak identities, never indices. Strike can remove an enemy,
 // swap the final actor into its place or fire an evolution afterwards.
 for(const auto& B:F.Bots){
  if(!F.Magic.Evolution.Target(F,B))continue;
  const auto Body=V::Point(Wildhunt::Body(B));
  const int Zone=Hit.Region(Body);
  if(Zone<0||!(Price(B,Zone)>0.))continue;
  const double Cost=Voice.Target.Get()==B.Actor?-1.:(Body-Hit.Center).Size2()+Zone*1.e7;
  Queue.Add(FCandidate{B.Actor,Cost});
 }
 Queue.StableSort([](const FCandidate& L,const FCandidate& R){return L.Cost<R.Cost;});
 int Connected=0;
 for(const auto& Pick:Queue){
  if(Connected>=Hit.Limit)break;
  const int I=F.Calling.Find(Pick.Actor,F);
  if(I<0)continue;
  const auto& Bot=F.Bots[I];
  if(!F.Magic.Evolution.Target(F,Bot))continue;
  const auto Body=Wildhunt::Body(Bot);
  const auto Location=V::Point(Body);
  const int Zone=Hit.Region(Location);
  if(Zone<0)continue;
  const double Value=Price(Bot,Zone);
  if(!(Value>0.))continue;
  const auto Ray=V::World(Hit.Shape[Zone].Along(Location));
  if(!F.Calling.Visible(F,Eye,Body,Bot.Actor)||!F.Calling.Visible(F,Ray,Body,Bot.Actor)){
   ++Stops;continue;
  }
  const bool Counter=Pick.Actor==Voice.Target&&V::Threat(Bot);
  // Share the exact original invocation. This preserves its single
  // evolution ticket, paid-cast hooks, element and per-cast leech cap.
  const bool Positive=F.Magic.Strike(F,I,Payload,float(Value),false);
  if(!Voice.Running||Payload!=F.Magic.VersePayload[Id])return false;
  if(!Positive){++Stops;continue;}
  auto* Paid=Voice.Hits.FindByPredicate([&](const V::FHit& Entry){
   return Pick.Actor.HasSameIndexAndSerialNumber(Entry.Target);
  });
  if(!Paid){Paid=&Voice.Hits.AddDefaulted_GetRef();Paid->Target=Pick.Actor;}
  if(!Voice.Track.Book.Pay(Paid->Record,Hit.Index,Value))return false;
  ++Connected;++Contacts;Raw+=Value;
  if(!Current(F,Id)||F.Menu)return false;
  const double Ward=Voice.Track.Ward(Hit,Counter);
  if(Ward>0.){
   const float Health=F.P->MaxHP();
   const float Extra=FMath::Min(float(Ward)*Health,FMath::Max(0.f,Health*.50f-F.Shield));
   if(Extra>0.f){F.Shield+=Extra;++Awards;}
  }
  if(Recipe.Kind()==V::EKind::Thread&&!F.Proof.Active){
   const int After=F.Calling.Find(Pick.Actor,F);
   if(After>=0){
    FCallingCombat::FGrant Grant;
    Grant.Impulse=float(V::Clamp(Recipe.Cast.Pull/180.,0.,1.75)*(Recipe.B()?.70:-.70));
    const auto Tow=V::World(Recipe.B()?Voice.Track.Player:Voice.Track.Anchor);
    F.Calling.ApplyStatus(F,F.Bots[After],{Pick.Actor,Tow,0.f,Grant});
   }
  }
 }
 if(!Connected)++Misses;
 return true;
}
void FSpellVerse::Tick(AField& F,float Dt)
{
 if(F.Menu||!(Dt>0.f&&FMath::IsFinite(Dt)))return;
 for(int Id=0;Id<FluxVerses::Schools;++Id){
  auto& Voice=Voices[Id];
  if(!Voice.Running)continue;
  if(!Current(F,Id)){Cancel(F,Id);continue;}
  const bool Advanced=FluxVerses::Step(Voice.Track,Dt,
   [&](const FluxVerses::FTrack&,double){return Observe(F,Voice);},
   [&](FluxVerses::FTrack&,const FluxVerses::FMap& Hit){return Pulse(F,Voice,Hit);});
  if(!Advanced||!Voice.Active())Cancel(F,Id);
 }
}
void FSpellVerse::Cancel(AField& F,int School)
{
 if(!FluxVerses::School(School))return;
 auto& Voice=Voices[School];
 if(Voice.Running)++Retired;
 Voice.Running=false;Voice.Track={};Voice.Hits.Reset();Voice.Target.Reset();Voice.Owner.Reset();
 F.Magic.VersePayload[School].Reset();
}
#endif
