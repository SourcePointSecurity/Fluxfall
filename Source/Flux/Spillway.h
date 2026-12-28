#pragma once
#include "SpillwayPlan.h"
class AField;
class AFluxHUD;
class AActor;
class UCanvas;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

namespace SpillwayLoot
{
    // Confirmed third crossing in a legal signed sector only. The reward owner
    // stamps P.SpillwayWave and saves the grant atomically. Clean is 2 or 3.
    void Claim(AField& F,int32 Clean,FVector At);
}

struct FSpillway
{
    Sliprace::FRun Run;
    Sliprace::FTrack Track;
    TWeakObjectPtr<AActor> Owner;
    void Reset();
    void Tick(AField& F,float Dt);
    void Dash(){Run.Dash();}
    bool Active()const{return Run.Running();}
    bool Panel()const;
    void Draw(AFluxHUD& H,const AField& F,UCanvas& C)const;
    void Map(AFluxHUD& H,const AField& F,UCanvas& C,float X,float Y,float Scale,float U)const;
    FVector Wheel(const AField& F)const;
    int32 Cleared=0,Cracks=0,Starts=0,Claims=0,Locks=0;
private:
    int32 Room=0,Cursor=0;
    double Turn=0,NearTime=0,Whirr=0,Show=0;
    bool Paused=false,OnGrate=false,Looking=false,Visible=false;
    TArray<FVector> Reserve;
    TWeakObjectPtr<UProceduralMeshComponent> Part[10];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamp[10];
    int32 Tints[10]{};
    bool Seek(AField& F);
    bool Bind(AField& F);
    void Pose(AField& F,float Dt);
    void Erase();
};

void FluxSpillwayTrial(AField& F,float Previous);
