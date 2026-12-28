#include "Cultivar.h"
#include "Field.h"
#include "Relics.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "Components/AudioComponent.h"

bool UFluxSave::ScionFit(int32 Id)
{
 if(Id==Scion||!RelicRank(Relic)||(Id&&!Cultivar::Compatible(Relic,Id,RelicRank(Id))))return false;
 Scion=Id;RelicChosen=true;return true;
}

namespace CultivarField
{
 static bool Live(const AField& F){
  return F.P&&!F.Proof.Active&&!F.Menu&&!F.Dead&&!F.Clear&&F.HP>0&&F.Wait<=0;
 }
 static bool Sight(AField& F,FVector A,FVector B){
  if(FVector::DistSquared(A,B)<1.)return true;
  return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
 static void Play(AField& F,int Id,float Gain){
  FluxSoundAtGain(F.GetWorld(),Id,Gain);
 }
 static int Stun(AField& F,const FVector& At,float Radius,float Span){
  int Count=0;
  for(auto& B:F.Bots){
   if(B.Boss()||B.HP<=0||FVector::Dist(At,B.At(105))>Radius||!Sight(F,At,B.At(105)))continue;
   ++Count;B.Stun=FMath::Max(Span,B.Stun);
  }
  return Count;
 }
 static int Sweep(AField& F,FVector At,float Radius){
  int Count=0;
  for(int N=0;N<2;++N){
   double Best=Radius;
   int Target=INDEX_NONE;
   for(int I=0;I<F.Bolts.Num();++I){
    const auto& Shot=F.Bolts[I];
    const double D=FVector::Dist(Shot.Pos,At);
    if(Shot.Life<=0||D>Best||!Sight(F,At,Shot.Pos))continue;
    Best=D;Target=I;
   }
   if(Target==INDEX_NONE)break;
   const auto Point=F.Bolts[Target].Pos;
   F.Recycle(F.Bolts[Target].Orb);F.Bolts.RemoveAtSwap(Target);
   ++Count;F.Burst(Point,6,true);
  }
  return Count;
 }
 static bool Heat(AField& F,FVector At,float Span){
  const float Power=6.f+.28f*F.P->Level;
  FHostile* Target=nullptr;
  double Best=900;
  for(auto& B:F.Bots){
   if(B.Boss()||B.HP<=0||(B.Burn>0&&B.HeatDamage>=Power))continue;
   const double D=FVector::Dist(B.At(105),At);
   if(D>Best||!Sight(F,At,B.At(105)))continue;
   Best=D;Target=&B;
  }
  if(!Target)return false;
  Target->Burn=Span;Target->HeatDamage=Power;Target->HeatSource=INDEX_NONE;
  F.Burst(Target->At(105),9,false);return true;
 }
}

void FFluxRelics::Switch()
{
 FluxRelic::FClock::Switch();
 Garden.Change();Growth.Reset();ShowGrowth=0;
 Tide.Cancel();ShowTide=0;RoutedForce=0;
}

void FFluxRelics::Sprout(AField& F,int Trigger)
{
 if(!CultivarField::Live(F)||F.P->Relic!=Trigger||!F.P->Scion)return;
 const auto& P=*F.P;
 const auto Rule=Cultivar::Plan(P.Relic,P.RelicRank(P.Relic),P.Scion,P.RelicRank(P.Scion));
 if(Garden.Queue(Rule,F.Age))SourceGun=P.Equipped;
}

void FFluxRelics::Sow(AField& F,bool Graft,float Power)
{
 if(!CultivarField::Live(F)||Garden.Seed)return;
 if(!Graft){
  if(F.P->Relic!=FluxRelic::Amber||F.Age<Ready)return;
  Ready=F.Age+F.P->RelicLaw().Recovery;
 }
 Garden.Plant(Graft?2:1,Power,F.Age);
 Soil=F.GetActorLocation();NextLeaf=F.Age;
 CultivarField::Play(F,157,.48f);
}

void FFluxRelics::Tend(AField& F)
{
 using namespace FluxRelic;
 using namespace CultivarField;
 if(!Live(F))return;
 const FVector At=F.GetActorLocation();
 const float T=F.Age;
 auto Tell=[&](FString S){Growth=S;ShowGrowth=T+2.25f;};
 auto Mana=[&](float N){F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+N);};
 if(Garden.Seed){
  const FVector Site=F.Nav.OnFloor(Soil)+FVector(0,0,8);
  if(T>=NextLeaf){
   NextLeaf=T+.23f;
   const float Hue=Garden.Seed==1?.36f:.86f;
   F.Flare(Site,FLinearColor(.3f,1.65f,Hue),600,.33f,1,0,true);
   F.Flare(Site+FVector(0,0,5),FLinearColor(2.7f,1.34f,.11f),52,.36f,2,2,true);
  }
  if(T>=Garden.BloomAt){
   const bool Inside=Cultivar::Within(FVector::Dist2D(Soil,At),FMath::Abs(Soil.Z-At.Z),Sight(F,Soil,At));
   const int Seed=Garden.Bloom(T,Inside);
   if(Seed>0){
    const float Gain=Garden.RootAmount;
    if(Seed==1){
     F.Shield=FMath::Max(F.Shield,F.P->MaxHP()*Gain*.01f);
     const int N=Stun(F,Soil,550,F.P->RelicLaw().Span);
     Tell(FString::Printf(TEXT("Bloom    /    shield + %d rooted"),N));
     Sprout(F,Amber);
    }else{
     Mana(Gain);
     F.HP=FMath::Min(F.P->MaxHP(),F.HP+.035f*F.P->MaxHP());
     Tell(TEXT("Harvest    /    HP + mana"));
    }
    F.Burst(Site,16,true);F.Flare(Site,FLinearColor(.22f,2.36f,.7f),140,.47f,1,3.2f,true);
    Play(F,158,.60f);
   }else Tell(TEXT("Seed missed    /    stay within 3 m"));
  }
 }
 // Queue during game callbacks. Apply here at a safe point outside all actor,
 // bolt, ammo and damage iterators. A menu swap invalidates the entire queue.
 const int Leaf=F.P->Scion;
 const auto Work=Garden.Consume(F.P->Relic,Leaf,T);
 if(!Work.Leaf)return;
 const float N=Work.Amount;
 const float Max=F.P->MaxHP();
 bool Paid=true;
 switch(Leaf){
  case Aegis:F.Shield=FMath::Max(F.Shield,Max*.01f*N);break;
  case Storm:Paid=Sweep(F,At,100*N)>0;break;
  case Phase:F.DashCD=Cultivar::Reduce(F.DashCD,N);break;
  case Echo:F.Pulse=Cultivar::Reduce(F.Pulse,N);break;
  case Phoenix:F.HP=FMath::Min(Max,F.HP+(Max-F.HP)*.01f*N);break;
  case Blood:Garden.Feed=N;Garden.HealUntil=T+6;break;
  case Furnace:Paid=Heat(F,At,N);break;
  case Wing:F.Turbo=FMath::Max(F.Turbo,N);break;
  case Hammer:{
   // A partial top-up only. A reload, swapped gun or full mag never grants
   // a reserve, fires OnReload or arms any other proc.
   const int Magazine=F.P->Magazine();
   Paid=F.P->Equipped==SourceGun&&F.Reload<=0&&F.Ammo>0&&F.Ammo<Magazine;
   if(Paid){
    F.Ammo=FMath::Min(Magazine,F.Ammo+FMath::CeilToInt(Magazine*.01f*N));
    F.Mags.Add(SourceGun,F.Ammo);
   }
   break;
  }
  case Glass:{
   int K=0;
   for(int I=1;I<UFluxSave::SchoolCount;++I)if(F.Magic.Cooldown[I]>F.Magic.Cooldown[K])K=I;
   F.Magic.Cooldown[K]=Cultivar::Reduce(F.Magic.Cooldown[K],N);break;
  }
  case Corona:{
   const int A=F.P->SpellSlot(0),B=F.P->SpellSlot(1);
   Mana(N*(F.Magic.Cooldown[A]>0&&F.Magic.Cooldown[B]>0?2.f:1.f));break;
  }
  case Shell:Paid=Stun(F,At,550,N)>0;break;
  case Wheel:
   F.Bind=0;
   F.Evade=FMath::Max(F.Evade,FMath::Min(.6f,FMath::Max(0.f,F.Evade)+N));
   break;
  case Chime:F.HeroCD=Cultivar::Reduce(F.HeroCD,N);break;
  case Amber:Sow(F,true,N);break;
  default:return;
 }
 ++Activations;
 if(Growth.IsEmpty()||T>=ShowGrowth||Work.Root!=Amber)
  Tell(FString(Name(Leaf))+(Paid?TEXT("    /    graft"):TEXT("    /    no target")));
 F.Flare(At-FVector(0,0,81),FLinearColor(.33f,1.14f,.67f),81,.31f,2,3.2f,true);
 Play(F,159,.38f);
}
