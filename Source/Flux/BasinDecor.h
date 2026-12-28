#pragma once
#include "BasinPlan.h"
#include "AudioFX.h"

class AActor;
class USceneComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
namespace BasinPlan
{
enum EProp
{
    Stem, Fern, Iris, Fruit, Grove, Basket, Glass, Lintel, Viaduct, Ladder,
    Grille, Reed, Barrel, Crate, Path, Weather, Shelf, Shoal, Cloud, Rope,
    Stream, Delta, Drain, Hedge, Gantry, Vine, Rib, Bloom, Elder, Fin, Court,
    Water,Comb,Pearled,Lightning,Strut,Risers,Wildrice,Lily,Bract,Orange,Fulgur,Lichen,Pomelo,Skiff,Press,Inductor,Kite,Hawser,Pump,
    PropCount
};
struct FScenery
{
    FSite Site;
    TArray<FTransform> Group[PropCount];
    TArray<FTransform> Sails;
    FVector Works[3]={{0,-8820,0},{5260,7650,512},{-7300,6600,1024}};
};

struct FGrove
{
    FSite Site;
    void Build(AActor* Owner,const FScenery& Set);
    void Tick(UWorld* World,float Dt);
    void Hush();
    void Change(UWorld* World,int32 Active,int32 Done,int32 Heroic,int32 CompletedMask,
        int32 SecretsMask,int32 VistaMask,bool RewardReady);
    int Active=-1,Done=0,Heroic=0,Cleared=0,Secrets=0,Vistas=0;
    bool Reward=false,Loaded=true;
    int Parts=0,Sections=0;
    double Turns[3]={},Breeze=0.,LastWeather=0.;
    double Time=0.,DecorAt=0.,WindAt=0.,DriftAt=0.,Chimes=5.,Rain=3.,Ship=2.;
    FFluxRoomLoop Loops[3];
    TWeakObjectPtr<USceneComponent> Rotor[3],Cargo,Courier,Spin,Beacon[3],Pod[6],Lid[3],Chest[3];
    TArray<TWeakObjectPtr<USceneComponent>> Fans;
    TArray<FQuat> Lean;
    TWeakObjectPtr<UMaterialInstanceDynamic> Glow[3],Gem[6],Face[3][5],Study[3],Motor[3],Dial,Port[3],Specimen[6],Moor,Tail;
    TWeakObjectPtr<UPointLightComponent> Lamp[3];
    TWeakObjectPtr<USceneComponent> Coil,Blades[4];
    TWeakObjectPtr<UMaterialInstanceDynamic> Neon,Edge[4],Count[3][3];
    double Deployed=0.;
    void PointCoil(float Flash,double Motion,FVector Player);
    FVector Works[3]={},Bug{},Target{},From{};
    double Began=0.;
    bool Home=true;
    int RainLevel=0;
    double Power[3]={},Reveal[3]={};
    TWeakObjectPtr<UInstancedStaticMeshComponent> Mist[3];
    TArray<FTransform> Pose[3];
    TArray<float> Data[3];
};
FGrove* Locate(UWorld* World);
}
