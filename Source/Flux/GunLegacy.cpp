#include "GunLegacy.h"
#if FLUX_GUN_LEGACY
#include "Field.h"
#include "Wildhunt.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace GunLegacy
{
 static bool AllowedField(const AField& F)
 {
  if(!F.P||!F.Ready||!F.Eye||F.Menu||F.Clear||F.Dead||F.HP<=0||F.Wait>0||F.Showcase||
     F.AirGate.Open||F.Trek.Choosing(F)||F.Swarm.Resting(F)||F.Proof.Leaving)return false;
  if(!F.Proof.Active)return true;
  if(F.P==F.Story||F.Proof.Console||F.Proof.Pending)return false;
  return F.Proof.GardenActive()||F.Proof.Exercise.Enabled||(!F.Proof.Current.Interrupted&&!F.Proof.Current.Done);
 }
 static bool OpenTarget(const AField& F,const FHostile& B)
 {
  return F.P&&IsValid(B.Actor)&&B.HP>0&&B.Max>0&&B.Pos.Z> -1400.&&
   !B.Cloaked&&!B.Moon.Active&&!(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave);
 }
 static bool Senior(const FHostile& B)
 {
  return B.Boss()||B.Giant||B.Pursuit.Kind||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind;
 }
 static bool Passive(const AField& F)
 {
  return F.Blades.Applying||F.InNova||F.Pets.Releasing||F.Calling.Resolving||
    F.Duets.Issuing||F.Proof.SpellContact;
 }
}

bool FGunLegacy::Bound(const AField& F)const
{
 return F.P&&F.P.Get()==Owner.Get()&&F.P->Equipped==Gun&&F.P->Wave==Stage&&
   F.Proof.Active==Room&&Hero==F.P->Hero&&F.P->LegacyCode(Gun)==Chain.Kit.Code;
}
bool FGunLegacy::Running(const AField& F)const
{
 return Bound(F)&&Chain.Kit.Ready()&&GunLegacy::AllowedField(F);
}
void FGunLegacy::Clear()
{
 // The delay survives an ordinary swap or a respec. Reacquiring a gun
 // cannot pay a second reward from a shot that was already in the air.
 ++Epoch;if(!Epoch)Epoch=1;
 Issued=0;Chain.Bind({},0,false);
 Mark={};Candidate={};Next={};Burst={};Beat={};BeatMark={};TouchTime=-1;Visible=0;Pace=1;
 Gun=-1;Hero=-1;Stage=-1;Rank=0;Refresh=false;Owner.Reset();
 Payee.Reset();Message.Reset();Hide();
}
void FGunLegacy::Change(AField& F)
{
 Clear();
 if(!F.P)return;
 const auto& P=*F.P;
 Gun=P.Equipped;
 if(Gun<0||Gun>=P.GunCount()){Gun=-1;return;}
 Stage=P.Wave;Hero=P.Hero;Owner=F.P.Get();Room=F.Proof.Active;Rank=P.LegacyMK(Gun);
 const int Word=P.LegacyCode(Gun);
 if(Word)Chain.Bind(GunLegacy::Build(P,Gun,Word,Rank),0,false);
}
bool FGunLegacy::Sync(AField& F)
{
 if(!F.P||Resolving||!GunLegacy::AllowedField(F))return false;
 if(!Bound(F)||Issued==MAX_uint32)Change(F);
 // Changes made in the Gunsmith affect the next sequence. An active
 // sequence keeps its exact interval, payoff and position until it ends.
 if(Refresh&&Gun>=0&&!Chain.Armed()&&!Chain.Braced&&!Burst.Active()&&!Beat.Active()&&!Beat.Steady){
  if(Chain.Kit.Code)Chain.Kit=GunLegacy::Build(*F.P,Gun,Chain.Kit.Code,F.P->LegacyMK(Gun));
  Refresh=false;
 }
 return Gun>=0&&Chain.Kit.Ready();
}
void FGunLegacy::Stamp(AField& F,FFluxOffense& Shot)
{
 if(!F.P||Shot.Id!=F.P->Equipped||!Sync(F)||GunLegacy::Passive(F))return;
 Shot.LegacyEpoch=Epoch;Shot.LegacySerial=++Issued;
}
void FGunLegacy::Contact(AField& F,const FHostile& B,const FFluxOffense& Shot,bool InHands,bool& Used,float Aim)
{
 // The shot-credit object lives for the whole release. Piercing sweeps
 // copy its marks forward and a volley of pellets shares this one bit.
 if(Used||!InHands||!Shot.LegacySerial||Shot.LegacyEpoch!=Epoch||Shot.Id!=Gun||
    Shot.LegacySerial>Issued||!Running(F)||Resolving||GunLegacy::Passive(F))return;
 Used=true;
 if((!Chain.Charge()&&!Beat.Accepts(Shot.LegacySerial))||!GunLegacy::OpenTarget(F,B))return;
 Candidate.Actor=B.Actor;Candidate.At=Wildhunt::Body(B);Candidate.Origin=F.GetActorLocation();
 Candidate.Sequence=Shot.LegacySerial;Candidate.Sight=Aim>=.50f;TouchTime=F.Clock;
}
bool FGunLegacy::Match(const AField& F,const FHostile& B)
{
 if(TouchTime<0)return false;
 const bool Same=TouchTime==F.Clock&&Candidate.Actor.IsValid()&&Candidate.Actor.Get()==B.Actor;
 Next=Candidate;Candidate={};TouchTime=-1;
 return Same&&!Resolving&&!GunLegacy::Passive(F)&&Running(F);
}
void FGunLegacy::Receive(AField& F,const FHostile& B,float Before,float Amount,bool Direct)
{
 // Called after the final damage guard, before a plate is refilled or a
 // defeated actor is removed. Zero-loss requests are never activations.
 if(!(Amount>0&&Before>0&&FMath::IsFinite(Amount)&&FMath::IsFinite(B.HP)))return;
 const float Loss=F.Proof.Active&&F.Proof.Exercise.Enabled?F.Proof.Exercise.LastLoss:
  FMath::Min(Before,Before-B.HP);
 if(!(Loss>0&&FMath::IsFinite(Loss)))return;
 if(Resolving){
  if(PaidDamage<=0&&Payee.IsValid()&&Payee.Get()==B.Actor)PaidDamage=Loss;
  return;
 }
 if(!Direct||!Next.Actor.IsValid()||Next.Actor.Get()!=B.Actor||GunLegacy::Passive(F)||!Running(F))return;
 if(Beat.Accepts(Next.Sequence)){
  ResolveBeat(F,Next);Next={};return;
 }
 if(!Chain.Charge())return;
 ++Contacts;
 const GunLegacy::FContact Report{
  Next.Sequence,Next.Sight,B.HP>0||F.Proof.Active,Next.Actor.Get()==Mark.Actor.Get(),
  FVector::DistSquared2D(Next.Origin,Mark.Origin),FVector::DistSquared(Next.At,Mark.At)
 };
 Note(F,Chain.Hit(Report,Issued),Next);
 Next={};
}
void FGunLegacy::Cast(AField& F,int School)
{
 if(!F.P||!GunLegacy::School(School)||GunLegacy::Passive(F)||!Sync(F)||
    Chain.Kit.Path()!=GunLegacy::EPath::Rainmaker||
    (F.P->SpellSlot(0)!=School&&F.P->SpellSlot(1)!=School))return;
 // ArcCombat calls here only after charging a new cast. Recasts, echoes
 // and class abilities never enter this hook.
 const auto State=Chain.Spell(School,Issued);
 if(State==GunLegacy::EEvent::Prime)Note(F,State,{});
 else if(State==GunLegacy::EEvent::Release)Note(F,State,Mark);
}
void FGunLegacy::Note(AField& F,GunLegacy::EEvent State,const GunLegacy::FMarker& Hit)
{
 namespace L=GunLegacy;
 if(State==L::EEvent::None)return;
 if(State==L::EEvent::Prime){Mark=Hit;++Primes;Visible=0;return;}
 ++Starts;
 const auto& Rule=Chain.Kit;
 Burst={Rule,Hit,Gun,Chain.ElementId,F.P->DPSFor(Gun)};
 Mark={};
 const bool Brace=Rule.Path()==L::EPath::Switchback;
 const FVector From=Brace?F.GetActorLocation():Burst.Target.At;
 FluxWorldSound(F.GetWorld(),L::Sound(Rule.Code),From,.42f,3600);
 if(!Brace)return;
 Burst.Resolved=true;
 if(Rule.Final()){
  const int Space=FMath::Max(0,F.P->Magazine()-F.Ammo);
  const int Extra=F.Reload<=0?FMath::Min(Space,Rule.Rounds()):0;
  if(Extra){F.Ammo+=Extra;F.Mags.Add(Gun,F.Ammo);}
  Message=Extra?FString::Printf(TEXT("Loose rounds    +%d"),Extra):FString(TEXT("Braced"));
 }else{
  Message=TEXT("Quick lever    /    reload now");
  if(F.Reload>0)StartReload(F);
 }
 ++Payments;Visible=1.18f;
 Offer(F,Hit);
}
float FGunLegacy::Recoil(const AField& F)const
{
 if((Chain.Braced<=0&&Beat.Steady<=0)||!Running(F))return 1.f;
 return Chain.Recoil()*(Beat.Steady>0?GunLegacy::SettleScale:1.f);
}
void FGunLegacy::StartReload(AField& F)
{
 Pace=1.f;
 if(F.Reload<=0||!Running(F)||Resolving)return;
 const float Ratio=Chain.Reload();
 if(Ratio>0.f&&Ratio<1.f){Pace=1.f/Ratio;++Reloads;}
}
float FGunLegacy::ReloadStep(const AField& F)const
{
 // Advancing the existing clock faster keeps the hands, magazine,
 // completion event and HUD on a single uninterrupted animation.
 return Pace>1.f&&F.Reload>0&&Running(F)?Pace:1.f;
}
void FGunLegacy::Offer(AField& F,const GunLegacy::FMarker& Hit)
{
 namespace L=GunLegacy;
 if(Chain.Rest<=0||Chain.Kit.MK<L::TopMK||!Hit.Sequence||!Running(F))return;
 const int Paid=Burst.School;
 const int Other=L::PartnerSchool(Paid,F.P->SpellSlot(0),F.P->SpellSlot(1));
 if(!Beat.Begin(Chain.Kit,Issued,Paid,Other))return;
 BeatMark=Hit;BeatMark.Origin=F.GetActorLocation();++Beats;
}
void FGunLegacy::AdvanceBeat(AField& F,float Dt)
{
 namespace L=GunLegacy;
 if(Beat.Phase==L::EBeat::Idle)return;
 if(Chain.Rest<=0||Rank<L::TopMK){
  if(Burst.Reprise)Burst={};
  Beat={};BeatMark={};return;
 }
 if(Beat.Active()&&Beat.Paid>=0&&
    Beat.Partner!=L::PartnerSchool(Beat.Paid,F.P->SpellSlot(0),F.P->SpellSlot(1))){
  Beat.Fail(L::ESlip::School);
  if(Burst.Reprise)Burst={};
 }
 if(Beat.Timing()&&Chain.Kit.Path()==L::EPath::Faultline&&
   (!BeatMark.Actor.IsValid()||F.Calling.Find(BeatMark.Actor,F)==INDEX_NONE))Beat.Fail(L::ESlip::Mark);
 // Hitscan misses on classic guns have no damage callback or projectile.
 if(Beat.Phase==L::EBeat::Flight&&Issued<Beat.Ticket)Beat.Fail(L::ESlip::Miss);
 bool Neutral=false;
 if(Beat.Timing()&&!Beat.Released){
  auto* PC=::Cast<APlayerController>(F.GetController());
  Neutral=PC&&!PC->IsInputKeyDown(EKeys::LeftMouseButton)&&
    PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)<.15f;
 }
 Beat.Age(Chain.Kit,Dt,Neutral,F.Reload>0||F.Ammo<=0);
}
void FGunLegacy::Trigger(AField& F)
{
 namespace L=GunLegacy;
 // Multiple fire steps can share a frame. An unclaimed hitscan release is
 // already a miss when the next one starts, even before the next Tick.
 if(Beat.Phase==L::EBeat::Flight&&Issued<Beat.Ticket)Beat.Fail(L::ESlip::Miss);
 if(!Beat.Timing()||!Running(F)||Resolving||L::Passive(F)||F.Reload>0||F.Ammo<=0)return;
 // The rest of a committed pair or burst can fire after the player lifts.
 // Match AField::Shoot's pre-launch state. Only a new attack may spend
 // the attempt, even when its automatic tail would land inside gold.
 const int Model=Chain.Kit.Model;
 if((Model==22&&F.LineOps.Burst>0)||(Model==KilnFire::Trident&&F.Kiln.Remaining>0)||
    (Model==Brassline::Bobbin&&F.Brass.BobbinFollow())||(Model==AuroraBook::Tine&&F.Aurora.Pending))return;
 Beat.Launch(Chain.Kit,Issued,F.Aim>=.5f,FVector::DistSquared2D(F.GetActorLocation(),BeatMark.Origin));
}
void FGunLegacy::ResolveBeat(AField& F,const GunLegacy::FMarker& Hit)
{
 namespace L=GunLegacy;
 const auto& Rule=Chain.Kit;
 if(!Beat.Hit(Rule,Hit.Sequence,Hit.Actor==BeatMark.Actor))return;
 BeatMark=Hit;
 if(Rule.Path()==L::EPath::Switchback){
  Perfect(F);return;
 }
 // Settle through the existing guarded target picker on a later combat
 // step. Never mutate the enemy array inside the direct damage callback.
 Burst={Rule,Hit,Gun,Beat.Partner,F.P->DPSFor(Gun)};
 Burst.Reprise=true;
}
void FGunLegacy::Perfect(AField& F)
{
 namespace L=GunLegacy;
 const auto& Rule=Chain.Kit;
 if(!Beat.Complete(Rule))return;
 ++Perfects;
 if(Rule.Path()==L::EPath::Switchback){
  const bool Feed=F.Reload<=0&&F.Ammo>=0&&F.Ammo<F.P->Magazine();
  if(Feed){++F.Ammo;F.Mags.Add(Gun,F.Ammo);++Returned;}
  Message=Feed?TEXT("PERFECT   +1 round / steady"):TEXT("PERFECT   Steady for 1.25 s");
 }else if(Rule.Path()==L::EPath::Faultline){
  Message=FString::Printf(TEXT("PERFECT   Aftershock +%.0f"),PaidDamage);
 }else{
  Message=FString::Printf(TEXT("PERFECT   Relay / %s"),ANSI_TO_TCHAR(L::Element(Beat.Partner).Label));
 }
 Visible=float(Beat.Feedback);
 FluxWorldSound(F.GetWorld(),L::Sound(Rule.Code),F.GetActorLocation(),.28f,2600);
}
void FGunLegacy::Finish(AField& F)
{
 namespace L=GunLegacy;
 if(!Burst.Active()||Burst.Resolved||Resolving||!Running(F)||Burst.Gun!=Gun)return;
 Burst.Resolved=true;
 const auto& Rule=Burst.Kit;
 const bool Arc=Rule.Path()==L::EPath::Rainmaker;
 const bool Extra=Burst.Reprise;
 const bool Area=!Extra&&Rule.Final();
 if(Extra&&Beat.Phase!=L::EBeat::Impact)return;
 if(!Arc&&Rule.Path()!=L::EPath::Faultline)return;
 if(Arc&&!L::School(Burst.School))return;
 const auto Original=Burst.Target.Actor;
 const int Focus=F.Calling.Find(Original,F);
 if(Focus!=INDEX_NONE&&L::OpenTarget(F,F.Bots[Focus])&&!Area)
  Burst.Target.At=Wildhunt::Body(F.Bots[Focus]);
 const auto Spot=Burst.Target.At;
 struct FPick{TWeakObjectPtr<AActor> Key;double Distance;};
 TArray<FPick,TInlineAllocator<16>> Choices;
 auto Eligible=[&](const FHostile& B){
  if(!L::OpenTarget(F,B))return false;
  const bool Given=Original.IsValid()&&Original.Get()==B.Actor;
  if(!Area&&!Given)return false;
  const FVector At=Wildhunt::Body(B);
  if(Area&&FVector::DistSquared(At,Spot)>FMath::Square(double(Rule.Radius())))return false;
  return F.Calling.Visible(F,F.Eye->GetComponentLocation(),At,B.Actor)&&F.Calling.Visible(F,Spot,At,B.Actor);
 };
 for(const auto& B:F.Bots)if(Eligible(B)){
  const double D=Original.Get()==B.Actor?-1.:FVector::DistSquared(Spot,Wildhunt::Body(B));
  Choices.Add(FPick{B.Actor,D});
 }
 Choices.StableSort([](const FPick& A,const FPick& B){return A.Distance<B.Distance;});
 int Count=0;
 L::FMarker Survivor;
 for(const auto& Pick:Choices){
  if(Count>=(Extra?1:Rule.Targets())||!Running(F))break;
  const int Index=F.Calling.Find(Pick.Key,F);
  if(Index==INDEX_NONE||!Eligible(F.Bots[Index]))continue;
  auto& Bot=F.Bots[Index];
  if(Arc){
   const auto& Effect=L::Element(Burst.School);
   FCallingCombat::FGrant Grant;
   const float Scale=Extra?L::RelayScale:1.f;
   Grant.Arc=Scale*Effect.Arc;Grant.Stun=Scale*Effect.Stun;
   Grant.Chill=Scale*Effect.Chill;Grant.Burn=Scale*Effect.Burn;Grant.Impulse=Scale*Effect.Force;
   F.Calling.ApplyStatus(F,Bot,{Pick.Key,F.GetActorLocation(),0.f,Grant});
  }else{
   const float Amount=Extra?L::Aftershock(Burst.Damage,Bot.Max,L::Senior(Bot)):
     Rule.Damage(Burst.Damage,Bot.Max,L::Senior(Bot));
   if(Amount<=0)continue;
   {
    TGuardValue<bool> Busy(Resolving,true);
    TGuardValue<bool> NoPet(F.Pets.Releasing,true);
    TGuardValue<bool> NoClass(F.Calling.Resolving,true);
    Payee=Pick.Key;PaidDamage=0;
    F.Damage(Index,Amount,false,Gun);
    Payee.Reset();
   }
   if(PaidDamage<=0)continue;
   if(Extra)EchoDamage+=PaidDamage;
   else Delivered+=PaidDamage;
  }
  ++Count;
  if(Extra)break;
  ++Hits;
  if(Rule.MK>=L::TopMK&&!Survivor.Sequence){
   // Damage can remove or reorder bots. Reacquire the first survivor by
   // actor identity. An area finish still marks only one of its victims.
   const int Live=F.Calling.Find(Pick.Key,F);
   if(Live!=INDEX_NONE&&L::OpenTarget(F,F.Bots[Live])){
    Survivor=Burst.Target;Survivor.Actor=Pick.Key;Survivor.At=Wildhunt::Body(F.Bots[Live]);
   }
  }
 }
 if(!Running(F))return;
 if(Extra){
  if(Count)Perfect(F);
  else Beat.Fail(L::ESlip::Cover);
  return;
 }
 Visible=1.49f;
 if(!Count){++Denied;Message=TEXT("Mark spent    /    no clear target");return;}
 ++Payments;
 Offer(F,Survivor);
 if(Arc){
  if(Rule.Final()){
   auto& Cool=F.Magic.Cooldown[Burst.School];
   const float Saved=FMath::Min(FMath::Max(0.f,Cool),Rule.Cool());
   Cool-=Saved;
   Message=FString::Printf(TEXT("%s x%d   /   -%.2f s"),ANSI_TO_TCHAR(L::Element(Burst.School).Label),Count,Saved);
  }else{
   const float Gain=FMath::Min(Rule.Mana(),FMath::Max(0.f,F.Magic.MaxMana-F.Magic.Mana));
   F.Magic.Mana+=Gain;
   Message=FString::Printf(TEXT("%s    /    +%.0f mana"),ANSI_TO_TCHAR(L::Element(Burst.School).Label),Gain);
  }
 }else Message=FString::Printf(TEXT("%s    /    %d hit%s"),ANSI_TO_TCHAR(L::Finish(Rule.Code)),Count,Count==1?TEXT(""):TEXT("s"));
}
void FGunLegacy::Tick(AField& F,float Dt)
{
 if(F.Menu){Refresh=true;return;}
 if(Resolving)return;
 if(!GunLegacy::AllowedField(F)){
  if(Gun>=0)Clear();
  return;
 }
 // No simulated encounter step means no progress on a queued release.
 // In particular, a reconnect pause cannot resolve an attack or consume
 // part of the player's window while the rest of combat is suspended.
 if(!(Dt>0&&FMath::IsFinite(Dt)))return;
 Sync(F);
 if(Gun<0)return;
 if(F.Reload<=0)Pace=1.f;
 Visible=FMath::Max(0.f,Visible-Dt);
 const int MK=F.P->LegacyMK(Gun);
 if(MK!=Rank){
  const int New=GunLegacy::Attained(Rank,MK);
  Rank=MK;Refresh=true;
  if(New&&!F.Proof.Active&&!F.Practice){
   Message=FString::Printf(TEXT("MK %d    /    %s"),New,
    New==GunLegacy::FirstMK?TEXT("Legacy in Weapon Arts"):
     ANSI_TO_TCHAR(GunLegacy::Lessons[GunLegacy::Unlocked(New)-1]));
   Visible=3.5f;
  }
 }
 if(Candidate.Sequence&&TouchTime!=F.Clock){Candidate={};TouchTime=-1;}
 if(Chain.Armed()&&Chain.Kit.Path()==GunLegacy::EPath::Faultline&&!Chain.Kit.Alt()&&
    (!Mark.Actor.IsValid()||F.Calling.Find(Mark.Actor,F)==INDEX_NONE))Chain.LoseActor(Issued);
 Chain.Age(Dt,Issued);
 AdvanceBeat(F,Dt);
 if(!Chain.Armed())Mark={};
 if(!Burst.Active())return;
 Burst.Age+=Dt;
 if(Burst.Age+1.e-6f>=Burst.Delay())Finish(F);
 if(Burst.Age>=Burst.Duration())Burst={};
}
#endif
