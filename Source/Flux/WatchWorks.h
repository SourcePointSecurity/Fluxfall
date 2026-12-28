#pragma once
#include "WatchPlan.h"
#include "WatchClock.h"
#include "AudioFX.h"
class AActor;
class USceneComponent;
class UMaterialInstanceDynamic;
class UInstancedStaticMeshComponent;
namespace WatchPlan
{
enum EPiece
{
    Sea,Stack,Nimbus,Needle,Spire,Shell,Tree,Spray,Cliff,
    Building,Attic,Window,Gallery,Slat,Wall,Column,Beam,Arch,
    Chestnut,Sacks,Shield,Barricade,Lamp,Basket,Frieze,
    Rail,Post,Tread,Arrow,Tile,Runner,Plate,Course,Wedge,Track,
    Depot,Pylon,Insignia,Frame,Axle,Skyline,Bridge,Balcony,Lantern,
    Fillet,Works,Orbit,Strut,Triumph,
    StaticCount
};
enum EMotion
{
    Crown,Drop,Bearing,Banner,Lever,Signal,Marquee,Pad,Brace,Swarm,Screen,MotionCount
};
struct FKit
{
    FSite S;
    TArray<FTransform> Parts[StaticCount];
    TArray<FTransform> Motors[MotionCount];
    TArray<FVector> Lamps;
};
}

// ACTIVE only for the three Redoubt arenas.
namespace WatchPlan
{
struct FRunner
{
    TWeakObjectPtr<USceneComponent> Mesh;
    TWeakObjectPtr<UMaterialInstanceDynamic> Light;
    FTransform Socket;
    mutable FLinearColor TintCache{-1.f,-1.f,-1.f,-1.f};
    void Tint(FLinearColor Color) const;
};
struct FStage
{
    FSite Site;
    bool Loaded=true,Live=false,Won=false;
    int32 Level=0,Count=0,Sections=0,Mask=0,Round=0,Kicks=0;
    double Time=0.,Wind=0.,SprayAt=0.,Drive=0.,Power=0.,NextIdle=6.,LastWarning=-99.,LastJump=-99.;
    double Alarm[4]{};
    FFluxRoomLoop Loop;
    TArray<FRunner> Units[MotionCount];
    TWeakObjectPtr<UInstancedStaticMeshComponent> Mist[3];
    TArray<FTransform> Rain[3];
    TArray<float> Data[3];
    void Build(AActor* Owner,const FKit& Kit);
    void Tick(UWorld* World,float Dt);
    void Change(UWorld* World,int32 HotLaneMask,int32 Wave,bool Armed,bool Victory);
    void Hush(){Loop.Voice.Reset();}
};
FStage* Locate(UWorld* World);
}
