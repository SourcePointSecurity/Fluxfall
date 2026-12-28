#pragma once
#include "CoreMinimal.h"
#include "RedoubtMotion.h"

class AField;
class AActor;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

namespace RedoubtRig
{
enum class EUnit : uint8 { Generator, Turret, Snare, Decoy, Console, Chest };

// Passive visual hardware. Keep one record per site, then Clear before
// resetting the owning activity. No collision, gameplay tick or physics.
struct FMachine
{
    bool Bind(AField& F,EUnit Kind,FVector At,float Yaw);
    void Clear();
    bool Alive() const;
    // Absolute simulation time in seconds. Rank 0 = empty defense position.
    // Fire is recoil remaining, Health a fraction, Active power or lid opening.
    void Update(float Time,int32 Rank,FRotator WorldAim,float Fire,float Health,float Active);
    FVector Muzzle()const;
#if !UE_BUILD_SHIPPING
    int32 Count() const {return RedoubtMotion::Count(Family);}
    UProceduralMeshComponent* Part(int32 Index)const;
#endif
private:
    TWeakObjectPtr<AActor> Owner;
    TWeakObjectPtr<UProceduralMeshComponent> Body[RedoubtMotion::Capacity];
    TWeakObjectPtr<UMaterialInstanceDynamic> Signal[RedoubtMotion::Capacity];
    int32 Family=INDEX_NONE,PreviousColor=INDEX_NONE;
    float Home=0;
};
}
