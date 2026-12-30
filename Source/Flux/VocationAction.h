#pragma once
#include "CoreMinimal.h"
#include "VocationTalents.h"
#include "VocationAspects.h"
#include "CallingGlyphs.h"
#include "CallingActors.h"

class AField;
class AFluxHUD;
class UCanvas;
class AActor;
class UFluxSave;
struct FHostile;

// Per-combat state only. Combat callbacks enqueue secondary damage without
// retaining references into the enemy array or mutating it during iteration.
struct FCallingCombat
{
 using EWhen=FluxTalents::EWhen;
 using FGrant=FluxTalents::FGrant;
 using FTarget=TWeakObjectPtr<AActor>;
 struct FWork {
  FTarget Target;
  FVector Origin;
  float Power;
  FGrant Status;
 };
 struct FBrand {
  FTarget Target;
  float Payload=0;
  int Ticks=0;
 };
 struct FAlly {
  FVector Point=FVector::ZeroVector;
  FVector Aim=FVector::ForwardVector;
  float Pulse=0,Pace=0;
  int Hits=0;
 };
 TWeakObjectPtr<UFluxSave> Owner;
 FluxTalents::FTree Tree;
 TArray<FWork,TInlineAllocator<48>> Work;
 TArray<FBrand,TInlineAllocator<8>> Marks;
 FAlly Allies[3];
 CallingActors::FRig Rigs[3];
 FluxAspects::FSequence Sequence;
 CallingGlyphs::FPlate AspectPlate;
 TArray<FTarget,TInlineAllocator<6>> AspectTargets;
 FVector AspectEye=FVector::ZeroVector,AspectAim=FVector::ZeroVector,AspectAxis=FVector::ForwardVector;
 FVector AspectLast=FVector::ZeroVector;
 int Transformations=0,AspectHits=0;
 float NextLoad=0;
 FVector Center=FVector::ZeroVector,Forward=FVector::ForwardVector,Nodes[3]{};
 FTarget Partner,LastTarget;
 FLinearColor Ink=FLinearColor::White;
 int Stage=0,Charge=0,Count=0,Chain=0,Element=0,Previous=-1,BeatIndex=-1;
 float Time=0,Span=0,CD=0,Period=1,Strength=1,Elapsed=0;
 float Beat=0,Glimmer=0,Lock=0,Grace=0,Aegis=0,Bonus=0,Until=0;
 float LastWarn=0,Reprise=0,PowerAtStart=1;
 bool Resolving=false,Ambush=false,Parry=false;
 unsigned Recent=0,Activated=0;
 int Starts=0,Ends=0,Contacts=0,Assaults=0,Procs=0,Eliminations=0,Misses=0,Detonations=0;
 float Delivered=0;
 bool Active()const{return Time>0&&Tree.Id>=0;}
 int Id()const{return Tree.Id;}
 int Drive()const{return FluxAspects::Drive(Id());}
 void BeginAspect(AField& F);
 void AdvanceAspect(AField& F,EWhen Event);
 void TickAspect(AField& F,float Dt);
 void StrikeAspect(AField& F,int Index);
 bool Valid(const AField& F)const;
 void Bind(AField& F);
 void Reset(AField& F);
 void Cancel(AField& F);
 bool Launch(AField& F);
 void Tick(AField& F,float Dt);
 void Flush(AField& F);
 void Signal(AField& F,EWhen What,int School=-1);
 void LabBreak(AField& F,FHostile& B);
 void LabHit(AField& F,float Incoming);
 void Down(AField& F,const FHostile& B);
 void Record(AField& F,const FHostile& B,float Amount);
 float Gun(AField& F,FHostile& B,bool Crit,float Range,bool First);
 float Melee(AField& F,FHostile& B,bool First);
 void Assist(AField& F,FHostile& B);
 float Guard(AField& F,float Power);
 float Pace(const FHostile& B)const;
 bool Hidden()const;
 void Draw(AFluxHUD& H,const AField& F,UCanvas& Canvas)const;
 float Cooldown(const UFluxSave& P)const;
 float Life()const;
 int Find(const FTarget& Actor,const AField& F)const;
 int Look(AField& F,float Reach,float Dot=.24f,FVector Origin=FVector::ZeroVector)const;
 bool Visible(AField& F,FVector From,FVector To,AActor* Target=nullptr)const;
 FVector Place(AField& F,FVector Goal)const;
 int Mark(const FHostile& B);
 int Brand(const FHostile& B)const;
 int Pack(AField& F,FVector From,float Reach,int Max,bool AimFirst=true);
 float Ratio()const{return Span>0?FMath::Clamp(Time/Span,0.f,1.f):0.f;}
 float Power()const{return PowerAtStart*Strength;}
 void Enqueue(const FHostile& B,FVector From,float Factor,const FGrant& Status={});
 int Sweep(AField& F,FVector Source,float Radius,float Factor,const FGrant& Status={},float Dot=-1,int Limit=12);
 void Light(AField& F,FVector Point,float Radius,float Seconds,int Shape=1)const;
 void Link(AField& F,FVector A,FVector B,float Width=1.8f)const;
 void Recover(AField& F,float Life,float Ward=0)const;
 void Mana(AField& F,float Amount)const;
 void Start(AField& F);
 void End(AField& F);
 void Step(AField& F,float Dt);
 void Act(AField& F,EWhen Event,int School);
 void Field(AField& F);
 void Volley(AField& F,int I,bool Salvo);
 void Mine(AField& F,int I);
 void Strike(AField& F,int Weapon,FHostile& B);
 void BeatHit(AField& F);
 void Effect(AField& F,const FGrant& Reward);
 void Supply(AField& F,const FGrant& Reward);
 void ApplyStatus(AField& F,FHostile& B,const FWork& Task);
 void Show(AField& F,float Dt);
};
