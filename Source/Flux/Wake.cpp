#include "Wake.h"
#include "Field.h"
#include "AudioFX.h"
#include "Engine/World.h"

namespace WakeLocal
{
static bool Clear(AField& F,FVector From,FVector To)
{
 return !F.GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static FLinearColor Ink(int Code)
{
 switch(Wakecraft::Family(Code)){
  case 0:return FLinearColor(.93f,.34f,.09f);
  case 1:return FLinearColor(.08f,.65f,1.f);
  default:return FLinearColor(.20f,1.f,.51f);
 }
}
}

bool FWake::Live(const AField& F)const
{
 return (F.Trek.Mode(F)||F.Proof.Exercise.Isolated(F))&&F.Ready&&!F.Menu&&!F.Dead&&!F.Clear&&F.Wait<=0&&F.HP>0&&
  (F.Proof.Exercise.Isolated(F)||F.Summit.Active()||F.Dungeon.Active()||F.Lantern.Active()||F.Estuary.Active()||F.Opera.Active()||F.Passage.Active()||F.Redoubt.Active()||(!F.Trek.Pending&&Driftbound::Signed(*F.P)));
}

void FWake::Cast(AField& F,int Id)
{
 if(!Live(F)||Id<0||Id>=FArcCombat::Schools)return;
 Window.Cast(Wakecraft::Worn(*F.P));
 if(Window.Primed)School=Id;
}

void FWake::Dash(AField& F)
{
 if(!Live(F)||!Window.Dash(Wakecraft::Worn(*F.P)))return;
 Origin=Tip=F.GetActorLocation();
 Left=false;Caught.Reset();Paint=0;
 F.Flare(Origin-FVector(0,0,67),WakeLocal::Ink(Window.Active),123,.27f,1,1.5f,true);
 FluxSoundAtGain(F.GetWorld(),543,.64f);
}

void FWake::Use(AField& F,FVector At)
{
 const int Code=Window.Active;
 if(!Window.Spend())return;
 if(F.Proof.Exercise.Enabled&&F.Proof.Current.Live())++F.Proof.Exercise.Run.WakeUses;
 if(Code==4||Code==3){
  F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+(Code==4?6.f:15.f));
 }else if(Code==5){
  const float Max=F.P->MaxHP();
  F.Shield=FMath::Max(F.Shield,FMath::Min(.20f*Max,F.Shield+.09f*Max));
 }else if(Code==6&&School>=0&&School<FArcCombat::Schools){
  auto& Time=F.Magic.Cooldown[School];
  Time=FMath::Max(0.f,Time-2.5f);
 }
 F.Flare(At,WakeLocal::Ink(Code),104,.18f,2);
 if(!Window.Active)FluxSoundAtGain(F.GetWorld(),544,.65f);
}

// Input is the bolt sweep already clipped by the world and player. Existing
// catches have priority. This consumes a projectile at most once, never a beam.
bool FWake::Stop(AField& F,FVector From,FVector To)
{
 if(Wakecraft::Family(Window.Active)!=1||!Live(F)||!Left||Wakecraft::Worn(*F.P)!=Window.Active)return false;
 FVector A,B;
 FMath::SegmentDistToSegmentSafe(Origin,Tip,From,To,A,B);
 if(FVector::DistSquared(A,B)>103.*103.||!WakeLocal::Clear(F,A,B))return false;
 Use(F,B);
 return true;
}

void FWake::Tick(AField& F,float Dt)
{
 if(!Live(F)||Dt<=0)return;
 Window.Step(Dt,Wakecraft::Worn(*F.P));
 if(!Window.Active)return;
 const FVector Here=F.GetActorLocation();
 // Use the real dash displacement so a blocked dash never paints through cover.
 if(Window.Live>Wakecraft::Span-.275f){
  if(FVector::DistSquared(Here,Origin)>1000.*1000.){Window.Cancel();return;}
  if(WakeLocal::Clear(F,Origin,Here))Tip=Here;
  if(FVector::DistSquared(Tip,Origin)>=145.*145.)Left=true;
 }
 if(!Left)return;
 // A rotating partition can move into the path after the player leaves it.
 if(!WakeLocal::Clear(F,Origin,Tip)){Window.Cancel();return;}
 const int Mode=Wakecraft::Family(Window.Active);
 if((Paint-=Dt)<=0){
  Paint=.115f;
  const FVector Low(0,0,64);
  const int Tint=Mode==0?0:1;
  F.TraceLight(Origin-Low,Tip-Low,Tint,2.5f,.13f);
  F.Flare(Origin-Low,WakeLocal::Ink(Window.Active),Mode==2?116:54,.145f,1,1,true);
  if(Mode==1){
   const FVector Top(0,0,78);
   F.TraceLight(Origin+Top,Tip+Top,1,2.f,.13f);
   F.TraceLight(Origin-Low,Origin+Top,1,2.f,.13f);
   F.TraceLight(Tip-Low,Tip+Top,1,2.f,.13f);
  }else if(!Mode)F.Flare(Tip-Low,WakeLocal::Ink(Window.Active),58,.145f,1,1,true);
 }
 if(Mode==2){
  if(Window.Live>Wakecraft::Span-.275f||FVector::DistSquared(Here,Origin)>95.*95.)return;
  if(Window.Active==3&&F.Magic.Mana>=F.Magic.MaxMana)return;
  if(Window.Active==6&&(School<0||School>=FArcCombat::Schools||F.Magic.Cooldown[School]<=0))return;
  if(WakeLocal::Clear(F,Here,Origin))Use(F,Here-FVector(0,0,46));
 }else if(Mode==0){
  for(auto& Bot:F.Bots){
   if(!Bot.Actor||Bot.Boss()||Bot.HP<=0||Bot.Stun>0||Bot.Actor==Caught.Get())continue;
   const FVector Point=Bot.At(94);
   const FVector Spot=FMath::ClosestPointOnSegment(Point,Origin,Tip);
   if(FVector::DistSquared(Point,Spot)>126.*126.||!WakeLocal::Clear(F,Spot,Point))continue;
   Caught=Bot.Actor;
   Bot.Stun=Window.Active==4?1.85f:1.05f;Bot.Wind=Bot.Dash=0;
   Use(F,Point);
   if(!Window.Active)break;
  }
 }
}
