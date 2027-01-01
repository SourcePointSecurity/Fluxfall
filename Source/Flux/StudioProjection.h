#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"

class UCameraComponent;
class APlayerController;

namespace StudioProjection
{
 // World-space offset per 1280x720 HUD unit at camera depth one.
 // Pass the viewer's full field of view, even on its opening frame.
 double Slope(const UCameraComponent* Eye,APlayerController* PC,double Fov);
 double At(int32 Width,int32 Height,double Fov,double Aspect,EAspectRatioAxisConstraint Axis,bool Fixed);
}
