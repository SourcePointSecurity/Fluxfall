#pragma once
#include "KilnMechanics.h"
#include "Progress.h"

class AActor;
class AField;
class AFluxHUD;
class UCanvas;
class UStaticMeshComponent;

struct FKiln : KilnFire::FStroke
{
    struct FCharge
    {
        FVector At=FVector::ZeroVector,Heading=FVector::ZeroVector,Socket=FVector::ZeroVector;
        FVector Offset=FVector::ZeroVector;
        FFluxOffense Shot;
        TWeakObjectPtr<AActor> Anchor;
        TWeakObjectPtr<UStaticMeshComponent> Core,Collar;
        int32 Id=INDEX_NONE,Ammo=0,Bone=INDEX_NONE;
        float Power=0,Aim=0,Range=0,Remaining=KilnFire::Fuse,Trail=0;
        bool Stuck=false,Crate=false,Crit=false,Ticked=false;
    };
    TArray<FCharge> Charges;
    TWeakObjectPtr<AActor> Focus;
    int32 Links=0;
    int32 Fired[5]={},Hits[5]={},Tricks[5]={};
    int32 Tags=0,Planted=0,Fuses=0,Splash=0,Deflected=0,Crates=0;
    float Signal=0,Debounce=0;
    FRandomStream FX{1033};
    FVector TipAt=FVector::ZeroVector;
    bool InFlight()const{return !Charges.IsEmpty();}
    void Reset(AField& F);
    void Cancel();
    bool Request(AField& F,bool Down,float Dt);
    float Begin(AField& F,float Interval);
    FVector Muzzle(AField& F)const;
    FVector Pellet(AField& F,int32 I,float Degrees)const;
    void Trace(AField& F,FVector MuzzlePoint,FVector End,int32 I);
    void Contact(AField& F,AActor* Target,bool First);
    void Launch(AField& F,FVector Origin,FVector Direction,FVector Tip);
    void Tick(AField& F,float Dt);
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;

private:
    void Reclaim(AField& F,FCharge& C);
    bool Step(AField& F,FCharge& C,float Dt);
    void Explode(AField& F,FCharge& C);
};
