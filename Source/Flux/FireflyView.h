#pragma once
#include "CoreMinimal.h"

class AField;

namespace FireflyView
{
 struct FRig;
 bool Bind(AField& F,TSharedPtr<FRig>& Rig,int32 Hero);
 void Fox(FRig& Rig,FVector Feet,float Facing,float Stride,float Speed,float Glow,float Fade,float Seconds);
 void Peal(FRig& Rig,FVector At,FRotator Look,float Progress,bool Open,int32 Notes,float Fade,float Seconds,double Lens);
 void Release(TSharedPtr<FRig>& Rig);
}
