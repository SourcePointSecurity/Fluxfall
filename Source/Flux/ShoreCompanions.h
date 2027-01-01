#pragma once
#include "CoreMinimal.h"
#include "EscortRig.h"
namespace GroundPet {struct FHeels;}
namespace ShoreRig
{
    struct FRig;
    TSharedPtr<FRig> Assemble(AActor& Host,int32 Id,int32 Tier);
    void Drive(FRig& Rig,const FEscortPose& Frame,GroundPet::FHeels* Heels=nullptr);
    FVector Port(const FRig& Rig);
    void Free(FRig& Rig);
}
