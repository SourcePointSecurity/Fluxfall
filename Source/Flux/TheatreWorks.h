#pragma once
#include "TheatrePlan.h"
#include "AudioFX.h"
class AActor;
class USceneComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
namespace TheatrePlan
{
enum EKit
{
    Karst, Spire, Grotto, SailShell, Prism, Twig, Reef, Fan, Stipe, Pearl,
    Steps, Traction, Rail, Finial, Pier, Cord, Ship, BeaconPost, Buoy,
    Entrance, Moulding, Portal, Pilaster, Corbel, Vault, Keystone, Skylight,
    Marquee, Kiosk, Roll, Bench, Curtain, Partition, Mirror, Wardrobe, Mask, Vanity, Lamp,
    Rack, Winch, Rope, Bridge, Spindle, Pipe, Plate, Stand, Support, Crawl,
    Nave, Choir, Relief, Tribune, Balcony, Shell, Chord, Pedestal, Radius,
    Score, Box, Wave, Roundel, Dial, Ribbon, Arch, Drapery, Filigree, Harp, Seam, Splice, Foot, Gill, Foil, DecorCount
};
struct FGallery
{
    FSite S;
    TArray<FTransform> Parts[DecorCount];
    TArray<FTransform> Banners,Drums,Glows;
    TArray<FVector> Lanterns;
    FVector Lift{5120,5150,2460},Chandelier{-5120,5120,3290};
};
// All animation and materials belong to the current arena owner.
struct FStage
{
    FSite Site;
    int Count=0,Sections=0,Done=0,Found=0;
    bool Loaded=true,Prize=false;
    double Time=0.,Wind=0.,Next=0.,Pulse=0.,Spray=5.,Reverb=0.;
    double LiftAt[3]={},Phase[3]={};
    bool Unlocked[3]={};
    FFluxRoomLoop Loops[4];
    TWeakObjectPtr<UInstancedStaticMeshComponent> Block[3];
    TWeakObjectPtr<USceneComponent> Relic[4],Aperture,Door[3],Lock[3],Hub,Crown,Clapper,Basket,Chest,Lid;
    TWeakObjectPtr<UMaterialInstanceDynamic> Point,Glow,Trophy,Face[3],Spot[4],Hidden[4],Coffer,Wheel;
    TWeakObjectPtr<UPointLightComponent> Rim[2];
    TArray<TWeakObjectPtr<USceneComponent>> Glints;
    TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> SprayLight;
    TArray<FTransform> GlintAt;
    TArray<TWeakObjectPtr<USceneComponent>> Cloth,Reels,Foam;
    TArray<FTransform> Staves,Shafts,FoamAt;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Mist[3];
    TArray<FTransform> Rain[3];
    TArray<float> Data[3];
    int Level=0;
    bool Ready=false;
    double Release=0.;
    void Build(AActor* Owner,const FGallery& Gallery);
    void Tick(UWorld* World,float Dt);
    void Change(UWorld* World,int32 Cleared,int32 SecretsMask,bool RewardReady);
    void Hush();
};
FStage* Locate(UWorld* World);
}
