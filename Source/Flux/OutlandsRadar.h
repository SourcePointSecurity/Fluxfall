#pragma once
#include "CoreMinimal.h"

class AField;
class UCanvas;

namespace Outland
{
struct FState;

// One map basis is shared by the clipped street layer, hazard contours
// and the Outlands-specific glyphs. Units are unscaled HUD pixels.
struct FRadarView
{
    FVector Here=FVector::ZeroVector;
    FVector2D North=FVector2D::ZeroVector,East=FVector2D::ZeroVector;
    double Scale=0.,Width=0.,Height=0.;
    int32 Heading=0;
    bool Fixed=false,Bold=false,Compact=false;
    FVector2D Vector(const FVector& D)const{return North*D.X+East*D.Y;}
    FVector2D Plot(const FVector& Pos)const{return Vector(Pos-Here)*Scale;}
    bool Place(const FVector& Pos,bool Priority,bool Enemy,FVector2D& Out)const
    {
        Out=Plot(Pos);
        const double Pad=Priority?9.:6.;
        const double Edge=FMath::Max(FMath::Abs(Out.X)/(Width-Pad),FMath::Abs(Out.Y)/(Height-Pad));
        if(Edge>1.)
        {
            if(!Priority)return false;
            Out/=Edge;
        }
        const double Limit=Priority?16.:12.;
        if(Out.SizeSquared()<Limit*Limit)
        {
            if(!Priority&&!Enemy)return false;
            Out=Out.SizeSquared()<.0001?FVector2D(0,-Limit):Out.GetSafeNormal()*Limit;
        }
        return true;
    }
#if !UE_BUILD_SHIPPING
    int32 Hazards=0,Legs=0,Triangles=0;
    bool Contained=true;
#endif
};
FRadarView MapStreets(const AField& F,const FState& S,UCanvas* Canvas,float X,float Y,float Unit);
#if !UE_BUILD_SHIPPING
bool RadarChecks(const AField& F,const FState& S);
#endif
}
