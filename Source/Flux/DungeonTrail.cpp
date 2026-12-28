#include "DungeonTrail.h"
#include "Field.h"
#include "AudioFX.h"
#include "AuroraBook.h"
#include "VaultPlan.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"

namespace AuroraRoom
{
 bool Within(const AField& F,const FVector& At,double Radius)
 {
  const FVector Feet=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
  if(FVector::DistSquared2D(Feet,At)>Radius*Radius||FMath::Abs(Feet.Z-At.Z)>54.)return false;
  if(!F.GetCharacterMovement()->IsMovingOnGround()||F.Slip.Traveling())return false;
  // Floor markers and lids have no collision. Walls must block interaction
  // across the complete segment even if the target is only a step away.
  return !F.GetWorld()->LineTraceTestByChannel(Feet+FVector(0,0,94),At+FVector(0,0,65),
      ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
 FLinearColor Colour(int Zone)
 {
  return Zone==0?FLinearColor(.21f,2.3f,1.42f):Zone==1?FLinearColor(3.1f,.8f,.2f):FLinearColor(.24f,.84f,3.f);
 }
}

bool FDungeonTrail::Valid(const AField& F)const
{
 if(!Active()||!F.Trek.Mode(F)||F.Summit.Active()||F.P->PeakAt||!SummitRules::Junction(*F.P))return false;
 const auto* State=Checkpoint(*F.P,Visit.Zone);
 return State&&Visit.Match(*State,Wins(*F.P,Visit.Zone),F.P->CampaignSeed);
}

bool FDungeonTrail::Live(const AField& F)const
{
 return F.Ready&&!F.Menu&&!F.Dead&&!F.Clear&&F.HP>0&&F.Wait<=0&&Valid(F);
}

void FDungeonTrail::Bind(AField& F)
{
 const int Zone=NextZone;
 *this=FDungeonTrail{};
 if(!F.Trek.Mode(F))return;
 auto& P=*F.P;
 Repair(P);
 if(!F.Ready||!F.Trek.Pending||F.Summit.Active()||!SummitRules::Junction(P))return;
 const auto* State=Checkpoint(P,Zone);
 if(!State)return;
 Visit={Zone,State->Chamber,State->Run,P.CampaignSeed,State->Grade};
 NextZone=Zone;
 F.Trek.Pending=false;F.Trek.Room=0;
 F.HasBoss=Final();
 F.BossType=33+Zone;F.NextBoss=P.Wave;F.BossPending=false;
 F.Dice.Initialize(int32(AuroraRoute::Seed(P.CampaignSeed,Zone,State->Run)^(0x85e75b57u*unsigned(Visit.Room+1))));
}

void FDungeonTrail::Pause(AField& F)
{
 NextZone=-1;
 if(Valid(F))F.Store();
}

void FDungeonTrail::Publish(AField& F)
{
 const auto& State=F.P->DungeonStops[Visit.Zone];
 const bool Cache=(State.Cabinets&(1<<Visit.Room))!=0;
 const bool Ready=AuroraRoute::Ready(State);
 const int Key=State.Keys+4*int(Cache)+8*int(Ready);
 if(Shown!=Key){
  VaultPlan::Set(F.GetWorld(),State.Keys,Cache,Ready,Visit.Linked(State),Visit.Need(State));Shown=Key;
 }
 if(Ready&&!Announced){
  Announced=true;
  if(F.Age>0)F.Message(Final()?TEXT("Exit open   /   Cross to collect your weapon"):TEXT("Exit open   /   Cross to save the next room"),489);
 }
}

void FDungeonTrail::Start(AField& F)
{
 if(!Valid(F))return;
 const auto& State=F.P->DungeonStops[Visit.Zone];
 F.Left=0;
 if(State.Foes!=AuroraRoute::Foes(Visit.Room)){
  // The tagged sentinels are the actual keys. A straggler off the route
  // can never hold the door shut. Never respawn a key already banked.
  for(int I=0;I<(Final()?1:2);++I){
   if(State.Foes&(1<<I))continue;
   Tag=I;++F.Left;
   F.AddBot(AuroraRoute::Target(Visit.Zone,Visit.Room,I));
  }
  Tag=-1;
  F.Left=AuroraRoute::Escorts(Visit.Zone,Visit.Room,Visit.Risk>0);
 }
 F.Spawn=2.8f;
 Surge=9.f;
 Publish(F);
}

void FDungeonTrail::Place(AField& F,FHostile& B)const
{
 if(!Active())return;
 if(Tag>=0){
  B.VaultGuard=Tag;
  if(!Final()){
   if(const auto* Room=VaultPlan::Get(F.GetWorld()))B.Pos=Room->Guard[Tag];
   B.Scale*=1.09f;
   B.Max*=1.60f+.15f*Visit.Zone;
  }else{
   // Preserve campaign scaling, but keep a first-room kit viable.
   B.Max*=.79f+.11f*Visit.Zone;
  }
 }
 if(Visit.Risk)B.Max*=B.Boss()?1.28f:1.22f;
 B.HP=B.Max;
}

void FDungeonTrail::Down(AField& F,const FHostile& B)
{
 if(B.VaultGuard<0||!Live(F))return;
 auto& State=F.P->DungeonStops[Visit.Zone];
 if(!Visit.Defeat(State,B.VaultGuard,B.Type))return;
 if(State.Foes==AuroraRoute::Foes(Visit.Room))F.Left=0;
 F.Message(Final()?TEXT("Guardian down   /   The final gate is yours"):
  FString::Printf(TEXT("Guard cleared   %d / 2"),AuroraRoute::CountBits(State.Foes)),Final()?16:17);
 F.SavePending=true;
}

void FDungeonTrail::Damage(AField& F,float& Amount,bool Crit)const
{
 if(!Live(F)||Visit.Zone!=0||!Crit)return;
 Amount*=1.f+.12f*F.P->DungeonStops[Visit.Zone].Keys;
}

void FDungeonTrail::Die(AField& F)
{
 if(!Valid(F))return;
 auto& Falls=F.P->DungeonStops[Visit.Zone].Falls;
 if(Falls<MAX_int32)++Falls;
}

void FDungeonTrail::Take(AField& F,FVector At)
{
 auto& P=*F.P;
 auto& State=P.DungeonStops[Visit.Zone];
 if(!Visit.Secret(State))return;
 const int Old=P.Alloy;
 P.GrantAlloy(AuroraRoute::Alloy(Visit.Room,Visit.Risk>0));
 P.AwardMastery(80);
 const int Bonus=P.RollLoot(true,VaultTrail::ESource::Dungeon);
 F.Burst(At+FVector(0,0,88),23,true);
 F.Flare(At+FVector(0,0,100),AuroraRoom::Colour(Visit.Zone),113.f,.67f,2,2.f);
 const FString Item=Bonus>=0?FString(P.Gun(Bonus).Name):FString(TEXT("Weapon study"));
 F.Message(FString::Printf(TEXT("Cache  %d / 3    +%d Alloy    %s"),AuroraRoute::CountBits(State.Cabinets),P.Alloy-Old,*Item),488);
 F.SavePending=true;
}

void FDungeonTrail::Shock(AField& F)
{
 // Veteran patterns give an audible wind-up and leave a clear gap.
 const FVector At=F.GetActorLocation()-FVector(0,0,70);
 const FVector Across=F.GetControlRotation().Vector().GetSafeNormal2D().RotateAngleAxis(90.f,FVector::UpVector);
 const float Width=Visit.Zone==1?216.f:165.f;
 for(int J=0;J<3;++J){
  const FVector Offset=Visit.Zone==2?Across.RotateAngleAxis((120*J+30)*1.f,FVector::UpVector)*205.:
   Visit.Zone==1?Across.RotateAngleAxis(90.f,FVector::UpVector)*(430.*(J-1)):Across*(352.*(J-1));
  const FVector Spot=At+Offset;
  if(J!=1&&!F.Nav.Walkable(Spot))continue;
  F.Zone(Spot,Width,12.f,1.65f+(Visit.Zone==1?.24f*J:0.f));
 }
 FluxSound(F.GetWorld(),487);
}

void FDungeonTrail::Cross(AField& F)
{
 if(!Live(F)||Exited)return;
 auto& P=*F.P;
 auto& State=P.DungeonStops[Visit.Zone];
 if(!AuroraRoute::Ready(State))return;
 if(!Final()){
  if(!Visit.Advance(State,Wins(P,Visit.Zone),P.CampaignSeed))return;
  Result=VaultPlan::Name(Visit.Zone,State.Chamber);
  F.Wait=1.55f;
 }else{
  const int Id=AuroraBook::Weapon(Visit.Zone);
  if(!P.GunXP.IsValidIndex(Id))return;
  const int Stage=P.DungeonStage(Visit.Zone),Stock=P.Alloy,Old=P.GunXP[Id];
  const int Marks=AuroraRoute::ClaimMarks(Visit.Risk,State.Cabinets,State.Falls,State.Keys);
  const auto TraceSlip=Confluence::Observe(*F.P,Confluence::Vault);
  const int Prize=Claim(P,Visit);
  if(Prize<0){
   Tell(TEXT("Reward unavailable. Pause and return to the junction."));
   return;
  }
  Paid=true;
  NextZone=-1;Medal=Marks;Metal=P.Alloy-Stock;Mastery=P.GunXP[Id]-Old;
  NewTrait=P.DungeonStage(Visit.Zone)>Stage?P.DungeonStage(Visit.Zone):0;
  Result=FString::Printf(TEXT("%s    /    %s     MK %d"),P.Gun(Prize).Name,P.RarityName(Prize),P.GunLevel(Prize));
  F.Trek.BonusCard.Deposit(F,TraceSlip);
  F.Wait=6.2f;
 }
 Exited=true;
 F.Clear=true;F.Magic.EndPack();F.BossReportTime=F.ToastTime=0;
 F.Store();F.SavePending=false;
 FluxSound(F.GetWorld(),Paid?(NewTrait==2?476:475):489);
}

void FDungeonTrail::Tick(AField& F,float Dt)
{
 if(!Live(F))return;
 const auto* Room=VaultPlan::Get(F.GetWorld());
 if(!Room||Room->Dungeon!=Visit.Zone||Room->Room!=Visit.Room)return;
 auto& State=F.P->DungeonStops[Visit.Zone];
 Warning-=Dt;Glow-=Dt;
 int Near=-1;
 if(State.Keys<AuroraRoute::Slots(Visit.Room)){
  for(int I=0;I<3;++I)if(AuroraRoom::Within(F,Room->Goal[I],210.)){Near=I;break;}
 }
 NextMark=Near;
 const int Need=Visit.Need(State);
 switch(Hold.Tick(Near,Need,Sight&&F.Reload<=0&&F.Swap<=0,Dt)){
  case AuroraRoute::EEvent::Correct:
   if(Visit.Mark(State,Near)){
    Warning=0;
    F.Burst(Room->Goal[Near]+FVector(0,0,74),16,Visit.Zone!=1);
    F.Flare(Room->Goal[Near]+FVector(0,0,8),AuroraRoom::Colour(Visit.Zone),91.f,.65f,2,2.65f,true);
    F.SavePending=true;
    F.Message(FString::Printf(TEXT("Station %d online   /   %s"),Near+1,
      Visit.Zone==0?TEXT("Critical power +12%"):Visit.Zone==1?TEXT("Mana flow +2/s"):TEXT("Shield flow +2%/s")),484+Near);
    Glow=1.1f;
   }
   break;
  case AuroraRoute::EEvent::Invalid:
   Tell(FString::Printf(TEXT("Try station %d next. You keep every correct link."),Need+1));
   FluxSound(F.GetWorld(),487);
   break;
  default:break;
 }
 if(State.Keys>0){
  if(Visit.Zone==1&&F.Magic.Mana<F.Magic.MaxMana)
   F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+2.f*State.Keys*Dt);
  if(Visit.Zone==2){
   const float Max=F.P->MaxHP();
   if(F.Shield<.30f*Max)F.Shield=FMath::Min(.30f*Max,F.Shield+.02f*State.Keys*Max*Dt);
  }
 }
 if(!(State.Cabinets&(1<<Visit.Room))&&AuroraRoom::Within(F,Room->Chest,185.))Take(F,Room->Chest);
 if(Visit.Risk&&State.Foes!=AuroraRoute::Foes(Visit.Room)){
  Surge-=Dt;
  if(Surge<=0){Shock(F);Surge=10.f+float(Visit.Zone);}
 }
 Publish(F);
 if(Exit.Tick(AuroraRoute::Ready(State),AuroraRoom::Within(F,Room->Exit,238.),Dt))Cross(F);
}
