#pragma once
#include "EscortCourse.h"
#include "SkyPet.h"
#include "GroundPet.h"
#include "ShoreCompanions.h"

class UProceduralMeshComponent;

struct FEscortRuntime
{
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UProceduralMeshComponent> Emblem;
    TSharedPtr<GroundPet::FRig> Ground;
    TSharedPtr<SkyPet::FRig> Air;
    TSharedPtr<ShoreRig::FRig> Shore;
    Escort::FCourse Motion;
    int32 Species=0,Tier=0;
    float Retry=0;
    FVector Mouth=FVector::ZeroVector;
    double FloorTimer=0,ContactYaw=0;
    FVector ContactAt=FVector::ZeroVector;
    double Heights[6]={};
    bool Hidden=true,PendingFoot=true;
    bool Live()const{return Actor.IsValid()&&(Ground||Air||Shore);}
#if !UE_BUILD_SHIPPING
    int32 Queries=0,PeakQueries=0,Samples=0;
    double TickUs=0;
#endif
};
