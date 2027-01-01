#pragma once
#include "EscortCourse.h"
#include "Highline.h"

// Navigation is used read-only as a conservative first pass. Test the
// actual visible solids next, including gates and low mezzanine ceilings.
namespace Escort
{
template<class TScene>
struct TGround : TScene
{
    using TScene::TScene;
    using TScene::Nav;
    using TScene::Id;
    // Shore walkers with six feet need extra floor probes on sharp turns.
    // Spend fewer probes considering alternate lanes. Every accepted lane
    // must still pass the complete clearance, hull and support checks.
    int Budget=ShoreRig::Known(Id)&&Legs(Id)==6?14:15;
    bool Supported(FVector P)const
    {
        return Nav.Walkable(P)&&FMath::Abs(Nav.OnFloor(P).Z-P.Z)<28.;
    }
    bool Fit(FVector Base,FVector Place,FVector& Floor)const
    {
        Floor=Nav.OnFloor(Place);
        return Nav.Walkable(Floor)&&Highline::LegalRise(Nav.OnFloor(Base),Floor);
    }
    bool Shape(FVector From,FVector To)
    {
        // A broad low-radius proxy follows the walking plane without
        // touching the ramp on ascent. Birds need full bank clearance.
        const double R=Clearance(Id);
        const auto Lifted=Lift(Sky(Id)?Height(Id):R*1.05+10.);
        return this->Clear(From+Lifted,To+Lifted,R)&&this->LowHull(From,To);
    }
    bool Pocket(FVector Point)
    {
        if(Budget<=0)return false;
        --Budget;
        double Z;
        return Supported(Point)&&Shape(Point,Point+Lift(.5))&&
            (Sky(Id)||(this->FloorHit(Point,Z)&&FMath::Abs(Z-Point.Z)<20.));
    }
    bool Path(FVector A,FVector B)
    {
        const double Distance=FVector::Dist2D(A,B);
        if(Budget<=0||Distance>1700.||!Highline::LegalRise(Nav.OnFloor(A),Nav.OnFloor(B)))return false;
        const int Steps=1+int(Distance/52.);
        auto At=A;
        for(int I=1;I<=Steps;++I)
        {
            FVector Sample=A+(B-A)*(double(I)/Steps);
            Sample.Z=At.Z; // do not cross between two overlapping decks
            FVector Next;
            if(!Fit(At,Sample,Next))return false;
            At=Next;
        }
        if(FMath::Abs(B.Z-At.Z)>20.)return false;
        --Budget;
        // Long straight sweeps at the high side of a ramp can intersect
        // the convex crest. Split when either endpoint is on a rise.
        if(Distance>132.&&FMath::Abs(B.Z-A.Z)>12.)
        {
            const FVector Mid=Nav.OnFloor((A+B)*.5);
            if(Budget<=0||!Highline::LegalRise(A,Mid)||!Highline::LegalRise(B,Mid))return false;
            --Budget;
            const FVector Lifted=Lift(Sky(Id)?Height(Id):Clearance(Id)*1.05+27.);
            return this->Clear(A+Lifted,Mid+Lifted,Clearance(Id))&&this->LowHull(A,Mid)&&
                this->Clear(Mid+Lifted,B+Lifted,Clearance(Id))&&this->LowHull(Mid,B);
        }
        return Shape(A,B);
    }
    bool Move(FVector A,FVector B,FVector& Q)
    {
        if(!Fit(A,B,Q))return false;
        if(FVector::DistSquared2D(A,B)>42.*42.)
        {
            FVector Mid;
            if(!Fit(A,(A+B)*.5,Mid)||!Highline::LegalRise(Mid,Q))return false;
        }
        if(!Shape(A,Q))return false;
        if(Sky(Id))return true;
        double Actual;
        if(!this->FloorHit(Q,Actual)||FMath::Abs(Actual-Q.Z)>20.)return false;
        Q.Z=Actual;
        return true;
    }
};
}
