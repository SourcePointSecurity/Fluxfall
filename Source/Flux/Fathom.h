#pragma once
#include "FathomField.h"
#include "Breeze.h"

class AActor;
class UWorld;
class UCameraComponent;
class UAudioComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

namespace FluxAir
{
int32 Mode();

struct FBurst
{
    TWeakObjectPtr<UInstancedStaticMeshComponent> ISM;
    TArray<FTransform> Pose;
    TArray<float> Light;
    int32 Live=0;
    bool Begin(AActor* Owner,UStaticMesh* Quad,UMaterialInterface* Material,const FPattern& Pattern,int32 Layer);
    void Draw(const FCard& Card,const FVector& Eye);
    void Submit(const FVector& Eye);
};

struct FField
{
    FPattern Pattern;
    FluxDriftAir::FBreeze Breeze;
    FBurst Parts[Layers];
    TWeakObjectPtr<UCameraComponent> Camera;
    TWeakObjectPtr<UAudioComponent> Accent;
    double Next=0.,NextAudio=0.;
    FVector LastEye=FVector::ZeroVector;
    FVector LastForward=FVector::ZeroVector;
    double LastT=-1.;
    FCounts Last;
    int32 Actual=0;
    bool Sheltered=false;
#if !UE_BUILD_SHIPPING
    bool FixedStep=false;
    double Work=0.;
    int32 Frames=0;
    double BuildMs=0.;
#endif
    // true requests the original cube field instead (legacy or asset failure).
    bool Begin(AActor* Owner,int32 Seed,int32 Climate,float Wind);
    void Cover(const TArray<FTransform>& Shapes,bool Solid);
    void Protect(FVector P,double HalfX,double HalfY,double Height);
    void Seal();
    void Hush();
    void Tick(UWorld* World,double T);
};
}
#if !UE_BUILD_SHIPPING
const FluxAir::FField* FluxWeatherProbe(UWorld* World);
#endif
