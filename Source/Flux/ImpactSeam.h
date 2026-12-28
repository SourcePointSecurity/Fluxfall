#pragma once
#include "ImpactMotion.h"

// Planar floors only need the nav normal. At a ramp transition, fit the
// resting silhouette across the two slopes once when the actor is retired.
namespace ImpactSeam
{
using ImpactMotion::FStart;
using SightlineMotion::FJoint;

struct FRidge
{
    static constexpr int Extent=160;
    float Low=0,High=0,Grade=0;
    bool Crest=false;
    float Floor(float X)const
    {
        if(Crest)
        {
            const float Rise=Low+(X+Extent)*Grade;
            return Rise<High?Rise:High;
        }
        const float Rise=High+(X-Extent)*Grade;
        return Rise>Low?Rise:Low;
    }
    bool Init(float A,float B,float Slope)
    {
        Low=A;High=B;Grade=Slope;
        Crest=A+B<0;
        return A<=.01f&&B>=-.01f&&A>=-Extent*Slope-.01f&&B<=Extent*Slope+.01f&&
            std::abs(A+B)>.05f&&std::abs(Floor(0))<.01f;
    }
};

struct FFootprint
{
    // Project onto the uphill direction. One low point per cm is enough
    // for a differential grade of at most .30. Storage is strictly local.
    static constexpr int R=FRidge::Extent;
    float Heights[2*R+1];
    FFootprint(){for(float& H:Heights)H=300;}
    void Add(float X,float Z)
    {
        if(X< -R||X>R||Z>72.f)return;
        float& H=Heights[int(X+R+.5f)];
        if(Z<H)H=Z;
    }
    struct FSolution {float Slope=0,Raise=300;};
    FSolution Solve(const FRidge& Ground)const
    {
        // As the slope increases, the uphill end gains clearance while the
        // downhill end loses it. Bracket contact on both sides of the weight.
        FSolution Best;
        float Lo=0,Hi=Ground.Grade;
        for(int N=0;N<9;++N)
        {
            const float M=N==0?Lo:N==1?Hi:.5f*(Lo+Hi);
            const float C=1/std::sqrt(1+M*M);
            float Lift=-300,Lever=0;
            for(int I=0;I<=2*R;++I)
            {
                const float Z=Heights[I];
                if(Z>72.f)continue;
                const float X=float(I-R);
                const float U=(X-M*Z)*C;
                const float V=(Z+M*X)*C;
                const float Need=Ground.Floor(U)-V;
                if(Need>Lift){Lift=Need;Lever=U;}
            }
            if(Lift<Best.Raise)Best={M,Lift};
            if(N>1)
            {
                if(Lever>0)Lo=M;
                else Hi=M;
            }
        }
        Best.Raise+=.155f;
        return Best;
    }
};

// Compute the two local projection rows once per rigid part, never per vertex.
struct FRows
{
    float X0,Z0,XX,XY,XZ,ZX,ZY,ZZ;
    FRows(const FJoint& J,float X,float Y)
    {
        const auto A=SightlineMotion::At(J,1,0,0);
        const auto B=SightlineMotion::At(J,0,1,0);
        const auto C=SightlineMotion::At(J,0,0,J.Stretch);
        X0=X*J.X+Y*J.Y;Z0=85+J.Z;
        XX=X*(A.X-J.X)+Y*(A.Y-J.Y);ZX=A.Z-J.Z;
        XY=X*(B.X-J.X)+Y*(B.Y-J.Y);ZY=B.Z-J.Z;
        XZ=X*(C.X-J.X)+Y*(C.Y-J.Y);ZZ=C.Z-J.Z;
    }
    void Include(FFootprint& Polygon,float X,float Y,float Z)const
    {
        Polygon.Add(X0+X*XX+Y*XY+Z*XZ,Z0+X*ZX+Y*ZY+Z*ZZ);
    }
};
}
