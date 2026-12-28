#pragma once
#include "CoreMinimal.h"
#include "AtlasMotion.h"

class AActor;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

namespace AtlasVisual
{
    bool Disabled();
    bool Effects();

    // All components share the arena actor. Its destruction retires both
    // opaque and atmospheric geometry without a second world registry.
    struct FRange
    {
        TWeakObjectPtr<UProceduralMeshComponent> Parts[AtlasMotion::MaxParts],Air;
        TWeakObjectPtr<UMaterialInstanceDynamic> Lamp,Wake;
        AtlasMotion::FClock Clock;
        int32 Zone=0,District=0,Mood=0;
        bool Split=false;
        int32 Flash=-1;
        double PosedAt=-1.;
#if !UE_BUILD_SHIPPING
        double ReviewAt=-1.;
#endif
        bool Present()const{return Zone!=0;}
        void Install(AActor* Owner,int32 Climate,int32 Plan,int32 Weather,bool Shifted);
        void Advance(double Seconds);
    private:
        void Draw(double T,int32 Level);
        void Rollback();
    };
}
