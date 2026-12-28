#pragma once
#include "CoreMinimal.h"

class AField;
namespace MoonsailSky
{
    struct FView;
#if !UE_BUILD_SHIPPING
    struct FReadback
    {
        int32 Parts=0,Sections=0,Triangles=0,Signals=0;
        int32 Cues=0,Stage=-2,Weather=-1;
        bool Quiet=false,ClearSky=false,HasSky=false;
        float Level=0,Mix=0,Roll=0,Charge=0,Arc=0;
    };
#endif
}

struct FSkylineVisual
{
    TSharedPtr<MoonsailSky::FView> View;
    void Bind(AField& F);
    void Tick(AField& F,float Dt,int32 Phase,float Strength);
    void Clear();
#if !UE_BUILD_SHIPPING
    MoonsailSky::FReadback Read()const;
#endif
};
