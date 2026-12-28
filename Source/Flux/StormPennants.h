#pragma once
#include "CoreMinimal.h"
class AField;
class AActor;
class UProceduralMeshComponent;
struct FHostile;

// Non-owning scene references. Release before resetting the encounter.
struct FStormPennants
{
    void Frame(AField& F,const FHostile& B,int Charges,bool Lightning,float Flash);
    void Release();
private:
    TWeakObjectPtr<AActor> Host;
    TWeakObjectPtr<UProceduralMeshComponent> Parts[4];
    bool Electric=false,Unavailable=false;
    int32 Previous=0;
    bool Shedding=false;
    float LastPulse[2]={-1.f,-1.f};
};
