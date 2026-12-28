#pragma once
#include "CoreMinimal.h"
#include "LodestarRules.h"
#include "ShotSweep.h"

class UAudioComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class AFluxHUD;
class UCanvas;
struct FLodestarLedger;

namespace Lodestar
{
FVector Tip(AField& F,int Side);
void Flash(AField& F,int Side);
UMaterialInstanceDynamic* Projectile(UProceduralMeshComponent* Part,int Model);
}

struct FLodestar : Lodestar::FAction
{
    struct FBody
    {
        int Model=0;
        TWeakObjectPtr<UProceduralMeshComponent> Mesh;
        TWeakObjectPtr<UMaterialInstanceDynamic> Signal;
    };
    struct FRound
    {
        TSharedPtr<FLodestarLedger> File;
        FBody Body;
        FVector At{},Start{},Direction{},Offset{},End{};
        TWeakObjectPtr<AActor> Attach;
        int Socket=INDEX_NONE;
        double Travel=0,Age=0,Remaining=0;
        bool Stuck=false,Direct=false;
    };
    TArray<FRound> Live;
    TArray<FBody> Pool;
    TWeakObjectPtr<UAudioComponent> WindAudio;
    TWeakObjectPtr<AActor> Mark;
    int32 ArmedId=INDEX_NONE;
    int Fired[4]{},Landed[4]{},Techniques[4]{};
    int Prisms=0,Frosts=0,Pairs=0,Blooms=0,Restores=0,Arcs=0,Resets=0,Blocked=0;
    float RegenLock=0,Flower=0;
    bool InFlight()const;
    void Cancel();
    void Reset(AField& F);
    void Equip(AField& F);
    void Sample(AField& F,float Pressure);
    bool Request(AField& F,float Dt);
    void Shoot(AField& F);
    void Tick(AField& F,float Dt);
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
private:
    void Silence();
    void Strike(AField& F,FLodestarLedger& File,const Nightglass::Projectile::FContact& C,FVector At,FVector Dir,double Travel);
    void Arc(AField& F,FLodestarLedger& File,FVector At,AActor* Exclude);
    void Bloom(AField& F,FRound& R);
    void Display(AField& F,FRound& R);
    bool Move(AField& F,FRound& R,double Dt);
    void Launch(AField& F,FRound&& R);
};
void FluxLodestarTrial(AField& F,float Previous);
