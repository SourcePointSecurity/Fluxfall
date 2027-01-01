#pragma once
#include "CoreMinimal.h"
class UTexture2D;
namespace OperatorModels
{
 constexpr int Start=22,Last=59,Faces=Last-Start+1;
 constexpr bool FirstWatch(int Pilot){return Pilot>=0&&Pilot<12;}
 constexpr bool Has(int Pilot){return FirstWatch(Pilot)||(Pilot>=Start&&Pilot<=Last);}
 const TCHAR* Key(int Pilot,int Piece);
 int ModelId(const FString& Name);
 bool Signal(int Hero,FColor Ink);
 bool FaceInk(int Hero,FColor Ink);
 void Animate(int Hero,int Move,float Seconds,FTransform* Result);
 double Performance(int Hero,float Seconds,float Inspect,float Zoom,FTransform* Out,double& Floor);
 // Primary map and six optional dye masks. The map can be absent in an
 // older installation. Let the base material and 1K pattern handle that.
 UTexture2D* Cloth(int Id=0,bool Inspect=false);
}
