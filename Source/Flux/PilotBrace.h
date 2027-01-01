#pragma once
#include "OperatorKinetics.h"

// World-space grip solver. The gun stays rigid. The shoulder sockets and the
// two palms describe the set of translations at which both elbows can bend.
// Same centimetres as the Blender suit, first-person gloves and workshop.
namespace PilotBrace
{
using OperatorKinetics::V;
using OperatorKinetics::Q;
using OperatorKinetics::Ease;
using OperatorKinetics::Rise;
using OperatorKinetics::Clamp;
constexpr double Scale=.85, Limit=46.2;
inline double Dot(V A,V B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
inline double Length(V A){return std::sqrt(Dot(A,A));}
inline V Blend(V A,V B,double F){return A+(B-A)*F;}
inline Q Rot(double Pitch,double Yaw,double Roll){return OperatorKinetics::Euler(-Roll,-Pitch,Yaw);}
struct FControls
{
    double Pitch=0.,Aim=0.,Duck=0.,Run=0.,Sway=0.,Kick=0.,Reload=0.,Cast=0.,Watch=0.,Shield=0.,Tilt=0.;
};
struct FContacts
{
    V Rest,Trigger,Feed;
    bool Pair=false,Upright=false;
};
// Provided by the production hand table in HandRig.cpp.
FContacts Family(int Model);
struct FHold
{
    Q Barrel,Left,Right;
    V Grip,L,R;
    V Front,Back;
    double Draw=0.;
};

// The closest point in two overlapping reach spheres lies on a single
// surface, or on the circle where the two surfaces intersect. Projecting
// directly along the shooting axis can fold the opposite elbow inside out.
inline V Meet(V Desired,V A,V B)
{
    const double L=Length(Desired-A),R=Length(Desired-B);
    if(L<=Limit&&R<=Limit)return Desired;
    const V Outer=L>R?A:B;
    const V Other=L>R?B:A;
    const V First=Outer+(Desired-Outer)*(Limit/(L>R?L:R));
    if(Length(First-Other)<=Limit)return First;
    const V Mid=(A+B)*.5, Offset=Desired-Mid;
    const double D=Length(B-A);
    if(D<.000001)return First;
    const V Normal=(B-A)*(1./D);
    const V Radial=Offset-Normal*Dot(Offset,Normal);
    const double Size=Length(Radial);
    const double Radius=std::sqrt(Clamp(0.,Limit*Limit,Limit*Limit-.25*D*D));
    return Mid+Radial*(Size>1.e-8?Radius/Size:1.);
}
inline double Turn(const FControls& C)
{
    return 23.+5.*C.Aim+3.*C.Sway-14.*C.Shield-6.*C.Cast;
}
inline FHold Hold(const FControls& C,const FContacts& A,Q Torso)
{
    // Chest-local origin, body-space directions. Arm lengths are independent
    // of weapon type. Hand pivots are at the wrist with curled pads below -Z.
    const double Ready=Clamp(0.,1.,C.Aim+(1.-C.Aim)*C.Watch);
    const double EaseOff=1.-Ready;
    const double Drop=Rise(.04,.36,.9,C.Reload);
    const double Take=Ease((C.Reload-.035)/.20)*Ease((.9-C.Reload)/.21);
    const double Out=Rise(.23,.46,.69,C.Reload);
    const double Cover=Ease(C.Shield);
    const double Arc=Ease(C.Cast)*(1.-Take);
    const double Long=A.Pair?0.:1.;
    const double Rest=EaseOff*(.27+.73*C.Run);
    const double Lift=Clamp(-70.,72.,C.Pitch*(.79+.21*Ready)-15.*Rest-4.*EaseOff-15.*Arc+13.*Drop+3.7*C.Kick);
    FHold B;
    B.Barrel=Rot(Lift*(1.-Cover)+Cover*26.,(-8.-12.*Rest)*EaseOff+1.6*C.Sway+7.*Arc-11.*Drop-57.*Cover,
                 26.*Drop+6.*C.Run*EaseOff+16.*Cover-10.*Arc-1.7*C.Kick);
    const V StartL=Torso.Transform({0,-27.,-13.}),StartR=Torso.Transform({0,27.,-13.});
    // Seat the trigger behind the curled fingers. A sidearm brings both
    // hands together. Long weapons retain their authored foregrip station.
    B.Front=V{A.Rest.X+(A.Pair?4.35:2.3),A.Pair?-3.7:-2.5,A.Rest.Z+(A.Upright?-1.1:1.8)};
    B.Back=V{A.Trigger.X+5.5,2.55,A.Trigger.Z+1.45};
    const V Load=A.Feed+V{-3.*Out,-4.-3.7*Drop,-15.*Out};
    B.Front=Blend(B.Front,Load,Take)+V{0,-4.*Take*(1.-Take)*3.,-6.*Take*(1.-Take)};
    const Q L=Rot((A.Upright?32.:A.Pair?40.:69.)*(1.-Take)+37.*Take,3.,-24.-18.*Take);
    const Q R=Rot(41.,-5.,26.);
    B.Right=B.Barrel*R;
    B.Left=B.Barrel*L;
    const V Pad{0,0,-8.7};
    const V OffsetL=B.Barrel.Transform(B.Front*Scale)-B.Left.Transform(Pad);
    const V OffsetR=B.Barrel.Transform(B.Back*Scale)-B.Right.Transform(Pad);
    const V Seat=Torso.Transform({-1.,15.5,-10.5});
    const V Desired=Seat+B.Barrel.Transform({35.5-10.*Long-3.9*C.Kick-7.*Cover,
        -3.-1.6*Ready-5.4*Drop,4.4*Ready-5.*Rest-7.*Cover-3.5*Drop});
    // Keep the support hand in front of its socket even when the rifle
    // rolls close to the chest to clear a wall during a magazine change.
    const V A0=StartL-OffsetL,B0=StartR-OffsetR;
    B.Grip=Meet(Desired,A0,B0);
    const V Arm=B.Grip-A0;
    const double Span=Length(Arm);
    if(Span<19.)
    {
        const V Axis=B0-A0;
        const double Depth=Length(Axis);
        const V Dir=Depth>14.?Axis*(1./Depth):V{1.,0.,0.};
        const double Short=Clamp(0.,32.,14.-Dot(Arm,Dir));
        B.Grip=B.Grip+Dir*(Short*Ease((19.-Span)/7.));
    }
    B.Draw=Length(B.Grip-Desired);
    B.R=B.Grip+OffsetR;
    B.L=Blend(B.Grip+OffsetL,Torso.Transform({39.,-23.,1.5}),Arc);
    if(Arc>0.)
    {
        const Q Open=Rot(69.+.35*C.Pitch,-17.,-52.);
        Q End=Open;
        const double K=B.Left.X*Open.X+B.Left.Y*Open.Y+B.Left.Z*Open.Z+B.Left.W*Open.W;
        if(K<0.)End={-End.X,-End.Y,-End.Z,-End.W};
        const double Low=1.-Arc;
        Q Mixed{B.Left.X*Low+End.X*Arc,B.Left.Y*Low+End.Y*Arc,B.Left.Z*Low+End.Z*Arc,B.Left.W*Low+End.W*Arc};
        const double Inv=1./std::sqrt(Mixed.X*Mixed.X+Mixed.Y*Mixed.Y+Mixed.Z*Mixed.Z+Mixed.W*Mixed.W);
        B.Left={Mixed.X*Inv,Mixed.Y*Inv,Mixed.Z*Inv,Mixed.W*Inv};
    }
    return B;
}
}
