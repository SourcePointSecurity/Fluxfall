#pragma once
#include "CoreMinimal.h"
#include "CrossrailRules.h"

class AField;
class AActor;
class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UWorld;

namespace Crossrail
{
struct FPlan
{
    int Id=INDEX_NONE;
    FVector Pads[2]{};
    FVector Gate{2490.,0.,0.};
    int Region()const{return Id/4;}
    bool Active()const{return Id>=0&&Id<Total;}
};

// Arena-owned effects. No state follows the operator to a different district.
struct FExchange
{
    FPlan Sites;
    FRun Run;
    TWeakObjectPtr<UProceduralMeshComponent> Motion;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Light[3];
    TWeakObjectPtr<UMaterialInstanceDynamic> Hue[3];
    TArray<FTransform> Stamps;
    double Clock=0.,NextUpdate=0.,SoundAt=0.;
    int ArtParts=0,LastMask=-1;
    bool Hinted=false;
    void Start(AActor* Owner,const FPlan& Plan);
    void Advance(UWorld* World,float Dt);
    void Touch(AField& Field);
    bool Intercept(AField& Field,bool Boss,const FVector& AtContact,const FVector& Impact);
    FString Status(double Now)const;
};
FExchange* Find(UWorld* World);
}
