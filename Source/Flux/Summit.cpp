#include "Summit.h"
#include "Field.h"
#include "SummitPlan.h"
#include "AudioFX.h"
#include "GameFramework/CharacterMovementComponent.h"

// These accessors also work before Bind on a resumed sector. They never depend
// on which enemy happened to be spawned or on an old arena's transient state.
int32 FSummit::Zone(const AField& F)
{
 return F.Trek.Mode(F)&&SummitRules::Active(*F.P)?F.P->PeakZone:INDEX_NONE;
}

int32 FSummit::Threat(const AField& F)
{
 return Zone(F)>=0?F.P->PeakRisk:0;
}

void FSummit::Bind(AField& F)
{
 Pair.Close();
 *this=FSummit{};
 if(!F.Trek.Mode(F))return;
 SummitRules::Repair(*F.P);
 TandemRun::Repair(*F.P);
 Order=SummitRules::Read(*F.P);
 if(!Active())return;
 F.Trek.Pending=false;F.Trek.Room=0;
 F.HasBoss=true;F.NextBoss=F.P->Wave;F.BossPending=false;
 F.BossType=33+Order.Zone;
 Pair.Bind(F);
}

void FSummit::Start(AField& F)
{
 if(Pair.Active())Pair.Start(F);
 if(Active())for(int I=0;I<3;++I)SummitPlan::Signal(F.GetWorld(),I,1,0.f);
}

bool FSummit::Live(const AField& F)const
{
 return F.Trek.Mode(F)&&F.Ready&&!F.Menu&&!F.Dead&&!F.Clear&&F.HP>0&&F.Wait<=0&&
  (Active()||(!F.Trek.Pending&&Driftbound::Signed(*F.P)));
}

void FSummit::Abandon(AField& F)
{
 if(!Active()||!F.Trek.Mode(F)||!Order.Match(*F.P))return;
 TandemRun::Close(*F.P);
 SummitRules::Close(*F.P);
 F.P->HighcourtTicket=0;
 F.Store();
}

void FSummit::Down(AField& F,int32 Type)
{
 if(Type!=33+Order.Zone||!Active()||!Order.Match(*F.P))return;
 Defeated=true;
 F.Message(TEXT("BOSS DOWN    /    Clear remaining hostiles"),16);
}

void FSummit::Finish(AField& F)
{
 if(!Active()||Paid||!F.Clear||F.Dead||F.HP<=0||!F.Ready||!F.Trek.Mode(F))return;
 if(F.Bots.Num()||F.Left||F.BossPending)return;
 // Inconsistent encounter state returns to a clean gate with no fake win.
 const auto TraceSlip=Confluence::Observe(*F.P,Confluence::Peak);
 if(!Defeated||(Pair.Active()&&!Pair.Run.Won())||!Settle(*F.P,Order,Seals.Count(),Loot,Pair.Active()?Pair.Run.Gold:-1,
     F.Practice||F.Proof.Active?INDEX_NONE:HighcourtDefeat,HighcourtSkill)){
  Abandon(F);
  return;
 }
 Paid=true;
 const auto& P=*F.P;
 F.Trek.Receipt=FString::Printf(TEXT("%s   /   %s   /   +%d gun XP   /   +%d Alloy   /   +%d XP"),
  P.Gun(Order.Weapon).Name,P.RarityName(Order.Weapon),Loot.WeaponXP,Loot.Metal,Loot.OperatorXP);
 F.BossReportTime=F.ToastTime=0;
 if(!Pair.Active())F.Trek.BonusCard.Deposit(F,TraceSlip);
 F.Wait=4.4f;F.Store();F.SavePending=false;
 FluxSound(F.GetWorld(),Pair.Active()?522:453);
}

void FSummit::Tick(AField& F,float Dt)
{
 if(!Active()||!Live(F)||!Order.Match(*F.P))return;
 if(Pair.Active()){Pair.Advance(F,Dt);return;}
 const FVector Location=F.GetActorLocation();
 int Here=-1;
 if(!F.GetCharacterMovement()->IsFalling()){
  for(int I=0;I<3;++I){
   if(Seals.Lit(I))continue;
   const FVector At=SummitPlan::Seal(Order.Zone,I);
   if(FVector::DistSquared2D(Location,At)<=210.*210.&&FMath::Abs(Location.Z-At.Z)<160.){
    Here=I;break;
   }
  }
 }
 const int Previous=Seals.Site;
 const bool Complete=Seals.Step(Here,Dt);
 if(Previous>=0&&Here!=Previous)SummitPlan::Signal(F.GetWorld(),Previous,1,0.f);
 if(Here<0)return;
 SummitPlan::Signal(F.GetWorld(),Here,Complete?2:1,Complete?1.f:Seals.Fill());
 if(Complete){
  F.Message(Seals.Mask==7?TEXT("ALL SEALS   /   Win for +1 Polaris step"):
   FString::Printf(TEXT("SEAL   %d / 3    /   Bonus on victory"),Seals.Count()),Seals.Mask==7?452:451);
 }
}

void FSummit::Spell(AField& F)
{
 if(Live(F)&&F.P->PeakCrest==3)Window=F.Age+4.f;
}

void FSummit::Contact(AField& F,float Aim,float Range)
{
 if(!F.P||!F.P->PeakCrest||!Live(F)||F.Age<Next)return;
 const int Z=F.P->PeakCrest-1;
 const int Wins=SummitRules::Wins(*F.P,Z);
 if(!Wins)return;
 if(Z==0){
  if(Aim<.72f||Range<1200)return;
  int Best=0;
  for(int I=1;I<int(UE_ARRAY_COUNT(F.Magic.Cooldown));++I)
   if(F.Magic.Cooldown[I]>F.Magic.Cooldown[Best])Best=I;
  if(F.Magic.Cooldown[Best]<=0)return;
  F.Magic.Cooldown[Best]=FMath::Max(0.f,F.Magic.Cooldown[Best]-2.f);
 }else if(Z==1){
  const float HP=F.P->MaxHP();
  if(Range>700||F.Shield>=HP*.25f)return;
  F.Shield=FMath::Min(HP*.25f,F.Shield+HP*.08f);
 }else{
  if(F.Age>Window||F.Magic.Mana>=F.Magic.MaxMana)return;
  Window=-1;F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+16.f);
 }
 // A single shared clock, including delayed and multi-pellet contacts.
 Next=F.Age+float(SummitRules::CrestDelay(Wins));
 Notify=F.Age+1.5f;
}
