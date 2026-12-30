#pragma once
#include "CoreMinimal.h"
#include "ArsenalMotion.h"
class AField;
struct FAtelierShot;

// A launch snapshot remains alive while its last moving pellet is in flight.
// This queue belongs to the level, independently of the current loadout.
struct FAtelierTransit
{
    TArray<TSharedPtr<FAtelierShot>> Live;
    bool InFlight()const{return !Live.IsEmpty();}
    void Reset(){Live.Reset();}
    void Tick(AField& F,float Dt);
    void Launch(AField& F);
    void Guide(AField& F,const Arsenal::FInput& State);
#if !UE_BUILD_SHIPPING
    int32 Launched=0,Arrived=0,Reflected=0,Sweeps=0,Panels=0,Stopped=0;
#endif
};

#if !UE_BUILD_SHIPPING
void FluxAtelierTrial(AField& F,float Previous);
#endif
