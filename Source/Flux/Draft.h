#pragma once
#include "CoreMinimal.h"

class AActor;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProceduralMeshComponent;

// One batch of axis-aligned entry faces. UV0 is local X/Y, UV1 contains
// Z and a stable seed per basin. There is no scene capture or collision.
namespace FluxDraft
{
struct FColumns
{
    bool Prepare(AActor* Owner);
    bool Active()const{return Source.IsValid();}
    void Build(AActor* Owner,const TArray<FTransform>& Fixtures);
    void Step(float Dt,float Breeze);
    void Blow(FVector P,FVector N,float Force);
    float Modulation()const{return Still?0.f:Level;}
    bool Frozen()const{return Still;}
private:
    TWeakObjectPtr<UMaterialInterface> Source;
    TWeakObjectPtr<AActor> Yard;
    TWeakObjectPtr<UMaterialInstanceDynamic> Shader;
    TArray<FVector> Centers;
    double Time=0,Last=-1;
    float Level=1,Pulse=0;
    FLinearColor Pressure=FLinearColor::Black;
    bool Requested=false,Still=false,Pressed=false;
};
}
