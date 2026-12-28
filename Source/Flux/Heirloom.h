#pragma once
#include "CoreMinimal.h"

class AField;
class UProceduralMeshComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
namespace Heirloom
{
enum EPart : int32 { Case, Lid, Left, Right, Rose, Seed, PartCount };
struct FBoxRig
{
    TWeakObjectPtr<AActor> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Shell,Part[PartCount];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamp[PartCount];
    TWeakObjectPtr<UStaticMeshComponent> Beacon;
    TWeakObjectPtr<UPointLightComponent> Glow;
    FLinearColor Tint=FLinearColor::White;
    float Approach=0,AtTouch=0,Elapsed=-1;
    bool Detail=false,Chimed=false,Oriented=false;
};
struct FDisplay
{
    TArray<FBoxRig,TInlineAllocator<8>> Chests;
    float Quiet=0,DropQuiet=0;
    void Reset();
    void Step(AField& F,float Dt);
    bool Assemble(AActor* Owner,UProceduralMeshComponent* Root,UStaticMeshComponent* Beacon,UPointLightComponent* Glow);
    void Collect(AField& F,AActor* Owner,int32 Gun);
};
}
