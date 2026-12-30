#pragma once
#include "FieldLife.h"

// Wildlife is local to B.Actor, which owns every component. Flight, lift,
// heading and scale are supplied by the field. Sockets return world cm.
namespace Wildsignal
{
 bool Bind(AField& F,FHostile& B,int Kind,int Paint,bool Far);
 void Pose(AField& F,FHostile& B,const FluxLife::FFrame& Frame);
 FVector Muzzle(const FHostile& B);
 FVector Lens(const FHostile& B);
 FVector Wing(const FHostile& B,bool Right);
 void Scatter(AField& F,const FHostile& B);
#if !UE_BUILD_SHIPPING
 bool Inspect(const FHostile& B);
#endif
}

