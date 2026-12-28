#include "SpellLoom.h"
#include "Field.h"
#include "AudioFX.h"
#include "Engine/World.h"

namespace Weft
{
static bool Clear(AField& F,FVector A,FVector B)
{
 const double Range=FVector::Distance(A,B);
 if(Range<1.)return true;
 if(F.Squad.PanelHit(A,(B-A)/Range,float(Range))>=0)return false;
 return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static FLinearColor Ink(int Code)
{
 switch(SpellLoom::Piece(Code,2)){
 case 0:return FLinearColor(.06f,1.44f,1.12f);
 case 1:return FLinearColor(1.58f,.58f,.12f);
 default:return FLinearColor(.84f,.38f,1.94f);
 }
}
static FVector Beyond(AField& F,FVector Hit,FVector From)
{
 const FVector Dir=(Hit-From).GetSafeNormal2D();
 const FVector Point=Hit+Dir*400.;
 FHitResult Block;
 double Length=400.;
 if(F.GetWorld()->LineTraceSingleByChannel(Block,Hit,Point,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
  Length=FMath::Max(0.,double(Block.Distance)-8.);
 const float Panel=F.Squad.PanelHit(Hit,Dir,400.f);
 if(Panel>=0.f)Length=FMath::Min(Length,FMath::Max(0.,double(Panel)-8.));
 return Hit+Dir*Length;
}
static bool Within(AField& F,FVector A,FVector B,FVector Point,int Code)
{
 // Width in horizontal centimetres and a vertical bound keep stacked
 // districts independent. Both the lane and each short branch need sight.
 const FVector Flat(B.X-A.X,B.Y-A.Y,0);
 const double T=SpellLoom::Along(Flat.X,Flat.Y,Point.X-A.X,Point.Y-A.Y);
 const FVector Center=A+(B-A)*T;
 return SpellLoom::InBand(FVector::DistSquared2D(Center,Point),Point.Z-Center.Z,Code)&&Clear(F,Center,Point);
}
}

bool FSpellLoom::Live(const AField& F)const
{
 return (F.Trek.Mode(F)||F.Proof.Exercise.Isolated(F))&&F.Ready&&!F.Menu&&!F.Clear&&!F.Dead&&F.HP>0&&F.Wait<=0&&
   !F.Trek.Choosing(F)&&Clock.Code&&Clock.Code==SpellLoom::Worn(*F.P);
}

void FSpellLoom::Change(const AField& F)
{
 Clock.Bind((F.Trek.Mode(F)||F.Proof.Exercise.Isolated(F))?SpellLoom::Worn(*F.P):0);
 Target.Reset();Readout.Reset();Notice=Glow=0;Gun=INDEX_NONE;
}
void FSpellLoom::Reset(const AField& F)
{
 Change(F);Clock.Lock=0;
 Triggers=Pulses=Victims=0;Board={};Note.Reset();
}

void FSpellLoom::Arm(AField& F,unsigned Pass,FVector Cast,FVector Point)
{
 if(!Pass||!Live(F)||!Clock.Arm(Pass))return;
 const int Part=SpellLoom::Piece(Clock.Code,0);
 Origin=Part==1?Cast-FVector(0,0,62):Part==2?Weft::Beyond(F,Point,Cast):Point;
 ++Triggers;Glow=0;Notice=0;
 F.Flare(Origin,Weft::Ink(Clock.Code),84,.21f,1,1.05f,true);
 FluxSoundAtGain(F.GetWorld(),574,.36f);
}
void FSpellLoom::Hit(AField& F,FHostile& B,unsigned Stamp,int Id,float Aim,bool& Used)
{
 if(!Stamp||Used||!Live(F)||Id!=F.P->Equipped||B.HP<=0||!IsValid(B.Actor))return;
 const FVector Point=Wildhunt::Body(B);
 const bool Ammo=SpellLoom::Piece(Clock.Code,2)==1;
 const bool Path=Weft::Clear(F,Origin,Point);
 const bool Space=!Ammo||(F.Reload<=0&&F.Ammo<F.P->Magazine());
 const auto Step=Clock.Contact(Stamp,Aim,Path&&Space,Used);
 if(Step==SpellLoom::EReply::Ignored){
  if(Clock.Shot()==Stamp&&(!Path||!Space)){
   Readout=Path?TEXT("LOOM   /   MAG FULL"):TEXT("LOOM   /   BLOCKED");Notice=.64f;
  }
  return;
 }
 Notice=0;
 if(Step==SpellLoom::EReply::First){
  F.Flare(Point,Weft::Ink(Clock.Code),56,.12f,1,.65f,true);
  return;
 }
 // No secondary Damage call in the gun's target loop. Only keep handles
 // and a fixed endpoint, since a direct kill may remove or swap the actor.
 Target=B.Actor;End=Point;Gun=Id;
}

void FSpellLoom::Release(AField& F)
{
 if(!Clock.Take()||!Weft::Clear(F,Origin,End))return;
 ++Pulses;
 const int Code=Clock.Code,Kind=SpellLoom::Piece(Code,2),Full=SpellLoom::Whole(Code);
 const FLinearColor Ink=Weft::Ink(Code);
 if(FVector::DistSquared(Origin,End)>4.)F.TraceLight(Origin,End,Kind==1?3:1,4.5f,.28f);
 F.Flare(End,Ink,106,.24f,1,1.2f,true);
 FluxSoundAtGain(F.GetWorld(),575,.51f);
 const auto Find=[&](AActor* A){return A?F.Bots.IndexOfByPredicate([A](const FHostile& B){return B.Actor==A&&B.HP>0;}):INDEX_NONE;};
 if(Kind==1){
  const int Mag=F.P->Magazine();
  const int Supply=Gun==F.P->Equipped&&F.Reload<=0?FMath::Clamp(Mag-F.Ammo,0,SpellLoom::Rounds(Mag)):0;
  if(Supply>0){F.Ammo+=Supply;F.Mags.Add(Gun,F.Ammo);}
  const int Mana=Full==1?FMath::Clamp(FMath::FloorToInt(F.Magic.MaxMana-F.Magic.Mana),0,6):0;
  F.Magic.Mana+=Mana;
  Readout=FString::Printf(TEXT("+%d AMMO   +%d MANA"),Supply,Mana);
 }else{
  // Keep the nearest two flanks and the gun target, without sorting crowds.
  TWeakObjectPtr<AActor> Chosen[3];
  SpellLoom::FNearest Best;
  for(int Index=0;Index<F.Bots.Num();++Index){
   const auto& B=F.Bots[Index];
   if(B.HP<=0||!IsValid(B.Actor)||(Kind==0&&B.Boss()))continue;
   const FVector P=Wildhunt::Body(B);
   if(!Weft::Within(F,Origin,End,P,Code))continue;
   // A cut seeks a bystander first. If none survive, it can still
   // punish a solitary boss. A stagger prefers the enemy just shot.
   Best.Offer(Index,B.Actor==Target.Get(),Kind==2,FVector::DistSquared(P,End));
  }
  for(int J=0;J<3;++J)if(Best.Id[J]>=0)Chosen[J]=F.Bots[Best.Id[J]].Actor;
  int Local=0;
  const float Power=float(SpellLoom::Cut(F.P->Level));
  const int Limit=Kind==0?3:Full==2?2:1;
  for(int J=0;J<Limit;++J){
   const int K=Find(Chosen[J].Get());if(K==INDEX_NONE)continue;
   auto& B=F.Bots[K];
   const FVector P=Wildhunt::Body(B);
   F.Flare(P,Ink,88,.20f,1,1.05f,true);
   ++Local;
   if(Kind==0){B.Stun=FMath::Max(B.Stun,.65f);B.Wind=B.Dash=0;}
   else F.Damage(K,Power*(J?.5f:1.f),false,Gun);
  }
  Victims+=Local;
  Readout=Kind==0?FString::Printf(TEXT("LOOM   /   STAGGER  %d"),Local):FString::Printf(TEXT("LOOM   /   CUT  %d"),Local);
 }
 Target.Reset();Notice=1.35f;
}
void FSpellLoom::Tick(AField& F,float Dt)
{
 if(!Clock.Code&&Clock.Lock<=0)return;
 if((!F.Trek.Mode(F)&&!F.Proof.Exercise.Isolated(F))||F.Menu||!F.Ready||F.Dead||F.Clear||F.Wait>0||F.HP<=0)return;
 Clock.Tick(Dt);Notice=FMath::Max(0.f,Notice-Dt);
 if(!Live(F))return;
 if(Clock.Queued)Release(F);
 if(Clock.Left<=0)return;
 Glow-=Dt;
 if(Glow>0)return;
 Glow=.16f;
 const double R=19.+5.*FMath::Sin(F.Age*4.);
 const FVector X(R,0,0),Y(0,R,0),Z(0,0,22);
 const int Hue=Clock.Half?3:1;
 F.TraceLight(Origin+X,Origin+Y,Hue,2.8f,.19f);
 F.TraceLight(Origin+Y,Origin-X,Hue,2.8f,.19f);
 F.TraceLight(Origin-X,Origin-Y,Hue,2.8f,.19f);
 F.TraceLight(Origin-Y,Origin+X,Hue,2.8f,.19f);
 F.TraceLight(Origin-Z,Origin+Z,Hue,2.8f,.19f);
}
FString FSpellLoom::Status(const AField& F)const
{
 if(!Live(F))return {};
 if(Notice>0)return Readout;
 if(Clock.Left<=0)return {};
 const int Key=SpellLoom::Piece(Clock.Code,1);
 const TCHAR* Verb=Key==0?TEXT("FIRE FROM HIP"):Key==1?TEXT("AIM + FIRE"):Clock.Half?TEXT("HIT AGAIN"):TEXT("HIT TWICE");
 return FString::Printf(TEXT("LOOM   %s   %ds"),Verb,FMath::CeilToInt(Clock.Left));
}
