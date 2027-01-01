#pragma once

#include "Lifeline.h"
#include "LifelineRules.h"
#include "LifelineAssist.h"
#include "LifelineRescue.h"
#include "LifelineTactics.h"
#include "LifelinePressure.h"
#include "LifelineConvoy.h"
#include "Outlands.h"
#include "Arena.h"
#include "BreadcrumbPath.h"

class UProceduralMeshComponent;

namespace LifelineOps
{
bool IndividualOrders();
bool EasedStances();
struct FPersonalOrder:FAssignment
{
    FVector Point=FVector::ZeroVector;
    TWeakObjectPtr<AActor> Target;
};
struct FMember
{
    FPersonalOrder Personal;
    FOutlandsRig Rig;
    FVector Feet=FVector::ZeroVector,Velocity=FVector::ZeroVector,Anchor=FVector::ZeroVector;
    FRotator Facing=FRotator::ZeroRotator;
    TWeakObjectPtr<AActor> Foe;
    FBreadcrumbPath Course;
    int32 Hero=0,Ammo=0,Shots=0,Skills=0,Rescues=0,Kills=0;
    EPosture Posture=EPosture::Standard;
    FCrewStance CoverPose;
    EOperatorSignal Signal=EOperatorSignal::None;
    int32 Healed=INDEX_NONE;
    float Report=0;
    float HP=0,Max=0,Reload=0,Cadence=0,Kick=0,Aim=0,Cast=0,Skill=0;
    float Bleed=0,Help=0,Grace=0,Slow=0,Repath=0,Think=0,Distance=0,Hurt=0;
    float PoseDt=0,Regroup=0;
#if !UE_BUILD_SHIPPING
    int32 Poses=0,Skipped=0;
    float OriginalDuck=0;
    double RigMS=0;
#endif
    bool Supporting=false,Patched=false;
    void Reconsider()
    {
        Course.Reset();Repath=0;Think=0;Foe.Reset();
    }
    void ReleaseOrder()
    {
        Personal=FPersonalOrder{};
        Reconsider();
    }
    bool Up()const{return HP>0;}
    bool Down()const{return HP<=0&&Bleed>0;}
    FVector Eye()const{return Feet+FVector(0,0,Up()?135.:70.);}
};
struct FThreat
{
    TWeakObjectPtr<AActor> Shooter;
    int32 Who=INDEX_NONE;
    FVector Aim=FVector::ZeroVector;
};
struct FBeacon
{
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UProceduralMeshComponent> Halo,Hub,Deck,FloorMark;
    void Build(AField& F,FVector At,int32 Index,EJob Kind);
    void Pose(float Age,bool Visible,bool Main,bool Landing,float Lift);
    void Reset();
    void Tow(float Age,FVector At,float Yaw,float Speed,bool Halted,bool Low);
};
struct FTender
{
    RescueRoute::FTrip Leg;
    FBeacon Skiff,Stop[2];
    FVector Camps[RescueRoute::MaxStops][2]={};
    FVector Feet=FVector::ZeroVector,Reference=FVector::ZeroVector;
    TWeakObjectPtr<AActor> Patrol,Blocker;
    float Yaw=0,Speed=0,Work=0,Slow=0,Beam=0,Check=0,Travelled=0;
    int32 Recoveries=0;
    bool Returning=false,Paused=false,Arrived=false;
    FVector Berth=FVector::ZeroVector;
    float BerthDelay=0;
    bool Sliding=false,LowProfile=false;
    FVector Spot(int32 Alt)const{return Camps[FMath::Clamp(Leg.Done,0,RescueRoute::MaxStops-1)][Alt];}
    FVector Goal()const{return Spot(Leg.Supply?1:0);}
    RescueRoute::EWork Kind(uint32 Salt)const{return RescueRoute::Work(Salt,Leg.Done,Leg.Supply);}
    void Plan(AField& F,FRun& R,const TArray<FVector>& Places);
    void Begin(AField& F,FRun& R);
    void Order(AField& F,FRun& R);
    void Advance(AField& F,FRun& R,float Dt);
    void Trail(AField& F,FRun& R,float Dt);
    void Release();
    FVector Target(const AField& F,const FRun& R)const;
    FString Task(const FRun& R)const;
    FString Hint(const FRun& R)const;
    void Position();
};
// Dynamic references are always weak actor keys. Bot indices can change
// from an unrelated chain kill in the same volley.
struct FLineGuard
{
    TWeakObjectPtr<AActor> Source;
    bool Connected=false;
    float Flash=0;
};
struct FRaider
{
    TWeakObjectPtr<AActor> Source;
    FVector From=FVector::ZeroVector,To=FVector::ZeroVector;
    float Windup=0,Flight=0,Glow=0;
};
struct FPatrolState
{
    FLineGuard Linkers[2];
    FRaider Raiders[2];
    int32 Grade=0,Bursts=0,Pairs=0,Boarders=0,Repelled=0,Reached=0,Spawned=0,Cuts=0;
    float Clock=0,NextRush=0,Guide=0,Prevented=0;
    bool Reinforced=false;
    int32 Active()const
    {
        int32 Count=0;
        for(const auto& G:Linkers)if(G.Source.IsValid()&&G.Connected)++Count;
        return Count;
    }
    bool Feeds(const AActor* Actor)const
    {
        if(!Actor)return false;
        for(const auto& G:Linkers)if(G.Source.Get()==Actor&&G.Connected)return true;
        return false;
    }
    bool Rushing(const AActor* Actor)const
    {
        return Actor&&(Raiders[0].Source.Get()==Actor||Raiders[1].Source.Get()==Actor);
    }
};
struct FSpotterVolley
{
    TWeakObjectPtr<AActor> Target;
    FVector Origin=FVector::ZeroVector;
    float Glow=0;
    bool Following=false;
};
struct FRun
{
    FSpotterVolley Volley;
    FTender Tender;
    FPatrolState Patrol;
    FPlan Route;
    FManifest Manifest;
    FPay Reward;
    FRandomStream Random;
    int32 Dispatch=0,Issued=0,Preview=0;
    FMember Team[Wing];
    FBeacon Gear[Stations];
    TArray<FThreat> Threats;
    FVector Site[Stations]={};
    TWeakObjectPtr<AActor> Ward,Quarry,Mark,Intruder;
    FVector Post=FVector::ZeroVector,Strike=FVector::ZeroVector;
    FVector Approach=FVector::ForwardVector;
    FRescuePlan Rescue;
    FLancePrompt LanceTip;
    EOrder Order=EOrder::Rally;
    ECall Selection=ECall::Mark;
    int32 Recipient=INDEX_NONE;
    FVector2D Stick=FVector2D::ZeroVector;
    int32 Wave=0,Rank=0,Life=0,StartKills=0,Sent=0,AlliedFire=0,Assists=0,Saves=0,Hits=0;
    int32 StartingClassXP=0,ClassDelta=0,SkillBalance=0,EchoBalance=0;
    int32 Pulse=0,Guard=-1,Support=0,Spared=0,Assault=0;
    float Charge=0,BonusTime=0,OrderTime=0,MarkTime=0,NextPair=0,Recovery=0,Reviving=0;
    float Barrage=0,SupportCD=0,StrikeCD=0,ChoiceAge=0,CalloutTime=0,Radio=0;
    bool Carrying=false,Contested=false,Aboard=false,Hunting=false,Optional=false;
    bool Choosing=false,OnPad=false,Armed=false,Engaged=false,Extracting=false,Protecting=false;
#if !UE_BUILD_SHIPPING
    bool Budget=false;
    TWeakObjectPtr<AActor> LanceWitness;
    int32 WitnessPulses=0;
#endif
    FString Callout,Receipt;
    int32 Upright()const;
    int32 Together(const AField& F)const;
    int32 Station()const;
    EJob Job()const{return Route.Jobs[Manifest.JobIndex()];}
    bool CanDetour()const{return !Manifest.Side&&!Tender.Leg.Chosen&&Manifest.Stage!=EStage::First&&Manifest.Running()&&Manifest.Hold<=0;}
    bool Guiding()const{return Tender.Leg.Moving()||(Tender.Leg.Delivered()&&Manifest.Stage==EStage::Lift&&!Tender.Arrived);}
    bool InDetour()const{return Optional&&CanDetour();}
    float Progress()const;
    FVector Target(const AField& F)const;
    FString Task()const;
    FString Hint()const;
    void Say(const FString& What,float For=2.6f){Callout=What;CalloutTime=For;}
    void Build(AField& F);
    void Release();
    void Step(AField& F,float Dt);
    void Settle(AField& F);
    void Notify(AField& F,const FHostile& B);
    void Mission(AField& F,float Dt);
    void Arrival(AField& F,int32 Type,bool Leader=false);
    void Reinforce(AField& F,float Dt);
    void ArmInterception(AField& F,bool Reinforcing);
    void Links(AField& F,float Dt);
    int32 PoweredLinks(const AField& F,const FHostile& Leader)const;
    void StagePair(AField& F,FHostile& B,PatrolRules::EPattern Pattern,int32 Place);
    bool BoardRush(AField& F,FHostile& B,float Dt);
    void RecordDown(const FHostile& B);
    float ReachFor(int32 Role)const;
    void Animate(AField& F);
    bool Input(AField& F,APlayerController& PC,float Dt);
    void Command(AField& F,ECall Call,int32 To=INDEX_NONE);
    EOrder OrderAt(int32 I)const{return I<0||I>=Wing?Order:Team[I].Personal.Follow(Order);}
    const TWeakObjectPtr<AActor>& Priority(int32 I)const
    {
        return Team[I].Personal.Active()?Team[I].Personal.Target:Mark;
    }
    void Recall()
    {
        for(auto& A:Team)if(A.Personal.Active())A.ReleaseOrder();
    }
    bool PairedCalls()const;
    int32 KitPatient(const AField& F)const;
    bool PatchAlly(AField& F);
    bool ScoutReady(const AField& F,int32 Enemy)const;
    bool BreachReady(const AField& F,int32 Enemy,FVector Center)const;
    bool DirectStrike(AField& F,int32 Enemy);
    void FollowStrike(AField& F,float Dt);
    void BreachStrike(AField& F,int32 Enemy);
    void StrikeStep(AField& F,float Dt);
    bool Engage(AField& F,FHostile& B,float Dt);
    void Stagger(AField& F,int32 Index,float Power,FVector From);
    void Flight(AField& F,float Dt);
    bool AtLift()const{return Manifest.Stage==EStage::Lift&&Extracting&&(Aboard||Recovery>0);}
    void PlanAid(AField& F);
    FVector Perimeter(const AField& F,int32 Index)const;
    bool ThreatensPatient(const AField& F,const FHostile& B)const;
    void StepMember(AField& F,int32 Index,float Dt,int32 Patient);
    void Present(AField& F,int32 Index,float Dt,float Duck,bool ShotReady);
    void Aid(AField& F,int32 Medic,int32 Patient,float Dt);
    int32 Select(const AField& F,int32 Index)const;
    void Shoot(AField& F,int32 Index,int32 TargetIndex);
    void Skill(AField& F,int32 Index,int32 TargetIndex);
    void Move(AField& F,int32 Index,float Dt,int32 Patient);
    void Paint(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
    void Chart(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
};
bool OpenSite(const AField& F,FVector Place,double Radius);
bool Clear(const AField& F,FVector From,FVector To);
bool Close(const AField& F,FVector Feet,FVector Site,double Distance);
FVector RadioPoint(const AField& F,int32& Found);
FVector Floor(const AField& F);
int32 Find(const AField& F,const TWeakObjectPtr<AActor>& Actor);
FLinearColor Tint(int32 Role);
const TCHAR* JobName(EJob Job);
const TCHAR* Specialty(int32 Index);
}
