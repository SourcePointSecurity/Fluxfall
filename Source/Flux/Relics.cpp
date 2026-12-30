#include "Relics.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"

int32 UFluxSave::RelicCopies(int32 Id)const
{
 if(!FluxRelic::Valid(Id))return 0;
 const int Earned=RelicStock.IsValidIndex(Id)?FluxRelic::Clean(RelicStock[Id]):0;
 return FluxRelic::Clean(Earned+FluxRelic::Floor(Id,BossKills));
}

int32 UFluxSave::RelicRank(int32 Id)const{return FluxRelic::Rank(RelicCopies(Id));}

FluxRelic::FLaw UFluxSave::RelicLaw()const
{
 // Legacy and synthetic loan profiles can carry a valid core ID before
 // their unlock ledger exists. Real equip routes always check ownership.
 return FluxRelic::Rule(Relic,FMath::Max(1,RelicRank(Relic)));
}

int32 UFluxSave::TideMarks(int32 Id)const
{
 return Tidepool::Clean(Id==FluxRelic::Echo?KrakenMarks:Id==FluxRelic::Blood?HydraMarks:0);
}
bool UFluxSave::TideActive(int32 Id)const
{
 return (TideModes&Tidepool::Bit(Id))&&TideMarks(Id)>0&&RelicRank(Id)>0;
}
bool UFluxSave::ToggleTide(int32 Id)
{
 if(!TideMarks(Id)||!RelicRank(Id))return false;
 TideModes^=Tidepool::Bit(Id);return true;
}

void UFluxSave::RepairRelics()
{
 RelicStock.SetNumZeroed(FluxRelic::Slots);
 RelicStock[0]=0;
 for(int I=1;I<=FluxRelic::Count;++I)
  RelicStock[I]=FMath::Clamp(RelicStock[I],0,FluxRelic::Copies-FluxRelic::Floor(I,BossKills));
 if(RelicVersion==0){
  // The original save has no drop ledger. A catch-up is a floor, not
  // additional loot, even when a profile has a damaged version marker.
  const int Extra=FluxRelic::Catchup(BossKills);
  for(int I=1;I<=Extra;++I){
   auto& Item=RelicStock[FluxRelic::LastLegacy+I];
   Item=FMath::Max(1,Item);
  }
  if(FluxRelic::Floor(Relic,BossKills))RelicChosen=true;
 }
 RelicVersion=1;
 KrakenMarks=RelicRank(FluxRelic::Echo)?TideMarks(FluxRelic::Echo):0;
 HydraMarks=RelicRank(FluxRelic::Blood)?TideMarks(FluxRelic::Blood):0;
 if(TideModes<0||TideModes>3)TideModes=0;
 TideModes&=(KrakenMarks?1:0)|(HydraMarks?2:0);
 if(!RelicRank(Relic))Relic=0;
 if(!Cultivar::Compatible(Relic,Scion,RelicRank(Scion)))Scion=0;
 if(!FluxRelic::Valid(RelicFocus)||RelicCopies(RelicFocus)>=FluxRelic::Copies)RelicFocus=0;
 if(RelicMeter<0||RelicMeter>=4)RelicMeter=0;
 if(RelicWave<0||RelicWave>Wave)RelicWave=0;
 if(EliteRewardWave>0&&EliteRewardWave<=Wave)RelicWave=FMath::Max(RelicWave,EliteRewardWave);
}

void UFluxSave::LoanRelics()
{
 RelicVersion=1;RelicStock.Init(0,FluxRelic::Slots);
 KrakenMarks=HydraMarks=Tidepool::Limit;
 for(int Id=1;Id<=FluxRelic::Count;++Id)RelicStock[Id]=FluxRelic::Goal[3]-FluxRelic::Floor(Id,BossKills);
}

bool UFluxSave::FitRelic(int32 Id)
{
 if(Id==Relic||(Id&&!RelicRank(Id)))return false;
 if(!Id||Scion==Id)Scion=0;
 Relic=Id;RelicChosen=true;return true;
}

FluxRelic::FClaim UFluxSave::ClaimRelic(int32 Type,bool Warden,bool Practice,int32 Broken,int32 Interrupts)
{
 if(Practice)return {};
 if(!RelicVersion||RelicStock.Num()!=FluxRelic::Slots)RepairRelics();
 FluxRelic::FBook Book;
 for(int I=1;I<=FluxRelic::Count;++I)Book.Stock[I]=FluxRelic::Clean(RelicStock[I]);
 Book.Wardens=BossKills;Book.Focus=RelicFocus;Book.PhaseIndex=RelicMeter;Book.Last=RelicWave;
 const auto Result=Book.Pay(Type,Wave,Warden,false,EliteRewardWave);
 if(Result.Accepted()){
  // Share the source drop's wave stamp. Redirects and pity copies grant no marks.
  if(Result.Primary==FluxRelic::Echo)KrakenMarks=Tidepool::Add(KrakenMarks,Result.Primary,Broken,Interrupts);
  if(Result.Primary==FluxRelic::Blood)HydraMarks=Tidepool::Add(HydraMarks,Result.Primary,Broken,Interrupts);
  RelicFocus=Book.Focus;RelicMeter=Book.PhaseIndex;RelicWave=Book.Last;
  for(int I=1;I<=FluxRelic::Count;++I)RelicStock[I]=Book.Stock[I];
 }
 return Result;
}

void FFluxRelics::Reset(AField& F)
{
 const bool Retry=F.Practice&&!F.Proof.Active&&F.Story&&F.P&&F.P->Wave==TrialWave;
 const int Arena=Retry?TrialType:-1,Form=Retry?TrialFace:0;
 *this=FFluxRelics{};
 if(F.P&&!F.Proof.Active)F.P->RepairRelics();
 if(Arena>=0){TrialType=Arena;TrialFace=Form;TrialWave=F.P->Wave;}
}

void FFluxRelics::Reward(AField& F,int Type,int Broken,int Interrupts)
{
 if(F.Practice||F.Proof.Active||!F.P)return;
 auto& P=*F.P;
 const int Before=P.TideMarks(FluxRelic::Core(Type));
 const auto G=P.ClaimRelic(Type,F.HasBoss,false,Broken,Interrupts);
 if(!G.Accepted())return;
 F.SavePending=true;
 const int Id=G.Primary;
 const FString Banner=G.SourceCount?FString::Printf(TEXT("%s   +%d   /   R%d"),Name(Id),G.SourceCount,P.RelicRank(Id)):
  FString::Printf(TEXT("%s   /   MAX"),Name(Id));
 FString Extra;
 Destination.Reset();
 if(G.Redirect){
  Destination=FString::Printf(TEXT("Catch-up     /     %s  +%d"),Name(G.Redirect),G.SecondRedirect==G.Redirect?2:1);
  if(G.SecondRedirect&&G.SecondRedirect!=G.Redirect)Destination+=FString::Printf(TEXT("     /     %s  +1"),Name(G.SecondRedirect));
 }else if(!G.BonusId&&G.SourceCount&&P.RelicRank(Id)<FluxRelic::Cap)
  Extra=FString::Printf(TEXT("   /   %d of %d"),P.RelicCopies(Id),FluxRelic::Goal[P.RelicRank(Id)+1]);
 if(G.BonusId)Extra+=FString::Printf(TEXT("    %s    %s +1"),G.Directed?TEXT("TARGET"):TEXT("BONUS"),Name(G.BonusId));
 else if(!G.Redirect&&G.Overflow)Extra=TEXT("    /    Collection complete");
 Receipt=Banner+Extra;ReceiptUntil=F.Age+4.25f;
 if(Tidepool::Core(Id)&&Before<Tidepool::Limit){
  const int Earned=P.TideMarks(Id)-Before;
  if(Earned>0){
   Destination=FString::Printf(TEXT("%s   +%d mark%s   %d/6    /    Relics   L3 / V    %s"),
    Id==FluxRelic::Echo?TEXT("Riptide"):TEXT("Threefold"),Earned,Earned==1?TEXT(""):TEXT("s"),P.TideMarks(Id),
    !Before?TEXT("Unlocked"):P.TideMarks(Id)==6?TEXT("Mastered"):TEXT("Inspect"));
   FluxSound(F.GetWorld(),280);
   return;
  }
  if(!Before&&Destination.IsEmpty()&&F.IsleRun.Active()&&Id==FluxRelic::Echo)
   Destination=TEXT("Break the Hart's lens during a charge to unlock Riptide.");
  if(!Before&&Destination.IsEmpty())Destination=Id==FluxRelic::Echo?
   TEXT("Next time break a lit coil before winning to unlock Riptide."):
   TEXT("Next time break a lit jaw before winning to unlock Threefold.");
 }
 if(G.Directed)FluxSound(F.GetWorld(),102);
 else if(G.NewBonus||G.RankNow>G.OldRank||G.Redirect)FluxSound(F.GetWorld(),100);
}

namespace RelicField
{
 static bool Live(const AField& F){return F.P&&!F.Proof.Active&&F.HP>0&&!F.Dead&&!F.Clear&&F.Wait<=0;}
 static bool Visible(AField& F,FVector From,FVector To){
  return !F.GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
}

void FFluxRelics::Contact(AField& F,FHostile& Bot,const FFluxOffense& Shot,bool Critical,bool& Used)
{
 if(Used||!RelicField::Live(F)||Bot.HP<=0||Shot.RelicId!=F.P->Relic)return;
 const auto Law=FluxRelic::Rule(Shot.RelicId,Shot.RelicGrade);
 // Never call Damage or mutate the bot array in a trigger callback. Furnace
 // only schedules the existing attributed burn on ordinary enemies.
 if(Tidepool::Core(Law.Id)&&F.P->TideActive(Law.Id)){
  // Never recurse into Damage from inside the bullet, pellet or projectile loops.
  if(Tide.Credit(Law.Id,Shot.RelicSent,F.Age,Shot.RelicSeal==Seal,Used)){
   if(Law.Id==FluxRelic::Echo)WaveOrigin=Bot.At(104);
   else FlushTide(F); // Threefold changes player health and reload only.
  }
  return;
 }
 if(Law.Id==FluxRelic::Furnace&&Bot.Boss())return;
 if(Law.Id==FluxRelic::Storm&&F.P->Scion&&Shot.RelicSeal==Seal){
  Used=true;
  if(++Garden.Contacts>=4){Garden.Contacts=0;Sprout(F,Law.Id);}
  return;
 }
 if(!Strike(Law,F.Age,Shot.RelicSent,Shot.RelicSeal,Critical,Used))return;
 Sprout(F,Law.Id);
 if(Law.Id==FluxRelic::Furnace){
  const float Force=(8+.4f*Shot.Level)*Law.Amount;
  if(Bot.Burn<=0||Bot.HeatDamage<=Force){
   Bot.HeatSource=Shot.Id;Bot.HeatDamage=Force;
   Bot.Burn=Law.Span;
  }
 }else if(Law.Id==FluxRelic::Glass){
  int Longest=0;
  for(int I=1;I<UFluxSave::SchoolCount;++I)if(F.Magic.Cooldown[I]>F.Magic.Cooldown[Longest])Longest=I;
  float& Time=F.Magic.Cooldown[Longest];
  if(Time>0)Time=FMath::Max(0.f,Time-Law.Amount);
 }else if(Law.Id==FluxRelic::Chime&&School>=0&&School<UFluxSave::SchoolCount){
  float& Time=F.Magic.Cooldown[School];
  if(Time>.35f)Time=FMath::Max(.35f,Time*(1-Law.Amount));
  F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+Law.Extra);
  FluxSound(F.GetWorld(),103);
 }
}

void FFluxRelics::OnSpell(AField& F,int Id)
{
 if(!RelicField::Live(F))return;
 const auto Law=F.P->RelicLaw();
 if(Law.Id==FluxRelic::Blood&&Id>=0&&Id<4)PrimeTide(F,Law.Id);
 else if(Law.Id==FluxRelic::Amber)Sow(F,false,Law.Amount);
 else if(Cast(Law,F.Age,Id)&&Law.Id==FluxRelic::Corona)Sprout(F,Law.Id);
}
void FFluxRelics::OnReload(AField& F,int Received)
{
 if(RelicField::Live(F)&&Reload(F.P->RelicLaw(),F.Age,F.P->Equipped,Received,F.P->Magazine()))Sprout(F,FluxRelic::Hammer);
}
void FFluxRelics::OnDash(AField& F)
{
 if(!RelicField::Live(F))return;
 Sprout(F,FluxRelic::Phase);
 if(Orbit(F.P->RelicLaw(),F.Age))Sprout(F,FluxRelic::Wheel);
}
void FFluxRelics::OnKill(AField& F)
{
 if(RelicField::Live(F)){
  if(const float Feed=Garden.Drink(F.Age);Feed>0){
   F.HP=FMath::Min(F.P->MaxHP(),F.HP+.01f*Feed*F.P->MaxHP());
   Growth=TEXT("Blood graft    /    HP restored");ShowGrowth=F.Age+2;
  }
  Sprout(F,FluxRelic::Blood);
 }
 if(!RelicField::Live(F)||F.P->Relic!=FluxRelic::Wing||F.Age<Ready||!F.GetCharacterMovement()->IsFalling())return;
 const auto Law=F.P->RelicLaw();
 Ready=F.Age+Law.Recovery;
 Sprout(F,FluxRelic::Wing);
 F.DashCD=FMath::Max(0.f,F.DashCD-Law.Amount);
 F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+Law.Extra);
}
void FFluxRelics::OnBreak(AField& F)
{
 if(!RelicField::Live(F)||F.P->Relic!=FluxRelic::Shell||F.Age<Ready)return;
 const auto Law=F.P->RelicLaw();
 Ready=F.Age+Law.Recovery;
 Sprout(F,FluxRelic::Shell);
 const FVector At=F.GetActorLocation();
 for(auto& B:F.Bots){
  if(B.Boss()||B.HP<=0||FVector::Dist(At,B.At(105))>Law.Amount*100||!RelicField::Visible(F,At,B.At(105)))continue;
  B.Stun=FMath::Max(B.Stun,Law.Span);
 }
 F.Burst(At,14,true);
}

bool FFluxRelics::ClassicBlood(const AField& F)const
{
 return F.P&&F.P->Relic==FluxRelic::Blood&&!F.P->TideActive(FluxRelic::Blood)&&F.Age>=Tide.NextBlood;
}
void FFluxRelics::PrimeTide(AField& F,int Core)
{
 if(!RelicField::Live(F)||F.Menu||F.P->Relic!=Core||!F.P->TideActive(Core))return;
 if(Tide.Arm(Core,F.P->TideMarks(Core),F.Age)&&Core==FluxRelic::Echo)
  RoutedForce=F.P->RelicLaw().Amount*Tidepool::Ripple;
}
void FFluxRelics::FlushTide(AField& F)
{
 if(!Tide.Pending||F.Menu)return;
 if(!RelicField::Live(F)||!F.P->TideActive(F.P->Relic)){Tide.Cancel();return;}
 const int Core=Tide.Consume(F.P->Relic,F.Age);
 if(!Core)return;
 ShowTide=F.Age+1.15f;
 if(Core==FluxRelic::Echo){
  ++RoutedCount;
  F.Nova(WaveOrigin,RoutedForce,true);
 }else{
  ++BloodCount;
  const auto Law=F.P->RelicLaw();
  F.HP=FMath::Min(F.P->MaxHP(),F.HP+F.P->MaxHP()*Law.Amount);
  Tide.Bank(F.Age,Law.Span);Tide.Apply(F.Age,F.Reload);
  FluxSound(F.GetWorld(),283);
 }
}

void FFluxRelics::Update(AField& F)
{
 FlushTide(F);
 Tend(F);
 if(!RelicField::Live(F)||F.P->Relic!=FluxRelic::Wheel||!Pulse(F.Age))return;
 // Called outside Encounter's projectile iterator, before movement. Never
 // erase zone tells, moving walls, player shots or special boss beams.
 const FVector At=F.GetActorLocation();
 double Distance=F.P->RelicLaw().Amount*100;
 int Target=INDEX_NONE;
 for(int I=0;I<F.Bolts.Num();++I){
  const auto& B=F.Bolts[I];
  const double D=FVector::Dist(At,B.Pos);
  if(B.Life<=0||D>Distance||!RelicField::Visible(F,At,B.Pos))continue;
  Distance=D;Target=I;
 }
 if(Target!=INDEX_NONE){
  const FVector Pos=F.Bolts[Target].Pos;
  F.Recycle(F.Bolts[Target].Orb);F.Bolts.RemoveAtSwap(Target);
  F.Burst(Pos,9,true);
 }
}
