#pragma once
#include "CoreMinimal.h"
class AField;
struct FSunforgeScene;

namespace Sunforge
{
 enum class EMark:uint8 { Plain, Fire, Storm };
 struct FStats{
  int32 Built=0,Live=0,Quads=0,Dropped=0,Peak=0,Hot=0,Arcs=0,Glowing=0;
  bool Sheet=false,Light=false;
 };
}

// A single material, one world-space particle mesh and at most one soft lamp.
// All clocks are local to effects. No combat RNG, raw target pointers or damage.
struct FSunforgeFX
{
 static constexpr int32 MaxLive=18,MaxQuads=480;
 static void Warm();
 void Fire(AField& F,FVector Origin,float Radius,FVector Surface=FVector::UpVector,bool Ground=true);
 void Arc(AField& F,FVector A,FVector B,float Width=1,bool Violet=false);
 void Hit(AField& F,FVector At,float Radius,Sunforge::EMark Type);
 void Tick(AField& F,float Dt);
 void Reset();
 Sunforge::FStats Check()const;
private:
 TSharedPtr<FSunforgeScene> Scene;
};
