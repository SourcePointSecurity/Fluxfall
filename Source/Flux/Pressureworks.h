#pragma once
#include "CoreMinimal.h"
#include "PressureworksRules.h"

class AField;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace Pressureworks
{
struct FFragment
{
    TWeakObjectPtr<UProceduralMeshComponent> Model;
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamp;
    FVector Position=FVector::ZeroVector,Velocity=FVector::ZeroVector;
    FRotator Facing=FRotator::ZeroRotator,Spin=FRotator::ZeroRotator;
    float Radius=0;
    int Bounces=0;
    bool Rest=false;
};
struct FMachine
{
    TWeakObjectPtr<AActor> Parent;
    EKind Kind=EKind::Jack;
    FFragment Part[Pieces];
    FVector Here=FVector::ZeroVector,Heading=FVector::ForwardVector,Source=FVector::ZeroVector;
    float Clock=0,Next=0,Cycle=0,Velocity=0,Grade=1;
    int OriginGun=INDEX_NONE,Banks=0;
    bool Broken=false,Live=false,Reduced=false,Heavy=false;
    TArray<TWeakObjectPtr<AActor>,TInlineAllocator<6>> Hit;
};
struct FShove
{
    TWeakObjectPtr<AActor> Target;
    FVector Direction=FVector::ForwardVector;
    FImpulse Motion;
    float Grade=1;
    int OriginGun=INDEX_NONE;
};
struct FRun
{
    TArray<FMachine> Machines;
    TArray<FShove> Shoves;
    int Activated=0,Banks=0,Broken=0,Impacts=0,Collisions=0,Touches=0,Debris=0;
    float Clatter=0,Slam=0;
    void Build(AField& F);
    void Clear();
    bool Burst(AField& F,int Index,int Gun,bool Heavy=false);
    int BladeTarget(AField& F,FVector Origin,FVector Direction,float ReachCM,double SwingCos)const;
    bool Swing(AField& F,FVector Origin,FVector Direction,float ReachCM,double SwingCos,int Item,bool Heavy);
    void Tick(AField& F,float Dt);
    const TCHAR* Caption(AActor* Actor)const;
};
FLinearColor Light(EKind Kind);
bool Assemble(AField& F,FMachine& M,FVector At,float Heading);
void Idle(AField& F,FMachine& M);
void Split(AField& F,FMachine& M);
void Fragments(AField& F,FRun& R,FMachine& M,float Dt);
}

