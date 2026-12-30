#pragma once

#include "CoreMinimal.h"
class AField;
class UProceduralMeshComponent;
struct FHostile;

// Reuse the school spell collision tests, including the four-point body sample.
namespace ArcFlight
{
FLinearColor Tint(int Id);
TWeakObjectPtr<UProceduralMeshComponent> Part(AField& F,const TCHAR* Name,FVector Point);
void Place(const TWeakObjectPtr<UProceduralMeshComponent>& Mesh,FVector Point,FRotator Rotation,double Scale);
void Release(TWeakObjectPtr<UProceduralMeshComponent>& Handle);
bool Open(AField& F,FVector Start,FVector End);
bool Ground(AField& F,FVector Origin,FVector Dir,FVector& Result);
bool Trace(AField& F,FVector Start,FVector End,FHitResult& Hit);
bool Exposed(AField& F,FVector From,const FHostile& B,FVector& To);
double Contact(FVector Delta,FVector Dir,double Radius);
int32 Acquire(AField& F,FVector Origin,FVector Dir,double MaxDist,FVector& Aim);
int32 Find(const AField& F,const TWeakObjectPtr<AActor>& Actor);
float ShieldGrant(float Existing,float Bonus,float MaxHP);
}
namespace Canticles
{
FVector Clip(AField& F,FVector From,FVector End,double Margin);
FVector Familiar(AField& F,double Time);
}
