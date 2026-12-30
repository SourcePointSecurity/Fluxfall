#include "Inlay.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "AudioFX.h"
#include "CrewRules.h"
#include "Engine/World.h"

namespace InlayPlay
{
 bool Clear(AField& F,const FVector& A,const FVector& B){
  const double D=FVector::Dist(A,B);
  if(D<1)return true;
  return F.Squad.PanelHit(A,(B-A)/D,float(D))<0&&
   !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
 // Keep actor identities while the field is being resolved. Damage can
 // remove an enemy and swap the last bot into that array slot.
 using FVictims=TArray<TWeakObjectPtr<AActor>,TInlineAllocator<4>>;
 FVictims Choose(AField& F,FVector Center,float Radius,AActor* First,int Limit,bool Ordinary){
  FVictims Targets;
  for(int Pass=0;Pass<Limit;++Pass){
   AActor* Pick=nullptr;
   double Near=Radius*Radius;
   for(const FHostile& B:F.Bots){
    if(!IsValid(B.Actor)||B.HP<=0||(Ordinary&&B.Boss()))continue;
    if(Targets.ContainsByPredicate([&](const auto& A){return A.Get()==B.Actor;}))continue;
    const FVector P=FluxWeakspot::Center(B,110);
    const double D=FVector::DistSquared(Center,P);
    if(D>Near||!Clear(F,Center,P))continue;
    if(First==B.Actor){Pick=B.Actor;break;}
    if(Limit>1){Pick=B.Actor;Near=D;}
   }
   if(!Pick)break;
   Targets.Add(TWeakObjectPtr<AActor>(Pick));
  }
  return Targets;
 }
 int Resolve(AField& F,AActor* Who){
  if(Who)return F.Bots.IndexOfByPredicate([Who](const FHostile& B){return Who==B.Actor&&B.HP>0;});
  return INDEX_NONE;
 }
}
bool FInlay::Live(const AField& F)const
{
 return F.Trek.Mode(F)&&F.Ready&&!F.Dead&&!F.Clear&&!F.Menu&&F.Wait<=0&&F.HP>0&&
   !F.Trek.Choosing(F)&&Beat.Hero==F.P->Hero&&Beat.Gun==F.P->Equipped&&Beat.Code&&Beat.Code==Filigree::Kit(*F.P);
}
void FInlay::Close(AField& F)
{
 Viewer.Stop(F);Active=false;Entry={};Cursor.Fence();
}
void FInlay::Reset(AField& F)
{
 Close(F);Reward.Reset();
 const uint32 Epoch=Beat.Serial;
 Beat={};Beat.Serial=Epoch;Beat.Next();
 FromReload=0;Embers={};Hush=0;Brief=Chime=NoticeTime=PrizeTime=0;Feedback.Reset();Follow.Reset();
 Change={};Redo=false;
#if !UE_BUILD_SHIPPING
 Trace={};
#endif
 if(!F.Trek.Mode(F))return;
 Filigree::Repair(*F.P,Crew::Count);
 Bind(F);
}
int FInlay::Settle(AField& F,int FirstAward)
{
 if(!F.Trek.Mode(F)||F.Proof.Leaving)return INDEX_NONE;
 const int Before=F.P->InlayBag;
 if(Filigree::Repair(*F.P,Crew::Count,FirstAward)<=0)return INDEX_NONE;
 const int Id=Filigree::Has(F.P->InlayBag,FirstAward)&&!Filigree::Has(Before,FirstAward)?FirstAward:F.P->InlayRecent;
 Reward=TEXT("Crew > Armor > Atelier     +    ")+Item(Id);PrizeTime=3.6f;
 FluxSoundAtGain(F.GetWorld(),638,.72f);
 return Id;
}
void FInlay::Bind(AField& F)
{
 if(!F.Trek.Mode(F))return;
 const int Fit=Filigree::Kit(*F.P);
 if(Beat.Code!=Fit||Beat.Hero!=F.P->Hero){
  Embers={};Hush=0;Brief=0;FromReload=0;Follow.Reset();
 }
 if(Beat.Gun!=F.P->Equipped)FromReload=0;
 Beat.Bind(F.P->Hero,Fit,F.P->Equipped);
}
void FInlay::Cue(AField& F,int Set,const FString& What,FVector Where)
{
#if !UE_BUILD_SHIPPING
 ++Trace.Fired[Set];
#endif
 const FString Note=FString(Name(Set))+TEXT("  ")+What;
 if(Brief>1.5f){Follow=Note;Brief=1.12f;}
 else{Feedback=Note;Follow.Reset();Brief=1.72f;}
 if(Chime<=0){
  FluxSoundAtGain(F.GetWorld(),640+Set,.4f);Chime=.30f;
 }
 F.Flare(Where,Tint(Set)*.65f,50,.24f,2,1.45f);
}
FString FInlay::Status(const AField& F)const
{
 if(PrizeTime>0&&!F.Dead&&!F.Clear&&F.Trek.Mode(F))return TEXT("+ ")+Item(F.P->InlayRecent)+TEXT("  /  Atelier");
 if(!Live(F))return FString();
 if(Brief>0)return Feedback;
 if(Beat.Forge>0)return FString::Printf(TEXT("Kiln    Hit in %.1fs"),Beat.Forge);
 if(Beat.Draft>0)return FString::Printf(TEXT("Gale    Hit in %.1fs"),Beat.Draft);
 if(Beat.Reclaim>0)return FString::Printf(TEXT("Reef    Dash in %.1fs"),Beat.Reclaim);
 if(Beat.Song>0)return FString::Printf(TEXT("Choir    Crit in %.1fs"),Beat.Song);
 if(Beat.Duel>0)return FString::Printf(TEXT("Loom   Other spell   %.1fs"),Beat.Duel);
 if(Beat.Still>=Filigree::Plant)return TEXT("Quay    Stagger ready");
 return FString();
}
void FInlay::Tick(AField& F,float Dt)
{
 if(!F.Trek.Mode(F)||!F.Ready||F.Menu||F.Dead||F.Clear||F.Wait>0||F.HP<=0||!(Dt>0))return;
 Bind(F);
 Beat.Step(Dt,F.Aim);
 Brief=Filigree::Left(Brief,Dt);Chime=Filigree::Left(Chime,Dt);
 PrizeTime=Filigree::Left(PrizeTime,Dt);
 if(Brief<=0&&!Follow.IsEmpty()){Feedback=Follow;Follow.Reset();Brief=1.48f;}
 if(!Live(F))return;
 if(Hush>0)Quiet(F);
 if(Embers.Left>0&&(Embers.Next-=Dt)<=0)Burn(F);
}
void FInlay::Wound(AField& F,float Loss)
{
 if(Live(F))Beat.Wound(Loss);
}
void FInlay::BeginReload(AField& F)
{
 FromReload=Live(F)&&Filigree::Tier(Beat.Code,Filigree::Kiln)>0;
}
void FInlay::Reload(AField& F,int Filled)
{
 if(FromReload&&Live(F))Beat.Reload(Filled,F.P->Magazine());
 FromReload=0;
}
void FInlay::Dash(AField& F)
{
 if(!Live(F))return;
 const float Limit=F.P->MaxHP();
 const auto R=Beat.Dash(Limit-F.HP,Limit);
 if(R.Heal<=0)return;
 F.HP=FMath::Min(Limit,F.HP+R.Heal);
 if(R.Guard>0)F.Shield=FMath::Max(F.Shield,FMath::Min(.5f*Limit,F.Shield+R.Guard));
 Cue(F,Filigree::Reef,R.Guard>0?TEXT("Heal + ward"):TEXT("Recovered"),F.GetActorLocation()-FVector(0,0,74));
}
void FInlay::Cast(AField& F,int School)
{
 if(!Live(F)||School<0||School>=FArcCombat::Schools)return;
 auto& M=F.Magic;
 const float Left=Beat.School>=0&&Beat.School<FArcCombat::Schools?M.Cooldown[Beat.School]:0;
 const auto R=Beat.Cast(School,M.MaxMana-M.Mana,Left);
 if(R.Previous<0||R.Previous>=FArcCombat::Schools)return;
 M.Mana=FMath::Min(M.MaxMana,M.Mana+R.Mana);
 if(R.Cool>0)M.Cooldown[R.Previous]=FMath::Max(.25f,M.Cooldown[R.Previous]-R.Cool);
 Cue(F,Filigree::Loom,R.Cool>0?TEXT("Mana + haste"):TEXT("Mana restored"),F.GetActorLocation()-FVector(0,0,68));
}
uint32 FInlay::Ticket(const AField& F)const
{
 return Live(F)?Beat.Ticket():0;
}
void FInlay::Hit(AField& F,FHostile& B,uint32 Stamp,bool Crit)
{
 if(!Live(F)||!IsValid(B.Actor)||B.HP<=0)return;
 const int Mag=F.P->Magazine();
 const auto R=Beat.Contact(Stamp,!B.Boss(),Crit,F.HeroCD,F.Reload>0?0:Mag-F.Ammo,Mag,F.DashCD,F.Reload);
 const FVector Site=FluxWeakspot::Center(B,110);
 if(R.Lock){
  const auto Targets=InlayPlay::Choose(F,Site,450,B.Actor,R.Lock,true);
  for(const auto& Victim:Targets){
   const int I=InlayPlay::Resolve(F,Victim.Get());
   if(I<0)continue;
   auto& Target=F.Bots[I];
   Target.Stun=FMath::Max(Target.Stun,Filigree::Stagger);Target.Wind=Target.Dash=0;
   if(&Target!=&B)F.Flare(FluxWeakspot::Center(Target,100),Tint(Filigree::Quay),42,.24f,2,1.8f);
#if !UE_BUILD_SHIPPING
   ++Trace.Locked;
#endif
  }
  Cue(F,Filigree::Quay,FString::Printf(TEXT("Staggered %d"),Targets.Num()),Site);
 }
 if(R.Cinders){
  Embers.Direct=B.Actor;Embers.Center=Site;Embers.MaxHits=R.Cinders;Embers.Id=Beat.Gun;
  Embers.Strength=Filigree::Ember(F.P->Level);Embers.Left=2;Embers.Next=.22f;
  Cue(F,Filigree::Kiln,R.Cinders>1?TEXT("Fire field"):TEXT("Ignited"),Site);
 }
 if(R.Power>0){
  F.HeroCD=FMath::Max(0.f,F.HeroCD-R.Power);
  Hush=R.Hush;
  Cue(F,Filigree::Choir,FString::Printf(TEXT("Power -%.1fs"),R.Power),Site);
 }
 if(R.Ammo>0||R.ReturnDash||R.ReloadCut>0){
  if(R.ReloadCut>0)F.Reload=FMath::Max(.05f,F.Reload-R.ReloadCut);
  if(R.Ammo>0){F.Ammo=FMath::Min(Mag,F.Ammo+R.Ammo);F.Mags.Add(Beat.Gun,F.Ammo);}
  if(R.ReturnDash)F.DashCD=0;
#if !UE_BUILD_SHIPPING
  Trace.Rounds+=R.Ammo;
#endif
  FString Note=R.ReloadCut>0?FString::Printf(TEXT("Reload -%.2fs"),R.ReloadCut):
    R.Ammo?FString::Printf(TEXT("Ammo +%d"),R.Ammo):FString();
  if(R.ReturnDash)Note+=Note.IsEmpty()?TEXT("Dash ready"):TEXT(" + dash");
  Cue(F,Filigree::Gale,Note,Site);
 }
}
void FInlay::Burn(AField& F)
{
 --Embers.Left;Embers.Next+=.52f;
 const FCinderField Fire=Embers;
 FVector Site=Fire.Center;
 if(Fire.MaxHits==1){
  const int I=InlayPlay::Resolve(F,Fire.Direct.Get());
  if(I<0)return;
  Site=FluxWeakspot::Center(F.Bots[I],110); // The pair sticks to the original foe.
 }
 const auto Targets=InlayPlay::Choose(F,Site,420,Fire.Direct.Get(),Fire.MaxHits,false);
#if !UE_BUILD_SHIPPING
 ++Trace.Pulses;
#endif
 F.Flare(Site,Tint(Filigree::Kiln)*.58f,Fire.MaxHits>1?186:62,.29f,2,2.25f);
 for(const auto& A:Targets){
  if(F.Dead||F.Clear||F.Wait>0)break;
  const int I=InlayPlay::Resolve(F,A.Get());
  if(I==INDEX_NONE)continue;
#if !UE_BUILD_SHIPPING
  ++Trace.Hits;Trace.Heat+=Fire.Strength;
#endif
  F.Damage(I,Fire.Strength,false,Fire.Id);
 }
}
void FInlay::Quiet(AField& F)
{
 // Outside the projectile simulation. Only ordinary hostile bolts belong
 // to this array. Boss zones, mines, beams and level hazards are unaffected.
 const int Budget=Hush;Hush=0;
 const FVector Player=F.GetActorLocation();
 int N=0;
 while(N<Budget){
  int Index=INDEX_NONE;
  double Best=575.*575.;
  for(int I=0;I<F.Bolts.Num();++I){
   const auto& Shot=F.Bolts[I];
   const double D=FVector::DistSquared(Player,Shot.Pos);
   if(Shot.Life>0&&D<=Best&&InlayPlay::Clear(F,Player,Shot.Pos)){Best=D;Index=I;}
  }
  if(Index==INDEX_NONE)break;
  const auto& Bolt=F.Bolts[Index];
  F.Flare(Bolt.Pos,Tint(Filigree::Choir),45,.28f,2,1.86f);
  F.Recycle(Bolt.Orb);F.Bolts.RemoveAtSwap(Index);++N;
 }
 if(N){
  auto& Line=Follow.IsEmpty()?Feedback:Follow;
  Line=FString::Printf(TEXT("Choir   Cleared %d bolts"),N);
 }
#if !UE_BUILD_SHIPPING
 Trace.Hushed+=N;
#endif
}
