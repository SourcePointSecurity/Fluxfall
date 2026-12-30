#pragma once
#include "CoreMinimal.h"
#include "MechMotion.h"
#include "Wildhunt.h"

class AField;
class UProceduralMeshComponent;
class USphereComponent;
class UMaterialInstanceDynamic;
struct FHostile;

namespace Mech
{
struct FRig
{
    // The visible shell and the Chaos contact spheres follow one skeleton,
    // including when the renderer is disabled or a distant LOD is selected.
    TWeakObjectPtr<UProceduralMeshComponent> Skin[Parts];
    TWeakObjectPtr<USphereComponent> Contact[Contacts];
    TWeakObjectPtr<UMaterialInstanceDynamic> Signal;
    FVector Local[Contacts]{},Socket[2]{};
    float Radius[Contacts]{};
    int Kind=0,Dye=0,Count=0,Glow=-1;
    bool Distant=false,Fresh=true;
    FLock Lock;
    FVector Origin=FVector::ZeroVector,Direction=FVector::ForwardVector;
    FVector Center=FVector::ZeroVector,AimPoint[5]{};
    FVector Launch[5]{};
    float Exposed=0;
    int Denied=0,Shattered=0,Releases=0,Stops=0;
    bool Tight=false;
#if !UE_BUILD_SHIPPING
    TWeakObjectPtr<AActor> LastDebris;
#endif
};

bool Recruit(AField& F,FHostile& B,int Override,float OldHealth,int Seats);
bool Bind(AField& F,FHostile& B,int K,int Paint,bool Far);
void Pose(AField& F,FHostile& B,const FTrack& Track);
FVector Lens(const FHostile& B);
FVector Muzzle(const FHostile& B,int Side=0);
FVector Body(const FHostile& B);
int Samples(const FHostile& B);
Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
bool Confirm(const FHostile& B,int Slot,const FVector& From,const FVector& To,float Radius);
float RoomHeight(const FHostile& B);
bool Fits(const AField& F,int K,float Scale,const FVector& Point);
bool Room(const AField& F,const FHostile& B,const FVector& Point);
FVector Step(AField& F,FHostile& B,const FVector& Delta,bool Slide=true);
float Headroom(const AField& F,const FHostile& B,const FVector& Point);
bool PlayerContact(AField& F,const FVector& A,const FVector& Z,float Radius);
void Think(AField& F,FHostile& B,float Dt);
void Follow(const AField& F,const FHostile& B,bool Pursuing,FVector& Heading,float& Rate);
void Tell(AField& F,FHostile& B);
void AimLine(AField& F,FHostile& B,float Before);
void Attack(AField& F,FHostile& B);
bool Charge(AField& F,FHostile& B,float Dt);
void Flight(AField& F,FHostile& B,float Dt,float Speed);
float Hit(AField& F,FHostile& B,float Amount,bool Critical);
void Sound(AField& F,const FHostile& B,ECue Cue);
void Scatter(AField& F,const FHostile& B);

#if !UE_BUILD_SHIPPING
bool Inspect(const FHostile& B);

#endif
}
