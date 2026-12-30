#pragma once
#include "CoreMinimal.h"
#include "RuneRules.h"
class AField;
class UFluxSave;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;

namespace RuneArms
{
using FHitList=TArray<TWeakObjectPtr<AActor>,TInlineAllocator<7>>;
struct FHook
{
 TWeakObjectPtr<AActor> Target;
 float Length=0,Traveled=0;
};
struct FStrike
{
 TWeakObjectPtr<UFluxSave> Owner;
 TWeakObjectPtr<UProceduralMeshComponent> Mesh;
 TWeakObjectPtr<UMaterialInstanceDynamic> Surface;
 TArray<FHook> Lines;
 EdgeArts::FStroke Move;
 FRule Shape{};
 int Stage=-1,Mode=-1,Receipt=0;
 bool Parried=false,Missed=false,Range=false;
 float Time=0,Visual=0,Damage=0,Note=0;
 FVector Point=FVector::ZeroVector,Foot=FVector::ZeroVector;
#if !UE_BUILD_SHIPPING
 int Attempts=0,Contacts=0,Relief=0,Blocks=0,Resolved=0,Casts=0,Dragged=0,Reels=0;
#endif
 bool Active()const{return Valid(Mode);}
 bool Bound(const AField& F)const;
 void Clear();
 void Start(AField& F,const EdgeArts::FStroke& Paid,const EdgeLaw::FStats& Stats,const FVector& First,
            const FVector& Axis,const FHitList& Hit);
 void Tick(AField& F,float Dt);
 float Intercept(AField& F,float Incoming,bool Boss);
 FString Cue()const;
 void Draw(AField& F);
private:
 void Drag(AField& F,float T);
 void Pulse(AField& F);
 bool Near(AField& F)const;
};
}
