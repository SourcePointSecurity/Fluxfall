#pragma once
#include "CoreMinimal.h"
#include "SlipstreamPath.h"
#include "LongreachPath.h"

class AField;
class AHUD;
class UCanvas;
class UProceduralMeshComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;

struct FSlipstream
{
    struct FBeacon
    {
        TWeakObjectPtr<UProceduralMeshComponent> Ring;
        TWeakObjectPtr<UMaterialInstanceDynamic> Lamp;
        int Tone=-1;
    };
    Slipstream::FLayout Layout;
    Slipstream::FJourney Journey;
    Slipstream::FArc Arc;
    Longreach::FFlight Wind;
    FBeacon Beacon[Slipstream::MaxRings];
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Thread;
    int32 Target=INDEX_NONE,Hook=INDEX_NONE,PreviousTarget=INDEX_NONE;
    int32 Casts=0,Rewards=0,Exited=0,Cuts=0,Blocks=0,Drops=0;
    float Ease=0,Feedback=0,Scan=0,LastGain=0,Wake=0,Refusal=0,Stall=0;
    double Phase=0,Lane=0;
    FVector Expected=FVector::ZeroVector,Preview=FVector::ZeroVector;
    bool Available=false,Open=false,Flight=false,Bonus=false,Guided=false,LastIntent=false,Scooped=false,UsingPad=false;
    void Deploy(AField& F);
    void Reset(AField& F);
    void Suspend(AField& F);
    void Move(AField& F,float Dt,bool Tap,bool Held,bool Pad,bool Priority,FVector Input);
    void Confirm(AField& F,const FHostile& Enemy,int32 Stamp);
    void Draw(AHUD* HUD,const AField& F,UCanvas* Canvas)const;
    bool IsTethered()const{return Hook!=INDEX_NONE;}
    bool Traveling()const{return Flight||Riding();}
    bool Riding()const{return Wind.Active();}
    bool StartWind(AField& F,float Dt,bool Tap,bool Ground,bool Priority);
    void RideWind(AField& F,float Dt,bool Tap,FVector Input);
    void StopWind(AField& F,bool Brake);
    bool WindDisplay(AHUD* HUD,const AField& F,UCanvas* Canvas)const;
    int32 Shot()const{return Bonus?Journey.Ticket:0;}
    float View(const AField& F)const;
    void Visuals(AField& F);
    void Sever(AField& F,bool Stop);
};
void FluxSlipTrial(AField& F,float Previous);
