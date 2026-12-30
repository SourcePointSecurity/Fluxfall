#pragma once

#include "CoreMinimal.h"

class AField;
class AActor;
class UFluxSave;
class UWorld;
class UBoxComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace Skystep
{
// Also called for direct world swaps which do not enter AField::Sector.
void ClearWorld(UWorld* World);
#if !UE_BUILD_SHIPPING
bool Inspect(AField& F);
#endif
inline constexpr int32 Styles=3, MaxPads=4;
inline constexpr double Run=360., HalfWidth=171., Riser=84.;
struct FFlight
{
    FVector Foot=FVector::ZeroVector;
    FVector Direction=FVector::ForwardVector;
    int32 Steps=0, Prize=0, Bend=0;
    bool Bridge=false;
    TWeakObjectPtr<AActor> Owner;
    TWeakObjectPtr<UBoxComponent> Block[MaxPads];
    TWeakObjectPtr<UProceduralMeshComponent> Badge;
    TWeakObjectPtr<UMaterialInstanceDynamic> Chevron[MaxPads];
    int32 LastTone=INDEX_NONE;
    void Signal(const AField& F,int Step,bool Nearby);
    FVector At(int32 N)const
    {
        const double Shift=N>0&&N<Steps-1?Bend*(N==1?1.:.5):0.;
        return Foot+Direction*(N*Run)+FVector(-Direction.Y,Direction.X,0)*Shift+FVector(0,0,(N+1)*Riser);
    }
    FVector Launch() const {return Foot-Direction*335.;}
    FVector PrizeAt()const{return At(Steps-1)+FVector(0,0,111.);}
    bool Claimed(const UFluxSave& P) const;
    float Par()const{return 1.95f*(Steps-1);}
    void Build(AField& F);
};
struct FTrail
{
    TArray<FFlight,TInlineAllocator<Styles>> Routes;
    int Last=-1,Next=0,Active=-1,Focus=-1;
    float Time=0,Held=0;
    // The shooting range has its own disposable, non-rewarding course.
    bool Lesson=false,Direct=false;
    int32 Plant(const AField& F) const;
    int32 Release(const AField& F) const;
    void Contact(const AField& F,int32 Tread);
    int32 Targets=0,Contacts=0;
    double FinishAt=0.;
    void Range(AField& F);
    void Score(AField& F);
    FString Notice;
    FLinearColor Tint=FLinearColor::White;
    void Reset();
    void Plan(AField& F);
    void Tick(AField& F,float Dt);
    void Land(AField& F,int Index,int Step);
    static const TCHAR* Title(int Kind);
    static FLinearColor Color(int Kind);
};
}
