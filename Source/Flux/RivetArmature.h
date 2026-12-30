#pragma once
#include "RivetArmsMotion.h"

// Rigid implement and two-link arm kinematics. Angles are in Unreal degrees,
// local centimeters. FiringEvent is called only on real combat release.
namespace RivetArms
{
using SightlineMotion::ToDegrees;
inline constexpr bool Shooter(int T){return T==1||T==9||T==10||T==15||T==18||T==19;}
inline constexpr bool Pair(int T){return T==1||T==9||T==18;}
inline constexpr int Stock(int T){return T==2||T==7||T==15?0:T==1||T==10||T==19?2:1;}
inline constexpr int Barrel(int T)
{
    constexpr int Tips[]={31,64,34,52,32,49,39,47,39,46,43};
    const int I=RivetGuardMotion::Index(T);
    return I>=0?Tips[I]:0;
}
inline FJoint Sum(const FJoint& A,const FJoint& B){return {A.X+B.X,A.Y+B.Y,A.Z+B.Z};}
inline FJoint Difference(const FJoint& A,const FJoint& B){return {A.X-B.X,A.Y-B.Y,A.Z-B.Z};}
inline FJoint Times(const FJoint& A,float S){return {A.X*S,A.Y*S,A.Z*S};}
inline float Dot(const FJoint& A,const FJoint& B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
inline float Size(const FJoint& A){return std::sqrt(Dot(A,A));}
inline FJoint Unit(const FJoint& A){return Times(A,1.f/std::fmax(.0001f,Size(A)));}
inline FJoint Axis(const FJoint& Base,const FJoint& End,float Length,float Twist)
{
    const auto D=Difference(End,Base);
    const float Dist=std::fmax(.001f,Size(D));
    const float C=std::cos(Twist*ToRadians),S=std::sin(Twist*ToRadians);
    const float P=std::atan2(D.X*C+D.Y*S,-D.Z);
    const float R=-std::asin(Clamp((D.Y*C-D.X*S)/Dist,-1,1));
    return {Base.X,Base.Y,Base.Z,P*ToDegrees,Twist,R*ToDegrees,Dist/Length};
}
inline void CloseArm(const FJoint& Palm,FJoint& Arm,FJoint& Fore,float Side)
{
    // A second hydraulic stage is used only for a distant support grip. Arm
    // length is never modified. Bending the elbow down and out keeps its
    // hinge on this side of the rib cage at steep and near vertical angles.
    const auto To=Difference(Palm,Arm);
    const auto Dir=Unit(To);
    const float D=std::fmax(Size(To),.01f);
    const float ForeLength=std::fmax(34.f,D-28.35f);
    const float Span=Clamp((D*D+29*29-ForeLength*ForeLength)/(.0001f+2*D),-29,29);
    const float Rise=std::sqrt(Clamp(29*29-Span*Span,0,29*29));
    const FJoint Pole={-.68f,.82f*Side,-1.f};
    auto Normal=Difference(Pole,Times(Dir,Dot(Pole,Dir)));
    if(Size(Normal)<.04f)
    {
        const FJoint Across={0,Side,0};
        Normal=Difference(Across,Times(Dir,Dot(Across,Dir)));
    }
    const auto Elbow=Sum(Arm,Sum(Times(Dir,Span),Times(Unit(Normal),Rise)));
    Arm=Axis(Arm,Elbow,29,8.5f*Side);
    Fore=Axis(Elbow,Palm,34,-17.f*Side);
}
inline FJoint SimplePort(int Type)
{
    return At({31,0,-38,-12},float(Barrel(Type)),0,11);
}

struct FMount
{
    FJoint Palm{},Port{},Aim{1120,0,15};
    float Since=.36f;
    bool Armed=false,Fresh=false;
    void FiringEvent(){Since=0;Fresh=true;}
    void Travel(float Dt)
    {
        if(Fresh){Fresh=false;return;}
        Since=Clamp(Since+Dt,0,.36f);
    }
    float Pressure() const
    {
        return Since>=.3f?0.f:std::exp(-14.2f*Since)*std::cos(27.65f*Since)*Ease((.30f-Since)/.096f);
    }
    static float Shoulder(const FInput& I)
    {
        return I.Strike>0?Ease(I.Strike/.22f):Ease((I.Wind-.06f)*1.55f);
    }
    void Pose(const FInput& I,const FBody& B,bool Still,FJoint (&J)[12])
    {
        if(!Armed)return;
        const int T=I.Type;
        const bool Both=Pair(T);
        const float Kick=Pressure()*(Still?.34f:1.f);
        const float Force=T==18?1.29f:T==9?1.16f:T==15?.68f:T==1?1.f:.63f;
        if(!Shooter(T))
        {
            // Campaign rams and sabres retain their original reach, charge
            // and contact clocks. The short weapon seats on the knuckle axle.
            if(I.Tier==0)
            {
                const auto& Hand=J[11];
                Palm=At(Hand,0,0,-34*Hand.Stretch);
                Palm.Pitch=Hand.Pitch-90;
                Palm.Yaw=Hand.Yaw;
                Palm.Roll=Hand.Roll;
                Port=At(Palm,float(Barrel(T)),0,0);
            }
            else Port=At(J[3],0,0,-57-float(Barrel(T)));
            return;
        }
        const float Lift=Shoulder(I)*(1-Ease(6*I.Stun));
        const float Walk=I.Stride*(1-Lift);
        const float Free=(Still?0.f:1.f)*(1-Lift);
        const float Step=std::sin(I.Phase)*Walk;
        const float Breath=Free*std::sin(I.Clock*2.53f+.18f*I.Phase);
        const float Air=Ease(B.Air/36.f);
        const float Drop=Ease(I.Stun*5);
        const float Run=std::sin(I.Phase+.48f)*Walk;
        const float Jolt=Kick*Force;
        const float AimPitch=T==18?45.f:0.f;
        if(I.Tier)
        {
            auto& Arm=J[3];
            const auto V=Difference(Aim,Arm);
            const float Distance=std::fmax(1.f,Size(V));
            const float Yaw=Clamp(std::atan2(V.Y,V.X)*ToDegrees,-41,41);
            const float Elevation=std::atan2(V.Z,std::sqrt(V.X*V.X+V.Y*V.Y));
            const auto Tip=SimplePort(T);
            const float Up=Tip.Z*std::cos(-12*ToRadians)-Tip.X*std::sin(-12*ToRadians);
            const float Pitch=T==18?AimPitch:Clamp((Elevation-std::asin(Clamp(Up/Distance,-.62f,.62f)))*ToDegrees,-32,35);
            Arm.Pitch=Blend(-10-6*Step,12+Pitch,Lift)+6*Jolt-14*Drop;
            Arm.Yaw=Blend(-4+3*Run,Yaw,Lift);
            Arm.Roll=Blend(-6+2*Breath,0,Lift)-2*Jolt;
            Port=At(Arm,Tip.X,0,Tip.Z);
            return;
        }
        const float Yaw=Both?12.4f:2.1f;
        J[4].Yaw+=Yaw*(.65f+.35f*Lift);
        J[4].Pitch+=1.4f*Jolt;
        J[5].Pitch=Clamp(J[5].Pitch+.77f*Jolt,-14,13);
        J[5].Roll-=1.15f*Lift;
        for(int K=0;K<2;++K)
        {
            const float Side=K?1.f:-1.f;
            auto& A=J[2+K];
            const auto Seat=At(J[4],0,36*Side,53);
            A.X=Seat.X;A.Y=Seat.Y;A.Z=Seat.Z;
            if(!K&&!Both)
            {
                auto& H=J[10];
                const auto Elbow=At(A,0,0,-29);
                H.X=Elbow.X;H.Y=Elbow.Y;H.Z=Elbow.Z;
            }
        }
        const float Across=Both?13.25f:23.91f;
        const float Height=T==18?24.f:T==10?34.f:36.f;
        Palm={30+J[4].X+Lift*(Both?3.f:7.f)-6.3f*Jolt-1.6f*Step-3.2f*Air,
            Across+J[4].Y+4.2f*(1-Lift)+1.7f*Run+1.7f*B.Dodge,
            J[4].Z+Blend(Both?24.f:18.f,Height,Lift)-6.24f*Drop+Breath+1.12f*Step+1.75f*Jolt};
        // The bore sits 11cm above the grip. Solve the rail, not a ray from
        // the elbow. The strike drives the stock into the shoulder only after
        // the projectile consumed its exact visible socket for this frame.
        const auto V=Difference(Aim,Palm);
        const float Elevation=std::atan2(V.Z,std::sqrt(V.X*V.X+V.Y*V.Y));
        const float P=T==18?AimPitch:Clamp((Elevation-std::asin(Clamp(11/std::fmax(1.f,Size(V)),0,.7f)))*ToDegrees,-43,44);
        const float A=Clamp(std::atan2(V.Y,V.X)*ToDegrees,-39,39);
        Palm.Pitch=Blend((T==18?8.f:-18.f)-4.21f*Step+Breath*1.22f-12*Air,P,Lift)+Jolt*8-11*Drop;
        Palm.Yaw=Blend((Both?-16.f:-5.f)+Run*4.72f-7*B.Dodge,A,Lift)+Jolt*1.6f;
        Palm.Roll=Blend(-7+Step*3.75f-11.45f*B.Dodge,0,Lift)-2.35f*Jolt;
        // Limit hydraulic travel to a small sleeve extension for the hand
        // wrapped around the angled foregrip, including in a moving jump.
        for(int Pass=0;Pass<5;++Pass)
        {
            bool Clear=true;
            for(int K=Both?0:1;K<2;++K)
            {
                const auto Contact=K?Palm:At(Palm,15,-10,0);
                const auto D=Difference(Contact,J[2+K]);
                const float Length=Size(D);
                if(Length<=63.15f)continue;
                const auto Offset=Times(D,(Length-63.15f)/Length);
                Palm.X-=Offset.X;Palm.Y-=Offset.Y;Palm.Z-=Offset.Z;Clear=false;
            }
            if(Clear)break;
            if(Lift>.999f&&std::abs(Jolt)<.0001f)
            {
                const auto To=Difference(Aim,Palm);
                const float Up=std::atan2(To.Z,std::sqrt(To.X*To.X+To.Y*To.Y));
                if(T!=18)Palm.Pitch=Clamp((Up-std::asin(Clamp(11/std::fmax(1.f,Size(To)),0,.7f)))*ToDegrees,-43,44);
                Palm.Yaw=Clamp(std::atan2(To.Y,To.X)*ToDegrees,-39,39);
            }
        }
        CloseArm(Palm,J[3],J[11],1);
        if(Both)CloseArm(At(Palm,15,-10,0),J[2],J[10],-1);
        Port=At(Palm,float(Barrel(T)),0,11);
    }
};

inline FJoint Rest(const FJoint& Held,const FJoint& Wrist,float Fraction)
{
    auto Out=At(Wrist,0,0,-34*Wrist.Stretch);
    const float Down=Ease(Fraction/.56f);
    Out.Pitch=Blend(Held.Pitch,9.f,Down);
    Out.Yaw=Blend(Held.Yaw,54.f,Down);
    Out.Roll=Blend(Held.Roll,-3.f,Down);
    return Out;
}
}
