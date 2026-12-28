#include "PrismForge.h"
#include "Field.h"
#include "AudioFX.h"
#include "Components/AudioComponent.h"

void UFluxSave::PrismRepair()
{
 PrismMask=PrismMask<0?0:PrismMask&255;
 PrismClaim=FMath::Clamp(PrismClaim,0,Wave);
 // Old veterans can try an initial pairing without re-earning past kills.
 // No pair is ever fitted automatically, even after the catalog grows.
 if(!PrismMask&&Wave>Prism::FirstSector)PrismMask=Prism::Bit(1)|Prism::Bit(5);
 if(!Prism::Valid(PrismTarget)||(PrismMask&Prism::Bit(PrismTarget)))PrismTarget=0;
 PrismMastery.SetNum(Prism::Count);
 for(int I=0;I<Prism::Count;++I){
  auto& M=PrismMastery[I];
  if(!(PrismMask&Prism::Bit(I+1))){M=FPrismMark{};continue;}
  M.Total=FMath::Clamp(M.Total,0,Prism::Cap);
  M.Sector=FMath::Clamp(M.Sector,0,Wave);
  M.Earned=FMath::Clamp(M.Earned,0,FMath::Min(M.Total,Prism::PerSector));
 }
 PrismKits.SetNum(GunCount());
 for(int I=0;I<PrismKits.Num();++I){
  auto& S=PrismKits[I];
  if(!Owned.Contains(I)){S=FPrismPair{};continue;}
  if(!Prism::Available(PrismMask,S.Kit))S.Kit=0;
  if(!Prism::Available(PrismMask,S.A))S.A=-1;
  if(!Prism::Available(PrismMask,S.B))S.B=-1;
 }
}

int32 UFluxSave::PrismKit(int32 Id) const
{
 if(!PrismKits.IsValidIndex(Id))return 0;
 const int K=PrismKits[Id].Kit;
 return Prism::Available(PrismMask,K)?K:0;
}
int32 UFluxSave::PrismPart(int32 Id,int32 Slot) const{return Prism::Part(PrismKit(Id),Slot);}
bool UFluxSave::PrismGold(int32 Part) const{
 return (PrismMask&Prism::Bit(Part))&&PrismMastery.IsValidIndex(Part-1)&&PrismMastery[Part-1].Total>=Prism::Cap;
}
bool UFluxSave::PrismFit(int32 Id,int32 Kit){
 if(!PrismKits.IsValidIndex(Id)||!Owned.Contains(Id)||!Prism::Available(PrismMask,Kit))return false;
 PrismKits[Id].Kit=Kit;return true;
}
int32 UFluxSave::PrismReward(){
 if(PrismClaim>=Wave||EliteRewardWave>=Wave)return 0;
 const int Id=Prism::Draw(PrismMask,PrismTarget,unsigned(CampaignSeed),Wave);
 if(Id){
  PrismMask|=Prism::Bit(Id);PrismClaim=Wave;PrismTarget=0;
 }
 return Id;
}
bool UFluxSave::PrismCredit(int32 Part){
 if(!(PrismMask&Prism::Bit(Part))||!PrismMastery.IsValidIndex(Part-1)||PrismGold(Part))return false;
 auto& M=PrismMastery[Part-1];
 if(M.Sector!=Wave){M.Sector=Wave;M.Earned=0;}
 if(M.Earned>=Prism::PerSector)return false;
 ++M.Earned;++M.Total;return true;
}

namespace PrismRuntime
{
 static float Strafe(const AField& F){
  return FMath::Abs(float(F.GetVelocity()|F.GetControlRotation().Quaternion().GetAxisY()));
 }
 static void Cue(AField& F,int Id,float Volume){
  FluxSoundAtGain(F.GetWorld(),Id,Volume);
 }
}

void FPrismForge::Changed()
{
 // Reopening the forge or swapping weapons cannot prime a free opening shot.
 const float Previous=Motion.LastFire,Snap=Motion.LastSnap;
 ++Session;Motion={};Motion.LastFire=Previous;Motion.LastSnap=Snap;
 Shot={};Target.Reset();PulseUntil=0;LastBonus=0;
}
void FPrismForge::Reset(AField& F)
{
 Active=false;Confirm=-1;Note.Reset();Gun=-1;Motion={};Changed();SoundAfter=0;
 // Let a discovery that coincided with the end of the sector remain legible.
 if(!Receipt.IsEmpty()&&ReceiptUntil>F.Age&&!F.Proof.Active&&!F.Practice)ReceiptUntil=FMath::Min(ReceiptUntil-F.Age,4.f);
 else {Receipt.Reset();ReceiptUntil=0;}
}
void FPrismForge::Reward(AField& F)
{
 if(F.Practice||F.Proof.Active||!F.P)return;
 const int Part=F.P->PrismReward();
 if(!Part)return;
 Receipt=FString::Printf(TEXT("%s found   /   Forge > RB or K"),Prism::Name(Part));
 ReceiptUntil=F.Age+7;F.SavePending=true;
 PrismRuntime::Cue(F,142,.62f);
}
void FPrismForge::Tick(AField& F,float Dt)
{
 Motion.Tick(F.Age,Dt,F.GetVelocity().SizeSquared()<=6400.,F.Aim>=.60f);
}
void FPrismForge::Cast(AField& F)
{
 if(F.P->PrismPart(F.P->Equipped,1)==Prism::Loom)Motion.Cast(F.Age);
}
void FPrismForge::Launch(AField& F)
{
 if(F.Lantern.Active())F.Lantern.Channel(F);
 if(F.Estuary.Active())F.Estuary.Channel(F);
 if(F.Opera.Active())F.Opera.Channel(F);
 if(F.Passage.Active())F.Passage.Channel(F);
 if(F.Skiff.VisibleEvent())F.Skiff.Shot(F);
 const int Id=F.P->Equipped;
 Shot=Motion.Release(F.P->PrismKit(Id),Session,F.Age,F.Aim,PrismRuntime::Strafe(F),F.P->IntervalFor(Id));
}
int FPrismForge::Contact(AField& F,FHostile& Bot,int32 Weapon,Prism::FRelease Trigger)
{
 if(!Trigger.Kit||!Bot.Actor||Bot.HP<=0)return 0;
 const bool Current=Session==Trigger.Session&&F.P->Equipped==Weapon&&F.P->PrismKit(Weapon)==Trigger.Kit;
 const int Power=Motion.Hit(Trigger,F.Age,Target.Get()==Bot.Actor,Current);
 if(!Current)return Power;
 Target=Bot.Actor;
 if(Power){
  LastBonus=Power;PulseUntil=F.Age+.48f;
  if(F.Age>=SoundAfter){PrismRuntime::Cue(F,144,.24f);SoundAfter=F.Age+.55f;}
 }
 if(!F.Proof.Active&&!F.Practice&&!F.Dead&&!F.Clear&&F.HP>0){
  for(int Slot=0;Slot<2;++Slot){
   if(Slot?!Power:!Trigger.RailReady)continue;
   const int Id=Prism::Part(Trigger.Kit,Slot);
   if(!F.P->PrismCredit(Id))continue;
   F.SavePending=true;
   if(F.P->PrismGold(Id)){
    Receipt=FString::Printf(TEXT("Gold trim   /   %s"),Prism::Name(Id));ReceiptUntil=F.Age+4;
    PrismRuntime::Cue(F,142,.52f);
   }
  }
 }
 return Power;
}

FString FPrismForge::Status(const AField& F) const
{
 if(F.Age<ReceiptUntil)return Receipt;
 const int K=F.P->PrismKit(F.P->Equipped);
 if(!K)return {};
 const int A=Prism::Part(K,0),B=Prism::Part(K,1);
 const bool Ready=Motion.Ready(A,F.Age,F.Aim,PrismRuntime::Strafe(F));
 const FString Left=A?FString(Prism::Name(A))+(Ready?TEXT(" ON"):TEXT("")):FString();
 FString Right;
 if(B){
  Right=Prism::Name(B);
  if(PulseUntil>F.Age)Right+=TEXT(" HIT");
  else if(B==Prism::Lockstep)Right+=FString::Printf(TEXT(" %d/3"),Motion.Streak);
  else if(B==Prism::Tandem&&F.Age-Motion.LastContact<=1.85f)Right+=TEXT(" SWAP");
  else if(B==Prism::Loom)Right+=FString::Printf(TEXT(" %d/3"),Motion.Charges);
  else if(B==Prism::Pendulum&&F.Age-Motion.LastFire>=Prism::Next(F.P->IntervalFor(F.P->Equipped)))Right+=TEXT(" ON");
 }
 return A&&B?Left+TEXT("  /  ")+Right:Left+Right;
}
