#include "BenchDesk.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Field.h"
#include "AudioFX.h"
#include "Counterpoint.h"
#include "Engine/World.h"

namespace BenchText
{
 const TCHAR* Token(int Id)
 {
  static const TCHAR* Titles[]={TEXT("No charm"),TEXT("Nightwick"),TEXT("Fresnel"),TEXT("Iron Talon"),TEXT("Snake Eyes"),
   TEXT("Redline"),TEXT("Storm Jar"),TEXT("True North"),TEXT("Last Bell")};
  static_assert(UE_ARRAY_COUNT(Titles)==Keepsakes::Count+1);
  return Titles[Keepsakes::Valid(Id)?Id:0];
 }
 FString TokenBonus(int Id,int Tier)
 {
  const int G=FMath::Clamp(Tier,1,BenchRules::Tiers);
  switch(Id){
   case Keepsakes::Nightwick:return FString::Printf(TEXT("First hit heals %d%% of your maximum health."),Keepsakes::Warmth(G));
   case Keepsakes::Fresnel:return FString::Printf(TEXT("Mark for 4 s. Repeat hits deal +%d%% damage."),Keepsakes::Lens(G));
   case Keepsakes::Talon:return FString::Printf(TEXT("+%d%% damage to targets below 35%% health."),Keepsakes::Finish(G));
   case Keepsakes::Dice:return FString::Printf(TEXT("First hit earns %d spring%s. Double on a six."),Keepsakes::Springs(G),G>=3?TEXT("s"):TEXT(""));
   case Keepsakes::Redline:return FString::Printf(TEXT("Cycle the firing action %d%% faster."),Keepsakes::Cadence(G));
   case Keepsakes::StormJar:return FString::Printf(TEXT("Ionize on impact. +%d%% vs electrified foes."),Keepsakes::Arc(G));
   case Keepsakes::North:return FString::Printf(TEXT("+%d%% on precision hits. Crits also grant guard."),Keepsakes::Precision(G));
   case Keepsakes::Bell:return FString::Printf(TEXT("Chill on hit. Stagger a regular foe for %.1f s."),Keepsakes::Toll(G));
   default:return TEXT("Land up to three shots, then reload to trigger a charm.");
  }
 }
 FString TokenNote(const AField& F)
 {
  const auto& Meter=F.BenchFX.Pendant;
  if(!Keepsakes::Valid(Meter.Item)||Meter.Gun!=F.P->Equipped||F.P->Bench.Part(Meter.Gun,BenchRules::Charm)!=Meter.Item)return {};
  if(Meter.Live(Meter.Gun,Meter.Item,F.Age))
   return FString::Printf(TEXT("%s    /    %.1f s"),Token(Meter.Item),Meter.Until-F.Age);
  const int Need=Keepsakes::Threshold(F.P->Magazine());
  if(Meter.Hits>=Need)return FString::Printf(TEXT("%s    /    RELOAD"),Token(Meter.Item));
  return FString::Printf(TEXT("%s    /    %d of %d hits"),Token(Meter.Item),Meter.Hits,Need);
 }
}

void FBenchFX::Stamp(AField& F,FFluxOffense& Shot)
{
 if(Shot.BenchMask&BenchTiming::Motion){
  const auto* Movement=F.GetCharacterMovement();
  Shot.BenchMask=Timing.Release(Shot.BenchMask,F.Age,F.Aim,F.Evade>0,Movement&&Movement->IsFalling());
 }
 const int V=F.P->Bench.Part(Shot.Id,BenchRules::Charm);
 if(!Keepsakes::Valid(V))return;
 Shot.CharmId=V;
 Pendant.Bind(Shot.Id,V);
 if(!Pendant.Live(Shot.Id,V,F.Age))return;
 Shot.SurgeTier=Pendant.Grade;Shot.SurgeIndex=Pendant.Releases;
 // Store conditional perks on the release, even for delayed missiles.
 if(V==Keepsakes::StormJar)Shot.BenchMask|=1u<<BenchRules::Spark;
 if(V==Keepsakes::North)Shot.BenchMask|=1u<<BenchRules::Guard;
 if(V==Keepsakes::Bell)Shot.BenchMask|=1u<<BenchRules::Frost;
}
void FBenchFX::Reload(AField& F,int Missing)
{
 if(!F.P||F.Dead||F.Clear||F.HP<=0||F.Menu||!F.Ready)return;
 const int G=F.P->Equipped;
 if(Missing>0&&Timing.Reload(F.P->Bench.Stats(G).Effects,F.Age,F.P->Magazine(),Missing))
  F.Shield=FMath::Max(F.Shield,.04f*F.P->MaxHP());
 const int Id=F.P->Bench.Part(G,BenchRules::Charm);
 if(!Keepsakes::Valid(Id))return;
 if(Pendant.Release(G,Id,F.P->Bench.Tier(BenchRules::Charm,Id),F.P->Magazine(),Missing,F.Age)){
  FluxSoundAtGain(F.GetWorld(),1188+Id,.43f);
 }
}
float FBenchFX::Rate(const AField& F) const
{
 if(Pendant.Item!=Keepsakes::Redline||!F.P||
   !Pendant.Live(F.P->Equipped,F.P->Bench.Part(F.P->Equipped,BenchRules::Charm),F.Age))return 1.f;
 return 1.f+.01f*Keepsakes::Cadence(Pendant.Grade);
}
float FBenchFX::TokenHit(AField& F,FHostile& B,const FFluxOffense& Shot,bool Crit,bool Held,bool First)
{
 const int Item=Shot.CharmId,G=Shot.SurgeTier;
 const bool Same=Held&&F.P->Equipped==Shot.Id&&F.P->Bench.Part(Shot.Id,BenchRules::Charm)==Item&&
   Shot.Id==Pendant.Gun&&Item==Pendant.Item;
 if(First&&Same&&!G)Pendant.Land(Shot.Id,Item,Shot.Mag,F.Age);
 if(G<=0||G>BenchRules::Tiers)return 1.f;
 float Mult=1.f;
 if(Item==Keepsakes::Fresnel){
  if(B.FresnelUntil>F.Age)Mult+=.01f*Keepsakes::Lens(G);
  B.FresnelUntil=F.Age+4;
  if(First)F.Flare(B.At(115),FLinearColor(.3f,2.4f,2.6f),43,.15f,1);
 }
 if(Item==Keepsakes::Talon&&B.HP<.35f*B.Max)Mult+=.01f*Keepsakes::Finish(G);
 if(Item==Keepsakes::North&&Crit)Mult+=.01f*Keepsakes::Precision(G);
 if(Item==Keepsakes::StormJar&&B.ArcUntil>F.Age)Mult+=.01f*Keepsakes::Arc(G);
 if(!First||!Same||Pendant.Used||Shot.SurgeIndex!=Pendant.Releases)return Mult;
 // All pellets and penetrations share the one-shot allowance. A gun that is
 // stowed before its missile arrives can still inflict its original debuff,
 // but cannot pay out to another weapon or another reload.
 Pendant.Used=true;
 if(Item==Keepsakes::Nightwick){
  F.HP=FMath::Min(F.P->MaxHP(),F.HP+.01f*Keepsakes::Warmth(G)*F.P->MaxHP());
  F.Flare(B.At(109),FLinearColor(1.f,2.7f,.8f),45,.22f,1);
 }
 if(Item==Keepsakes::Dice&&!F.Proof.Active&&!F.Practice&&!F.P->Bench.Loan){
  const unsigned Roll=BenchRules::Noise(F.Seed,F.P->Kills,Pendant.Releases);
  const int Award=Keepsakes::Springs(G)*(Roll%6==0?2:1);
  auto& Bank=F.P->Bench;
  Bank.Spares=FMath::Min(BenchRules::MaxParts,Bank.Spares+Award);F.SavePending=true;
  F.Flare(B.At(130),FLinearColor(3.f,1.7f,.24f),49,.23f,2);
 }
 if(Item==Keepsakes::Bell&&!B.Boss()&&!B.Pursuit.Kind&&!F.Proof.Active)B.Stun=FMath::Max(B.Stun,Keepsakes::Toll(G));
 if(Item==Keepsakes::StormJar||Item==Keepsakes::Bell)Counterpoint::Impact(F,B.At(107),Item==Keepsakes::Bell?2:0,6);
 return Mult;
}

