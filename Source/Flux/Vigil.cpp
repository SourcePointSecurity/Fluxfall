#include "Vigil.h"
#include "Field.h"
#include "AudioFX.h"
#include "VigilRecord.h"
#include "SoundingRules.h"
#include "ZenithHarness.h"
#include "Engine/World.h"
#include "AuroraBook.h"

namespace VigilWorld
{
 bool Clear(AField& F,const FHostile& B)
 {
  return !F.GetWorld()->LineTraceTestByChannel(F.GetActorLocation(),B.At(101),ECC_Visibility,
   FCollisionQueryParams(NAME_None,false,&F));
 }
}

void FVigil::Reset(AField& F)
{
 for(auto& B:F.Bots)if(B.Harness)ZenithHarness::Release(B);
 *this=FVigil{};
}

void FVigil::Bind(AField& F)
{
 if(!F.Trek.Mode(F))return;
 auto& P=*F.P;
 auto& V=P.VigilRecord;
 const bool Signed=Driftbound::Signed(P);
 ZenithRun::Repair(V,P.Wave,Signed);
 if(!Signed||F.Summit.Active()||F.Dungeon.Active()||F.Trek.Pending||!ZenithRun::Live(V,P.Wave))return;
 Active=true;
 Step=ZenithRun::Room(P.Wave);
 Role=ZenithRun::Role(P.CampaignSeed,V.Hall,Step);
 Threat=V.Threat;Aid=V.Aid;
 Points=ZenithRun::Score(V);
 Plate.Start(Threat);
}

bool FVigil::Sign(AField& F)
{
 if(!F.Trek.Mode(F)||F.Dungeon.Active()||F.Summit.Active()||!Tier)return false;
 auto& P=*F.P;
 return ZenithRun::Begin(P.VigilRecord,P.Wave,Driftbound::Signed(P),Tier,Booster);
}

bool FVigil::Live(const AField& F)const
{
 return Active&&!Done&&F.Trek.Mode(F)&&F.Ready&&F.HP>0&&!F.Menu&&!F.Dead&&!F.Clear&&F.Wait<=0&&
  Step==ZenithRun::Room(F.P->Wave)&&F.P->VigilRecord.Threat==Threat&&
  ZenithRun::Live(F.P->VigilRecord,F.P->Wave)&&Driftbound::Signed(*F.P);
}

void FVigil::Lead(AField& F)
{
 if(!Active||Role<0||!ZenithRun::Valid(Role)||F.HasBoss)return;
 F.AddBot(ZenithRun::Type(Role));
 if(!F.Bots.Num())return;
 auto& B=F.Bots.Last();
 B.Captain=Role;Captain=true;
 B.HP=B.Max=B.Max*(Threat==2?2.4f:1.8f);
 if(!ZenithHarness::Bind(F,B,Role)){UE_LOG(LogTemp,Error,TEXT("Missing captain harness %d"),Role);}
 F.Spawn=2.4f;
}

void FVigil::Break(AField& F,FHostile& B)
{
 if(!Plate.Strike(true))return;
 Interrupted=true;Pulse=0;
 B.Stun=FMath::Max(B.Stun,1.6f);B.Wind=B.Strike=B.Dash=0;
 B.Attack=FMath::Max(B.Attack,1.3f);
 F.Flare(B.At(143),FLinearColor(.24f,2.15f,1.7f),138,.46f,2,2.f);
 F.Burst(B.At(119),15,true);
 F.Message(TEXT("Guard broken    /    +42% damage for 3.6s"),498);
}

void FVigil::Hit(AField& F,FHostile& B,float& Amount,bool Critical)
{
 if(!Active||B.Captain<0||Amount<=0||B.HP<=0||!Live(F))return;
 const float Distance=float(FVector::Dist(B.Pos,F.GetActorLocation()));
 if(!Plate.Cracked&&ZenithRun::Counter(B.Captain,Critical,Distance,false))Break(F,B);
 Amount*=Plate.Scale(Threat);
}

void FVigil::Spell(AField& F)
{
 if(!Live(F))return;
 if(Aid==2)Window=F.Age+6.f;
 if(!Captain||Role!=2||Plate.Cracked)return;
 for(auto& B:F.Bots)if(B.HP>0&&B.Captain==2){
  const float Distance=float(FVector::Dist(B.Pos,F.GetActorLocation()));
  if(ZenithRun::Counter(2,false,Distance,true)&&VigilWorld::Clear(F,B))Break(F,B);
  break;
 }
}

void FVigil::Down(AField& F,FHostile& B,bool Critical)
{
 if(!Active)return;
 if(B.Captain>=0){
  Captain=false;
  if(B.Harness)ZenithHarness::Release(B);
 }
 if(!Live(F)||F.Age<NextAid)return;
 const float Max=F.P->MaxHP();
 if(Aid==0){
  if(!Critical||F.HP>=Max)return;
  F.HP=FMath::Min(Max,F.HP+.09f*Max);
 }else if(Aid==1){
  if(FVector::DistSquared(B.Pos,F.GetActorLocation())>900.*900.||F.Shield>=.24f*Max)return;
  F.Shield=FMath::Min(.24f*Max,F.Shield+.08f*Max);
 }else{
  if(Window<F.Age||F.Magic.Mana>=F.Magic.MaxMana)return;
  F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+16.f);Window=-1;
 }
 NextAid=F.Age+3.5f;
 FluxSound(F.GetWorld(),500);
}

void FVigil::Tick(AField& F,float Dt)
{
 if(!Live(F)||!Captain)return;
 for(auto& B:F.Bots)if(B.HP>0&&B.Captain==Role){
  if(!Shown){Shown=true;FluxWorldSound(F.GetWorld(),495+Role,B.At(111),.58f,5000.f);}
  const FVector Here=F.GetActorLocation();
  const bool CanPulse=!Plate.Cracked&&B.Stun<=0&&FVector::DistSquared(Here,B.Pos)<3000.*3000.&&VigilWorld::Clear(F,B);
  if(CanPulse&&Plate.Timer<1.15f&&Pulse<=0){
   FluxWorldSound(F.GetWorld(),499,B.At(104),.65f,4100.f);Pulse=1.15f;
  }
  if(Plate.Step(Dt,Threat,CanPulse)){
   // Clear ground tells. Cover pauses the charge and stops new casts.
   const FVector Spot=Here-FVector(0,0,75);
   F.Zone(Spot,Role==0?253.f:189.f,12.f,1.78f);
   if(Threat==2){
    const FVector Side=(B.Pos-Here).GetSafeNormal2D().RotateAngleAxis(Role==0?0.f:Role==1?90.f:45.f,FVector::UpVector);
    for(double Sign:{-1.,1.}){
     const FVector At=Spot+Side*(Sign*425.);
     if(F.Nav.Walkable(At))F.Zone(At,173.f,11.f,2.01f);
    }
   }
   Pulse=0;
  }
  if(B.Harness)ZenithHarness::Pose(B,Dt,FMath::Clamp(Plate.Remain/3.6f,0.f,1.f),Plate.Cracked?1.f:0.f);
  return;
 }
}

void FVigil::Death(AField& F)
{
 if(Active&&F.Trek.Mode(F)&&Step==ZenithRun::Room(F.P->Wave))
  ZenithRun::Fall(F.P->VigilRecord,F.P->Wave);
}

int FVigil::Award(UFluxSave& P,int Prize,bool Countered,int& Gain,int& Metal,int& Spell)
{
 Gain=Metal=Spell=0;
 if(P.JourneyId!=1||!Driftbound::Signed(P)||P.TrekPaid!=P.TrekHall||Driftbound::Step(P.Wave)!=3||
  !P.Owned.Contains(Prize)||!P.GunXP.IsValidIndex(Prize)||!P.Rolls.IsValidIndex(Prize)||Prize>=P.GunCount()||
  (P.TrekLane==Driftbound::Temper&&Prize!=P.TrekGun))return -1;
 const int Score=ZenithRun::Bank(P.VigilRecord,P.Wave,P.TrekSeals==7,Countered,true,true);
 if(Score<0)return -1;
 auto& Part=P.Rolls[Prize];
 const int OldGrade=Part.Quality,First=Part.FirstValue,Second=Part.SecondValue;
 // A dungeon signature still earns its trait and high grades from its own
 // dungeon. No roll, repeat drop or special trait is manufactured here.
 if(AuroraBook::Zone(Prize)<0){
  Part.Quality=FMath::Max(OldGrade,ZenithRun::MinGrade(P.Level,Score));
  const int Limit=Sounding::Cap(Part.Quality,P.Level);
  auto Improve=[&](int N){
   return N>=Limit?N:FMath::Min(Limit,N+ZenithRun::Tier(Score));
  };
  Part.FirstValue=Improve(First);Part.SecondValue=Improve(Second);
 }
 const int Stock=P.Alloy;
 P.GrantAlloy(ZenithRun::Alloy(Score));Metal=P.Alloy-Stock;
 int& XP=P.GunXP[Prize];
 Gain=FMath::Min(MAX_int32-XP,ZenithRun::XP(Score));XP+=Gain;
 Spell=ZenithRun::Study(Score);
 P.AwardSpellXP(P.SpellSlot(0),Spell);
 if(P.SpellSlot(0)!=P.SpellSlot(1))P.AwardSpellXP(P.SpellSlot(1),Spell);
 P.Findings.Push({Prize,P.Wave,VaultTrail::ESource::Keep,false,false,OldGrade,Part.Quality,First,Second,
  Part.FirstValue,Part.SecondValue,Part.Primary,Part.EffectiveSecondary(),Gain,Metal,0});
 return Score;
}

void FVigil::Finish(AField& F,int Prize)
{
 if(!Active||Done||F.HP<=0||F.Dead||!F.Clear||F.Wait<=0||!F.Ready||!F.Trek.Mode(F))return;
 auto& P=*F.P;
 auto& V=P.VigilRecord;
 if(Step!=ZenithRun::Room(P.Wave)||V.Threat!=Threat||!Driftbound::Signed(P))return;
 const bool Paid=Step==3;
 const int Score=Paid?Award(P,Prize,Interrupted,Grant,Coins,Lesson):
  ZenithRun::Bank(V,P.Wave,(P.TrekSeals&(1<<Step))!=0,Interrupted,true,false);
 if(Score<0)return;
 Points=Score;Done=true;
 if(Paid){
  F.Wait=4.4f;
  FluxSound(F.GetWorld(),Points>=940?502:501);
 }
}
