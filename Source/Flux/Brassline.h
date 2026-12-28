#pragma once
#include "CoreMinimal.h"
#include "BrasslineRules.h"
#include "ShotSweep.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class AFluxHUD;
class UCanvas;
struct FBrassLedger;

namespace Brassline
{
FVector Tip(AField& F);
void Flash(AField& F,int ShotMode);
UMaterialInstanceDynamic* Projectile(UProceduralMeshComponent* Part);
}
struct FBrassline
{
    struct FMissile
    {
        TSharedPtr<FBrassLedger> Ledger;
        TWeakObjectPtr<UProceduralMeshComponent> Body;
        FVector Origin{},Direction{},Offset{},At{};
        double Age=0;
        int Serial=0;
    };
    Brassline::FTrack Action;
    int Gun=INDEX_NONE,Serial=0,LiveToken=0,Pop=0;
    float Prime=0,Ready=0,Impact=0,HintDelay=0,FirstAim=0;
    bool Linked=false,Head=false,Near=false,Approach=false,Buffered=false;
    TWeakObjectPtr<AActor> Spool,Shell,Prior;
    TArray<FMissile> Rockets;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Pool;
    int Fired[4]{},Landed[4]{},Tech[4]{};
    int Stitches=0,Slugs=0,Cuts=0,Chords=0,Catches=0,Bursts=0,Directs=0,Blocked=0;
    bool BobbinFollow()const{return Action.Pending;}
    bool Slug(int GunId)const{return Action.Slug(GunId);}
    float Harmony()const{return Action.Salvo?1.f:FMath::Min(1.f,float(Action.Notes)/3.f);}
    float Rotor()const{return Action.Spin;}
    float Fuse()const{return Ready;}
    bool AirReady()const{return LiveToken&&Ready>=1;}
    bool InFlight()const{return Action.Pending||!Rockets.IsEmpty();}
    void Reset();
    void Cancel();
    void Equip(AField& F);
    void Reload(bool Empty);
    void Sample(AField& F,float Depth);
    bool Request(AField& F);
    void Shoot(AField& F);
    void Tick(AField& F,float Dt);
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
private:
    bool Hit(AField& F,FBrassLedger& L,const Nightglass::Projectile::FContact& C,FVector Ray,
        double Travel,float Scale,bool Technique,bool Critical);
    void Shot(AField& F,FBrassLedger& L,FVector Eye,FVector Muzzle,int Mode);
    void Launch(AField& F,const TSharedPtr<FBrassLedger>& L,FVector Eye,FVector Start,FVector Ray);
    void Burst(AField& F,FMissile& R,const Nightglass::Projectile::FContact& C,bool Manual);
    bool Advance(AField& F,FMissile& R,float Dt);
};
void FluxBrasslineTrial(AField& F,float Previous);
