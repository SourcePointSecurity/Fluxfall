#pragma once
#include "CoreMinimal.h"
#include "RootwakeRules.h"
#include "Wildhunt.h"

class AField;
class AActor;
class USceneComponent;
class UMaterialInstanceDynamic;
struct FHostile;
namespace Rootwake
{
struct FRainfall
{
    struct FBloom
    {
        FVector Base=FVector::ZeroVector;
        TWeakObjectPtr<USceneComponent> Mesh;
        TWeakObjectPtr<UMaterialInstanceDynamic> Lamp;
        double Yaw=0;
        int32 Code=INDEX_NONE;
    };
    TArray<FBloom> Sites;
    int32 Spent=0;
    bool Planted=false;
    float Lift=0,Grant=0;
    void Plant(AField& F,const FHostile& B);
    void Grow(AField& F,const FHostile& B,float Dt);
    void Fold(float Time);
    bool Open(const FHostile& B) const;
    float Collect(AField& F,const FHostile& B);
    static constexpr float Reward=15.f,Reach=139.f;
};
struct FRig
{
    FRainfall Rain;
    USceneComponent *Hull=nullptr,*Ring=nullptr,*Iris=nullptr;
    USceneComponent *Petal[6]={},*Arm[2]={},*Tip[2]={},*Leg[4]={},*Foot[4]={};
    TWeakObjectPtr<UMaterialInstanceDynamic> Light[9];
    int Luma[9]={};
    FPattern Pattern;
    FBuds Buds;
    FVector Screened=FVector(1.e8),Goal=FVector::ZeroVector,Thump=FVector::ZeroVector;
    float Age=0,Stride=0,Front=0,Throb=0,Grow=0,Crunch=0,Flash[6]={};
    float Full=1,Room=1;
    int Phase=0,Pairs=0,Severed=0,Tells=0,Fired=0,Seeds=0,Roots=0,Shock=0,Blocked=0;
    int Pieces=0,Sections=0,Triangles=0;
    bool Locked=false,Alive=true,Warned=false,JumpCue=false;
};
void Bind(AField& F,FHostile& B);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
void Wind(AField& F,FHostile& B);
void Track(AField& F,FHostile& B);
void Change(AField& F,FHostile& B);
void Fire(AField& F,FHostile& B);
bool Cut(AField& F,FHostile& B,int Slot);
bool Active(const FHostile& B);
void Death(AField& F,FHostile& B);
void Fall(AField& F,AActor* Actor,FRig& Rig,float Time,float Dt);
void Telegraph(AField& F,const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line);
FString Hint(const FHostile& B);
FVector Bud(const FHostile& B,int Index);
FVector Eye(const FHostile& B);
FVector Tendril(const FHostile& B,int Index);
Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
FVector Aim(const FHostile& B);
}
void FluxRootwakeTrial(AField& F,float Previous);
