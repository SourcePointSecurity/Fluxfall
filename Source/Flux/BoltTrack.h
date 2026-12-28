#pragma once
#include <cmath>

// Hostile rounds use the original open, upright hit volume in centimetres.
// Time is a fraction of the SAME frame segment for both moving points.
namespace BoltTrack
{
inline constexpr double Radius=55., HalfHeight=93.;
inline bool Continuous(double DistanceSquared,double Seconds)
{
    // Include a 3550 cm/s burst plus correction slack. A discontinuous move
    // starts a new track at the destination, never across the intervening map.
    const double Bound=16.+3900.*Seconds;
    return Seconds>0.&&DistanceSquared<=Bound*Bound;
}

// X,Y,Z = bolt minus pawn at frame start. DX,DY,DZ = relative travel.
// Only times before the first blocking surface are eligible. A point already
// inside is an immediate hit unless the segment itself starts blocked.
inline double Entry(double X,double Y,double Z,double DX,double DY,double DZ,double Limit=1.)
{
    if(!(Limit>0.))return -1.;
    double Lo=0.,Hi=Limit<1.?Limit:1.;
    const double R2=Radius*Radius;
    const double C=X*X+Y*Y-R2;
    if(C<0.&&std::abs(Z)<HalfHeight)return 0.;
    const double A=DX*DX+DY*DY;
    if(A<1.e-20)
    {
        if(C>=0.)return -1.;
    }
    else
    {
        const double B=X*DX+Y*DY;
        if(C>=0.&&B>=0.)return -1.;
        // Reject the common case while the segment is still approaching.
        if(-B>=A*Hi&&C+Hi*(2.*B+Hi*A)>=0.)return -1.;
        const double Cross=X*DY-Y*DX;
        const double Disc=R2*A-Cross*Cross;
        // Treat roundoff in the cross product at exact tangency as a miss.
        if(Disc<=1.e-13*R2*A)return -1.;
        const double Root=std::sqrt(Disc);
        const double Near=(-B-Root)/A,Far=(-B+Root)/A;
        if(Near>Lo)Lo=Near;
        if(Far<Hi)Hi=Far;
    }
    // Make zero travel explicit even for inlined horizontal shots under /fp:fast.
    if(DZ==0.||std::abs(DZ)<1.e-10)
    {
        if(std::abs(Z)>=HalfHeight)return -1.;
    }
    else
    {
        const double Face=DZ>0.?HalfHeight:-HalfHeight;
        const double Travel=DZ==0.?1.:DZ;
        const double Near=(-Face-Z)/Travel,Far=(Face-Z)/Travel;
        if(Near>Lo)Lo=Near;
        if(Far<Hi)Hi=Far;
    }
    return Lo<Hi?Lo:-1.;
}
}
