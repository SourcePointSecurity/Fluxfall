#include "BossBrands.h"
#include "Field.h"
#include "Wildhunt.h"
#include "AudioFX.h"
#include "Engine/World.h"

int32 FBossBrands::Tier(const UFluxSave& P,int Kind)
{
 if(!HuntBrand::Valid(Kind)||!P.HuntRanks.IsValidIndex(Kind-1))return 0;
 const int R=P.HuntRanks[Kind-1];
 return HuntBrand::Rank(R)?R:0;
}
int32 FBossBrands::Worn(const UFluxSave& P,int Id)
{
 if(!P.HuntFitted.IsValidIndex(Id))return 0;
 const int K=P.HuntFitted[Id];
 return Tier(P,K)?K:0;
}
const TCHAR* FBossBrands::Name(int Kind)
{
 return Kind==1?TEXT("Kilnheart"):Kind==2?TEXT("Stormwake"):TEXT("No brand");
}
FLinearColor FBossBrands::Ink(int Kind)
{
 return Kind==1?FLinearColor(1,.39f,.098f):Kind==2?FLinearColor(.20f,.82f,1):FLinearColor(.69f,.77f,.84f);
}
void FBossBrands::Bind(const AField& F,bool NewRoom)
{
 if(!F.P)return;
 const int32 Id=F.P->Equipped;
 const int Kind=Worn(*F.P,Id),Rank=Tier(*F.P,Kind);
 if(!NewRoom&&Id==Equipped&&Kind==Meter.Kind&&Rank==Meter.Tier)return;
 const uint32 Next=Epoch==MAX_uint32?1:Epoch+1;
 if(NewRoom)*this={};
 Epoch=Next;Equipped=Id;
 Meter.Fit(Kind,Rank);
 Prior=false;Previous.Reset();Emitter.Reset();Pending=0;Flash=Pulse=0;ArcPower=0;
}
bool FBossBrands::Live(const AField& F)const
{
 return Meter.Kind&&F.P&&F.Ready&&!F.Practice&&!F.Proof.Active&&!F.Proof.Leaving&&!F.Story&&
  !F.Showcase&&!F.Menu&&!F.Dead&&!F.Clear&&F.HP>0&&F.Wait<=0&&F.P->Equipped==Equipped;
}

float FBossBrands::Strike(AField& F,FHostile& B,int32 Id,uint32 Token,bool Crit)
{
 if(!Token||Epoch!=Token||!Live(F)||Id!=Equipped||B.HP<=0||!IsValid(B.Actor))return 1;
 const float Age=F.Age;
 const bool Same=Previous.Get()==B.Actor;
 const bool Trigger=Meter.Hit(Age,Same,Prior,Crit);
 if(Trigger){
  ++Activations;Flash=.42f;
  Origin=Wildhunt::Body(B);
  if(Meter.Kind==HuntBrand::Stormwake){
   // Never recurse into the hostile array while the direct shot owns a
   // reference. Queue exactly one discharge and resolve after simulation.
   Pending=Meter.Tier;
   Emitter=B.Actor;
   ArcPower=F.P->DPSFor(Id)*(.01f*HuntBrand::Percent(Pending));
  }else{
   F.Pyro.Fire(F,Origin,60.f,FVector::UpVector,false);
   FluxWorldSound(F.GetWorld(),828,Origin,.38f,2900);
  }
 }
 Previous=B.Actor;Prior=true;
 if(!Meter.Active(Age))return 1;
 if(!Trigger&&Age>=Pulse){
  F.Pyro.Fire(F,Wildhunt::Body(B),29.f,FVector::UpVector,false);Pulse=Age+.2f;
 }else if(Trigger)Pulse=Age+.25f;
 return 1+.01f*HuntBrand::Bonus(Meter.Tier);
}
void FBossBrands::Resolve(AField& F,float Dt)
{
 if(!Meter.Kind)return;
 Meter.Step(F.Age);
 Flash=FMath::Max(0.f,Flash-Dt);
 if(!Pending)return;
 const int Rank=Pending;
 const auto Anchor=Emitter;
 Pending=0;Emitter.Reset();
 if(!Live(F)||Meter.Kind!=HuntBrand::Stormwake||!HuntBrand::Rank(Rank)||ArcPower<=0)return;
 const float Power=ArcPower;
 ArcPower=0;
 struct FPeer{TWeakObjectPtr<AActor> Bot;double Dist;};
 TArray<FPeer,TInlineAllocator<16>> Peers;
 const double MaxRange=HuntBrand::Reach(Rank);
 for(const auto& B:F.Bots){
  if(!IsValid(B.Actor)||B.Actor==Anchor.Get()||B.HP<=0||B.Cloaked)continue;
  const double D=FVector::DistSquared(Origin,Wildhunt::Body(B));
  if(D>36&&D<=MaxRange*MaxRange)Peers.Add({B.Actor,D});
 }
 Peers.StableSort([](const FPeer& A,const FPeer& B){return A.Dist<B.Dist;});
 int Sent=0;
 const int32 Source=Equipped;
 const auto Start=Origin;
 for(const auto& Peer:Peers){
  if(F.HP<=0||F.Dead||F.Clear||Sent>=Rank)break;
  if(!Peer.Bot.IsValid())continue;
  const int Index=F.Bots.IndexOfByPredicate([&](const FHostile& X){return X.Actor==Peer.Bot.Get();});
  if(Index<0||F.Bots[Index].HP<=0||F.Bots[Index].Cloaked)continue;
  const FVector End=Wildhunt::Body(F.Bots[Index]);
  FCollisionQueryParams Line(SCENE_QUERY_STAT(StormwakeContact),false,&F);
  if(Anchor.IsValid())Line.AddIgnoredActor(Anchor.Get());
  Line.AddIgnoredActor(Peer.Bot.Get());
  if(FVector::DistSquared(Start,End)>MaxRange*MaxRange||F.GetWorld()->LineTraceTestByChannel(Start,End,ECC_Visibility,Line))continue;
  F.Pyro.Arc(F,Start,End,1.12f,true);
  F.TraceLight(Start,End,3,1.7f,.14f);
  ++Sent;++Hits;
  F.Damage(Index,Power,false,Source);
 }
 if(Sent){
  FluxWorldSound(F.GetWorld(),836,Start,.31f,2800);
 }else{
  const float Max=F.Magic.MaxMana;
  if(Max>F.Magic.Mana)F.Magic.Mana=FMath::Min(Max,F.Magic.Mana+HuntBrand::Refund(Rank));
  FluxSoundAtGain(F.GetWorld(),842,.48f);
  F.Flare(Start,Ink(2),114,.21f,1);
 }
}
