#pragma once
#include "CoreMinimal.h"
#include "CrewRules.h"
#include "AfterRules.h"

class AField;
class AActor;
struct FHostile;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class AFluxHUD;
class UCanvas;

struct FAfterCombat
{
    struct FFrame
    {
        FVector Floor=FVector::ZeroVector;
        float When=0,Yaw=0,Speed=0,FootYaw=0;
    };
    struct FEvent
    {
        TWeakObjectPtr<AActor> Victim;
        int32 Socket=0,Gun=INDEX_NONE;
        float When=0;
    };
    enum class EState:uint8 {Idle,Replay,Seek,Turn,Return};
    EState State=EState::Idle;
    int32 ReplayHits=0,SawHits=0,Catches=0,FallbackHits=0,Marks=0,Shields=0,Broken=0,Misses=0,Playback=0;
    int32 Level=1,Fired=0,Hits=0,Substitutes=0;
    float Time=0,Leg=0,Spin=0,Turn=0,Effect=0,Stride=0,Heading=0,Tempo=0,LastSample=-1,Twist=0,Probe=0,LockAt=-1;
    bool Parked=false,Rewinding=false;
    Crew::FCast Kit;
    TArray<FFrame> History,Tape;
    TArray<FEvent> Recent,Events;
    TArray<TWeakObjectPtr<AActor>> Visited;
    TArray<FVector> Breadcrumbs;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Parts;
    TWeakObjectPtr<UProceduralMeshComponent> Saw,Dial;
    TWeakObjectPtr<UMaterialInstanceDynamic> Glow;
    TWeakObjectPtr<AActor> Target,Guide;
    FVector At=FVector::ZeroVector,Anchor=FVector::ZeroVector,Aim=FVector::ZeroVector,Emitter=FVector::ZeroVector;
    bool Active()const{return State!=EState::Idle;}
    bool CanPlace(AField& F);
    void Record(AField& F,FHostile& Bot,int32 Slot,int32 Gun);
    void Reset(AField& F);
    void Begin(AField& F);
    void Update(AField& F,float Dt);
    FString Status()const;
    void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
private:
    void SaveFrame(AField& F,bool Force);
    void Unspool(AField& F);
    void Replay(AField& F,float Dt);
    void Pulse(AField& F,const FEvent& Event);
    int Pick(AField& F,FVector Origin,bool First,double Range)const;
    void Impact(AField& F,int Index);
    void Recall(AField& F);
    void Fly(AField& F,float Dt);
    void Shield(AField& F);
    void Finish(AField& F);
    void Assemble(AField& F);
    void Show(AField& F,const FFrame& Frame,float Dt);
    void Paint(AField& F,FVector Previous,float Dt);
};
void FluxEchoTrial(AField& F,float Previous);
