#pragma once
#include "CoreMinimal.h"
#include "CaravanLaw.h"

class AField;
class AFluxHUD;
class UCanvas;
class UFluxSave;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;
struct FWeaponPatterns;

namespace CaravanGear
{
    struct FPoint
    {
        TWeakObjectPtr<AActor> Actor;
        FVector Site=FVector::ZeroVector;
    };
    struct FDart
    {
        FPoint Target;
        FVector Prior=FVector::ZeroVector;
        float Time=0;
        bool Flying=false;
    };
    struct FLight
    {
        TWeakObjectPtr<UMaterialInstanceDynamic> Material;
        FLinearColor Ink;
        int32 Id=0;
        float Gain=-1;
    };
    // Three receiver pieces plus one travelling mesh per mark. Pieces are
    // allocated only on a fitted receiver. Reuse them through every release.
    struct FRig
    {
        static constexpr int32 Sockets=3,Effects=CaravanLaw::MaxDarts;
        TWeakObjectPtr<UProceduralMeshComponent> Pieces[Sockets+Effects];
        TArray<FLight> Lamps;
        int32 Type=0;
        void Bind(AField& F,int32 Die);
        void Clear();
        void Bright(int32 Index,float Gain);
        void World(int32 I,FVector P,FRotator Rotation,FVector Scale,bool On=true);
        void Hide(int32 I);
        FVector Muzzle(const AField& F)const;
    };
}

struct FCaravanArsenal
{
    CaravanLaw::FDrive Drive;
    CaravanGear::FRig Rig;
    CaravanGear::FDart Darts[CaravanLaw::MaxDarts];
    CaravanGear::FPoint Pin;
    FVector Eye=FVector::ZeroVector,Source=FVector::ZeroVector,End=FVector::ZeroVector,Foot=FVector::ZeroVector;
    FVector Strikes[3]{};
    float Power=0,Impulse=0,Flight=0;
    int32 StrikeCount=0,Releases=0,Hits=0,Sent=0,Beats=0;
    void Reset(const AField& F,int32 Die);
    void Contact(AField& F,FHostile& Enemy,bool& Used,float Aim);
    void Step(AField& F,float Dt);
    void Lane(AField& F);
    void Launch(AField& F);
    void FlightStep(AField& F,float Dt);
    void Pulse(AField& F);
    void Visual(AField& F);
    FString Status(float Lock)const;
    static void Draw(AFluxHUD& H,const AField& F,UCanvas& C);
};
