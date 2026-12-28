#pragma once
#include "CoreMinimal.h"
class AField;

// Pure presentation. The caller owns the jump, permissions, timing, audio and landing decision.
namespace Airware
{
    void Launch(AField& F,int Spec,FVector Velocity);
    void Land(AField& F,int Spec);
    // Called after setting the camera and before Simulate, for the first .42 airborne seconds.
    void Step(AField& F,int Spec,float Since,float Dt);
}
