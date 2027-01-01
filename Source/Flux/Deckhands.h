#pragma once

#include "OperatorKinetics.h"

// The earlier crews ship Blender keyframes instead of the analytic skeleton.
// Apply the same inspection timings to those original tracks without changing
// the sample clock, joint names or meshes used in field and replay poses.
namespace Deckhands
{
using OperatorKinetics::V;
using OperatorKinetics::Q;
using OperatorKinetics::FFrame;
using OperatorKinetics::FPreview;
using OperatorKinetics::Joints;
using OperatorKinetics::Mix;
using OperatorKinetics::Ease;
using OperatorKinetics::Clamp;

constexpr int First=12,Count=10;
constexpr bool Accept(int Pilot){return Pilot>=First&&Pilot<First+Count;}
static_assert(Joints==18&&First+Count==OperatorKinetics::First);

struct FFraming
{
    double Across=336.,Lift=152.,Size=2.;
};

// Fit the full silhouette inside the gap between movie, selector and labels.
// Measurements use the hull of each complete performance. Framing depends on
// orbit and the smooth clip blend, never a single frame's moving extremities.
inline FFraming Frame(int Pilot,double Yaw,double Settle,double Zoom,double Action)
{
    if(!Accept(Pilot))return {};
    struct FMeasure{double Rest,Swing,Reach;};
    constexpr FMeasure Fits[]={
        {1.83,0.,0.}, {1.99,0.,0.}, {1.92,0.,0.}, {2.,0.,0.},
        {1.85,44.,.20}, {2.,44.,.04}, {1.98,44.,.30},
        {2.,27.,0.}, {1.82,27.,0.}, {2.,27.,0.}};
    static_assert(sizeof(Fits)/sizeof(*Fits)==Count);
    const auto& Fit=Fits[Pilot-First];
    const double Side=std::sin((Yaw+9.*Settle-15.)*OperatorKinetics::Rad);
    const double Base=Fit.Rest-.11*Settle+Action*(1.74-Fit.Rest-Fit.Reach*Side*Side);
    return {336.+Action*Fit.Swing*Side,
        52.+50.*Base-3.5*Settle-(56.+50.*Fit.Rest)*Zoom,Base+1.17*Fit.Rest*Zoom};
}

#include "DeckhandsSoles.inl"
static_assert(sizeof(Span)/sizeof(*Span)==Count*2+1);
static_assert(sizeof(Contact)/sizeof(*Contact)==Span[Count*2]);

inline double SupportZ(const FFrame& Pose,int Pilot,int Side)
{
    if(!Accept(Pilot)||(Side!=0&&Side!=1))return 0.;
    const int Index=2*(Pilot-First)+Side;
    const int Boot=Side==0?14:17;
    const V Down=Pose.Rotation(Boot).Inv().Transform({0.,0.,1.});
    double Depth=1000.;
    for(int K=Span[Index];K<Span[Index+1];++K)
    {
        const auto& P=Contact[K];
        const double H=P.X*Down.X+P.Y*Down.Y+P.Z*Down.Z;
        if(H<Depth)Depth=H;
    }
    return Pose.Point(Boot).Z+Depth;
}

inline double SoleZ(const FFrame& Pose,int Pilot)
{
    const double L=SupportZ(Pose,Pilot,0),R=SupportZ(Pose,Pilot,1);
    return L<R?L:R;
}

template<class Key>
inline Q UnitKey(const Key& D)
{
    const double X=D.QX,Y=D.QY,Z=D.QZ,W=D.QW;
    const double N=std::sqrt(X*X+Y*Y+Z*Z+W*W);
    return N>0.?Q{X/N,Y/N,Z/N,W/N}:Q{};
}

template<class Clip>
inline FFrame ReadPose(const Clip& C,double Seconds,const int* Parent)
{
    FFrame R{};
    if(!C.Data||!Parent||C.Frames<=0||!(C.Duration>0.)||!std::isfinite(Seconds))return R;
    const double Phase=std::fmod(Seconds<0.?0.:Seconds,C.Duration)*C.Frames/C.Duration;
    const int Index=int(Phase)<C.Frames?int(Phase):C.Frames-1;
    const double MixAmount=Phase-Index;
    const auto* A=C.Data+Index*Joints;
    const auto* B=C.Data+((Index+1)%C.Frames)*Joints;
    for(int J=0;J<Joints;++J)
    {
        const auto& From=A[J];
        const auto& To=B[J];
        const V Pos{From.X*.01,From.Y*.01,From.Z*.01};
        const V End{To.X*.01,To.Y*.01,To.Z*.01};
        R.Local[J]={Parent[J],Pos+(End-Pos)*MixAmount,Mix(UnitKey(From),UnitKey(To),MixAmount)};
    }
    return R;
}

inline double Magnitude(V D){return std::sqrt(D.X*D.X+D.Y*D.Y+D.Z*D.Z);}

// The instrument is a child of the palm. Interpolating two different local
// wrist frames can move it through the hand. Blend the clearance direction
// and length in stage space, then solve the local attachment after the arms.
inline void Between(FFrame& Idle,const FFrame& Active,double Blend,int Pilot)
{
    constexpr V Grip{0.,0.,-9.6};
    const V A=Idle.Rotation(4).Transform(Idle.Local[10].At-Grip);
    const V B=Active.Rotation(4).Transform(Active.Local[10].At-Grip);
    const V Ray=A+(B-A)*Blend;
    const double Distance=Magnitude(Ray);
    // Cairn's wide crawler clears the bracer as his hand tips rearward.
    const double Lift=Pilot==17?2.7*Blend:0.;
    const V Gap=Distance>.001?Ray*((Magnitude(A)*(1.-Blend)+Magnitude(B)*Blend+Lift)/Distance):A;
    // Continuous dials never reverse, even as the faster stride track fades
    // under an orbit or zoom. The crescent, crawler and bell tip into a cast.
    const Q Dial=Idle.Rotation(10);
    const Q Tool=Pilot==14||Pilot==17||Pilot==19?Mix(Dial,Active.Rotation(10),Blend):Dial;
    for(int J=0;J<Joints;++J)
    {
        if(J==10)continue;
        auto& Bone=Idle.Local[J];
        const auto& Key=Active.Local[J];
        Bone.At=Bone.At+(Key.At-Bone.At)*Blend;
        Bone.Rot=Mix(Bone.Rot,Key.Rot,Blend);
    }
    const Q Palm=Idle.Rotation(4).Inv();
    Idle.Local[10]={4,Grip+Palm.Transform(Gap),Palm*Tool};
}

template<class Clip>
inline FPreview Stage(int Pilot,double Clock,double Inspect,double Zoom,const Clip* Clips,const int* Parent)
{
    FPreview R;
    if(!Accept(Pilot)||!Clips||!Parent||!std::isfinite(Clock))return R;
    auto& Rig=R.Rig;
    Rig=ReadPose(Clips[0],Clock,Parent);
    Rig.Local[0].At.Z+=R.Floor-SoleZ(Rig,Pilot);
    if(!(Inspect>2.7)||!std::isfinite(Inspect)||!(Zoom<.72))return R;
    const double T=std::fmod(Inspect,13.);
    const int Move=T>=7.8?1:2;
    const auto& Track=Clips[Move];
    const double Local=T-(Move==1?7.8:2.7);
    const double End=Track.Duration*(Move==1?3.:1.);
    constexpr double Fade=.39;
    if(Local<=0.||Local>=End+2.*Fade)return R;
    R.Act=Ease(Local/Fade)*Ease((End+2.*Fade-Local)/Fade)*(1.-Ease(Zoom/.72));
    R.Motion=Move;
    FFrame MotionRig=ReadPose(Track,Clamp(0.,End,Local-Fade),Parent);
    // Keep the actual leap in a sprint. Remove sub-millimetre keyframe
    // penetration on the stance leg, including Juno's roller wheels.
    const double Rise=Move==1?SoleZ(MotionRig,Pilot):0.;
    MotionRig.Local[0].At.Z+=R.Floor;
    if(Pilot==14&&Move==1)
    {
        // Kora carries the elbows wide of the raised lamellar guards.
        for(int Side:{-1,1})
        {
            auto& Arm=MotionRig.Local[Side<0?2:5].Rot;
            Arm=OperatorKinetics::Euler(8.4*Side,0.,0.)*Arm;
        }
    }
    Between(Rig,MotionRig,R.Act,Pilot);
    Rig.Local[0].At.Z+=R.Floor+(Rise>0.?Rise*R.Act:0.)-SoleZ(Rig,Pilot);
    return R;
}
}
