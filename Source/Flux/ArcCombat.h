#pragma once
#include "CoreMinimal.h"
#include "Arena.h"
#include "MoonVisual.h"
#include "MoonPack.h"
#include "ArcShow.h"
#include "TideRules.h"
#include "GlassGarden.h"
#include "Canticle.h"
#include "SpellRecast.h"
#include "SpellEvolution.h"
#include "SpellVerse.h"

class AField;
class UProceduralMeshComponent;
struct FFluxSpellStats;
struct FHostile;
void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

// AField owns the registered meshes. This state only survives a single sector.
struct FArcCombat
{
    FArcShow ArcShow;
    FCanticle Canticle;
    FSpellEvolution Evolution;
    FSpellVerse Verses;
    FSpellRecast Recasts[2];
    float Mana=100, MaxMana=100;
    static constexpr int32 Schools=8;
    float Cooldown[Schools]={}, Duration[Schools]={};
    float WolfTime=0, StormTime=0;
    int32 Casts[Schools]={}, Hits[Schools]={}, Kills[Schools]={};
    float DamageDone[Schools]={};
    FVector WolfAt=FVector::ZeroVector, StormAt=FVector::ZeroVector;
    bool Cast(AField& F,int32 School);
    void Tick(AField& F,float Dt);
    void Reset(AField& F);
    void Drop(AField& F,FVector Location,int School,int Grade);
    int32 ActiveFireballs() const { return Balls.Num(); }
    bool PendingHits() const { return Verses.Pending()||Evolution.Pending()||!Delayed.IsEmpty()||Tide.IsValid()||Moon.IsValid()||Thorns.IsValid()||Sun.IsValid()||Canticle.Active()||Recasts[0].Move.Live()||Recasts[1].Move.Live(); }
    int32 GateLeft() const {return Budget;}
    int32 GateReady() const;
    bool AutoGate() const;
    float GateTime() const {return MoonTime;}
    float TideTime() const {return WaterTime;}
    uint32 GateSerial() const {return Moon?Serial:0;}
    void MoonContact(AField& F,const FHostile& B,uint32 Source);
    void EndCrown();
    int32 Breakers=0,Drags=0,Blades=0,Returns=0,Wards=0,Sweeps=0;
    friend void FluxCrownTrial(AField&,float);
    int32 FocusForks=0, BellBreaks=0, SnareBursts=0, SnareTrips=0;
    bool HasSnare(FVector* Where=nullptr) const;
    int32 ActiveShards() const { return Shards.Num(); }
    int32 ActiveWolves() const { return Pack.Num(); }
    int32 Form() const { return Kit.Form; }
    int32 GuardLeft() const { return Kit.Left(); }
    bool Primed() const { return Kit.Counter; }
    bool Rushing() const;
    bool GuardBolt(AField& F,FVector Contact);
    void EndPack();
    int32 Interceptions=0,Counters=0,RushStarts=0,RushHits=0,Pursuits=0,ManaBites=0,Flanks=0,BlockedSteps=0;
    friend void FluxPackTrial(AField&,float);
    int32 ActiveTomes() const { return Tomes.Num(); }

    // Input comes from the same aim sample as the weapon. A lost device,
    // reload or menu cancels the gesture without spending a charged beam.
    void LensInput(bool Down,bool Clean);
    void PauseGarden();
    void EndGarden();
    float SunCharge() const {return Shutter.Charge;}
    bool LensAuto() const;
    float SunSeconds() const {return Shutter.Alive()?Shutter.Duration:0.f;}
    int SunShots() const {return Shutter.Shots;}
    int ActiveRoots() const;
    bool RootStop(AField& F,FVector Start,FVector End,bool Strict,FVector& Stop,int& Id)const;
    void RootBlock(AField& F,int Id,FVector Stop);
    int32 Bursts=0,Intercepts=0,Beams=0,SunAwards=0;
    friend void FluxGardenTrial(AField&,float);

private:
    using FMesh=TWeakObjectPtr<UProceduralMeshComponent>;
    struct FInvocation;
    using FSpell=TSharedPtr<FInvocation>;
    friend struct FCanticle;
    FSpell CanticlePayload;
    friend struct FSpellRecast;
    friend struct FSpellEvolution;
    bool RecastHit(AField& F,int32 School,int32 Index,float Damage);
    FSpell RecastPayload[Schools];
    friend struct FSpellVerse;
    FSpell VersePayload[Schools];
    struct FBall
    {
        FMesh Core,Shell;
        FSpell Spell;
        FVector Point,Dir;
        float Life=0,Trail=0;
        bool Snare=false;
        FVector Normal=FVector::UpVector;
    };
    struct FShard
    {
        FMesh Mesh;
        FVector Start,End;
        float Age=0;
    };
    struct FSpirit
    {
        FMesh Part[7];
        MoonVisual::FRig Rig;
        TWeakObjectPtr<AActor> Target;
        float Anticipate=0,Run=0,Charge=0;
        bool FollowFlow=false;
        FVector At;
        float Facing=0,Stride=0,Bite=0,Lunge=0;
    };
    struct FTome
    {
        FMesh Book,Rune;
        FVector At;
        int32 School,Grade;
        float Age=0;
    };
    struct FAftershock
    {
        TWeakObjectPtr<AActor> Target;
        FSpell Spell;
        float Delay,Amount;
        int32 Remaining;
    };
    TArray<FBall> Balls;
    TArray<FShard> Shards;
    TArray<FMesh> IdleShards;
    TArray<FSpirit> Pack;
    TArray<FTome> Tomes;
    TArray<FAftershock> Delayed;
    struct FFront
    {
        FMesh Strip[4],Pillar;
        FVector Ground{},Direction{},Spire{};
        float Distance=0,Rise=0,Ribbon=0,Pause=0,Size=1;
        bool Back=false,Finished=false;
    };
    struct FDrift
    {
        TWeakObjectPtr<AActor> Key;
        FVector Offset{};
        float Left=.21f; bool Counted=false;
    };
    struct FSickle
    {
        FMesh Blade,Pearl;
        TWeakObjectPtr<AActor> Key;
        FVector Point{},Trail{};
        float Age=0,FX=0;
        bool Flying=false,Recall=false,Hit=false,Lost=false;
    };
    FSpell Tide,Moon;
    TArray<FFront> Waves;
    TArray<FDrift> Drifts;
    TArray<TWeakObjectPtr<AActor>> Swept[3];
    TArray<FSickle> Disc;
    uint32 Serial=0;
    float WaterTime=0,MoonTime=0,Rearm=0,Spray=0;
    int32 Budget=0,Credits=0;
    bool ReadyCrown(AField& F,int32 School,const FFluxSpellStats& Stats);
    void CreateCrown(AField& F,const FSpell& Spell);
    void AdvanceWater(AField& F,float Dt);
    void Current(AField& F,FFront& Wave,bool Burst);
    void AdvanceMoon(AField& F,float Dt);
    void EclipseGate(AField& F);
    void EndWater();
    void EndMoon();
    // Ground locations and the exposed attack state are independent from the
    // render meshes. A missing art asset must never change collision or damage.
    struct FBud
    {
        FVector Point=FVector::ZeroVector;
        FMesh Vine,Flower;
        float Height=0,OpenAt=0,PulseAt=-1,WitherAt=-1;
        bool Ready=false,Caught=false,Resown=false;
    };
    struct FPlant
    {
        FVector Spot[GlassGarden::MaxPods]{};
        int N=0;
        double Facing=0;
    };
    FSpell Thorns,Sun;
    TArray<FBud> Buds;
    GlassGarden::FShutter Shutter;
    FMesh Facet[3];
    bool SunHeld=false,SunClean=false,Spoken=false;
    float RootTime=0,LensAngle=0,NextCue=0;
    double RootYaw=0;
    bool Sow(AField& F,const FFluxSpellStats& S,FPlant& Where)const;
    void Plant(AField& F,const FSpell& Spell,const FPlant& Where);
    void Beam(AField& F,float Fraction);
    void PulseBush(AField& F,FBud& Bud,bool Echo);
    void Grow(AField& F,float Dt);
    void FocusLight(AField& F,float Dt);
    void Prune();
    void CloseLens();
    FSpell Ice,Wolf;
    FFluxNav Hunt;
    float Repath=0, UntilPulse=0, Elapsed=0;
    int32 Pulses=0;
    TWeakObjectPtr<AActor> Quarry,Command,LastRush,Marked;
    TArray<TWeakObjectPtr<AActor>> Scented;
    MoonPack::FBudget Kit;
    float PointTime=0,CueDelay=0;
    FRandomStream Vfx{8711};
    bool Strike(AField& F,int32 Index,const FSpell& Spell,float Amount,bool Secondary=false);
    void Lightning(AField& F,const FSpell& Spell,int32 First);
    void Projectiles(AField& F,float Dt);
    void Blizzard(AField& F,float Dt);
    void Spirits(AField& F,float Dt);
    void Books(AField& F,float Dt);
    void ChoosePack(AField& F);
};
