#pragma once
#include "PassagePlan.h"
#include "PassageClock.h"
#include "AudioFX.h"
class AActor;
class USceneComponent;
class UMaterialInstanceDynamic;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
namespace PassagePlan
{
// All three architectural kits use this common ground / wall socket contract.
enum EPiece
{
    Range,Needle,Skirt,Cliff,Tree,Shrub,Stone,House,Roof,Window,Wares,Lamp,
    Rail,Post,Tread,Arrow,Tile,Runner,Crate,Barrier,Column,Span,Portal,
    Shrine,Crest,Sign,Flag,Station,Axle,Bench,Firepan,Bus,Edge,Trace,Wall,Roofline,Frieze,Lintel,Horizon,
    StaticCount
};
enum EMotion
{
    Vehicle,Spool,Rotor,Clue,Door,Disc,Key,Coffer,Lid,Terminal,Flap,Array,Ripple,MotionCount
};
struct FKit
{
    FSite S;
    TArray<FTransform> Parts[StaticCount];
    TArray<FTransform> Motors[MotionCount];
    TArray<FVector> Lamps;
    FVector Left{},Right{},Study{};
};
}

// ACTIVE arena only. All component ownership stays with the tagged scene.
namespace PassagePlan
{
struct FRunner
{
    TWeakObjectPtr<USceneComponent> Mesh;
    TWeakObjectPtr<UMaterialInstanceDynamic> Light;
    FTransform Socket;
    void Tint(FLinearColor Color) const;
};
struct FStage
{
    FSite Site;
    bool Loaded=true,Latched=false,Unlocked=false,Prize=false,Charged=false;
    int Count=0,Sections=0,Mask=0,Level=0;
    double Time=0.,Wind=0.,Drive=0.,Opening=0.,Slide=0.,Pulse=0.,Next=0.;
    double LastPass=-100.,NextIdle=6.,End=0.;
    FFluxRoomLoop Loop;
    TArray<FRunner> Units[MotionCount];
    TWeakObjectPtr<UInstancedStaticMeshComponent> Block[2],Mist[3];
    TArray<FTransform> Rain[3];
    TArray<float> Data[3];
    FVector Left{},Right{},Study{};
    void Build(AActor* Owner,const FKit& Kit);
    void Tick(UWorld* World,float Dt);
    void Change(UWorld* World,int32 SwitchMask,bool Heroic,bool OpenGate,bool RewardReady);
    void Hush(){Loop.Voice.Reset();}
};
FStage* Locate(UWorld* World);
}
