#pragma once
#include "BattalionMotion.h"
#include "ImpactContacts.h"

// Measurements are in local centimeters. +X faces the opponent. The shared
// pivot is 85 cm above the supporting plane. Pose never writes to a live target.
namespace ImpactMotion
{
using SightlineMotion::At;
using SightlineMotion::FJoint;
using SightlineMotion::Clamp;
using SightlineMotion::Ease;
using SightlineMotion::ToRadians;
using SightlineMotion::ToDegrees;
inline constexpr int Role(int Type)
{
    return Type>=0&&Type<=2 ? Type : BattalionMotion::Supports(Type)?3+BattalionMotion::Index(Type):-1;
}
inline bool Heavy(int Type){return Type==2||Type==7||Type==15;}
inline float Mix(float A,float B,float T){return A+T*(B-A);}
inline float Stage(float T,float A,float B){return Ease((T-A)/(B-A));}

// One bounded recovery per actor. Multiple hits in the same frame share an
// onset. There is no impulse queue and no change to Flash or stun lifetime.
struct FResponse
{
    float Age=1,Start=0,Peak=0;
    static constexpr float Length=.19f;
    float Read()const
    {
        if(Age>=Length)return 0;
        if(Age<.05f)return Mix(Start,Peak,Age/.05f);
        return Peak*(Length-Age)/.14f;
    }
    void Catch(float Fraction,bool Critical,bool Armored,bool Motion)
    {
        float Amount=Clamp(.53f+.85f*Fraction+(Critical?.18f:0.f),.54f,1.f);
        if(Armored)Amount*=.86f;
        if(!Motion)Amount*=.45f;
        if(Age==0){if(Amount>Peak)Peak=Amount;return;}
        Start=Read();
        Peak=Start>Amount?Start:Amount;
        Age=0;
    }
    void Step(float Dt,bool Protected)
    {
        if(Age>=Length)return;
        Age=Protected?1.f:Age+Dt;
    }
    bool Active()const{return Age<Length;}
};

struct FStart
{
    FJoint J[12]{};
    int Type=0,Tier=0;
    bool Compact=false,Calm=false,Hard=false;
    float Side=1;
    bool Pursuit=false,Razor=false,Held=false;
};
// A ramp is never steeper than 30%. Reject vertical discontinuities instead
// of tilting toward the floor underneath a gallery. At a convex ramp foot
// support both ends; at a crest remain on top of the middle of the span.
struct FFloorFit
{
    float X=0,Y=0,Raise=0;
};
inline FFloorFit Fit(float Radius,float West,float East,float South,float North)
{
    FFloorFit Out;
    auto Axis=[&](float A,float B)
    {
        const float Limit=.301f*Radius;
        if(std::abs(A)>Limit)A=0;
        if(std::abs(B)>Limit)B=0;
        const float Lift=.5f*(A+B);
        if(Lift>Out.Raise)Out.Raise=Lift;
        if(Lift<-.001f)
        {
            // Stay tangent on the crest. The chord cuts through its top.
            if(std::abs(A)<.001f||std::abs(B)<.001f)return 0.f;
            return (A<B?-A:B)/Radius;
        }
        return (B-A)/(2*Radius);
    };
    Out.X=Axis(West,East);
    Out.Y=Axis(South,North);
    return Out;
}

inline float Duration(int Type)
{
    return Heavy(Type)?.65f:(Type==1||Type==9||Type==10)?.53f:.58f;
}
inline void PairLeg(const FStart& Src,FJoint (&J)[12],int I,float Drop,float Slide,float Plant)
{
    const float S=I?1.f:-1.f;
    const FJoint& Root=J[4];
    const auto& A=Src.J[I];
    FJoint& Hip=J[I];
    Hip={Root.X+(A.X-Src.J[4].X)*(1-Slide),S*17,Root.Z+(A.Z-Src.J[4].Z)*(1-Drop)};
    if(Src.Tier==0)
    {
        // Projected two-link closure. Keep the foot flat through the weight
        // transfer and let the heel slide out as the pelvis comes to rest.
        const auto& Old=Src.J[8+I];
        FJoint& Foot=J[8+I];
        Foot={Mix(Old.X,Src.Compact?25.f:46.f+S*Src.Side*12,Slide),
              Mix(Old.Y,S*(Src.Compact?22.f:31.f),Slide),Mix(Old.Z,-75,Plant),
              Old.Pitch*(1-Plant),Mix(Old.Yaw,S*(Src.Compact?15.f:26.f),Slide),Old.Roll*(1-Plant)};
        const float Dy=Foot.Y-Hip.Y,DX=Foot.X-Hip.X,DZ=Hip.Z-Foot.Z;
        const float Roll=-std::asin(Clamp(Dy/82.f,-.97f,.97f));
        const float L1=40*std::cos(Roll),L2=42*std::cos(Roll);
        const float D=std::sqrt(DX*DX+DZ*DZ+.0001f);
        const float Axis=std::atan2(DX,DZ);
        Hip.Pitch=(Axis+std::acos(Clamp((L1*L1+D*D-L2*L2)/(2*L1*D),-1,1)))*ToDegrees;
        Hip.Roll=Roll*ToDegrees;
        auto& Knee=J[6+I];
        Knee=At(Hip,0,0,-40);
        Knee.Pitch=(Axis-std::acos(Clamp((L2*L2+D*D-L1*L1)/(2*L2*D),-1,1)))*ToDegrees;
        Knee.Roll=Hip.Roll;
    }
}
inline void RigidLeg(const FStart& Src,FJoint& Hip,int I,float Drop,float Plant,float End)
{
    // Middle/distant rigs have one rigid leg with a heel 12 cm behind the
    // ankle. Use a bounded arc while maintaining the original boot scale.
    const auto& A=Src.J[I];
    const float Turn=std::sqrt(Clamp(Drop,0,1));
    Hip.Pitch=Mix(A.Pitch,End,Turn);
    Hip.Roll=A.Roll*(1-Plant);
    const float R=Hip.Roll*ToRadians;
    // Limit the heel swing as the leg straightens. The goal is the
    // largest angle at which a 103% leg still contacts the plane.
    const float Reach=87.55f*std::cos(R);
    const float Limit=(std::atan2(12.f,Reach)+std::acos(Clamp((85+Hip.Z)/std::sqrt(Reach*Reach+144.f),0,1)))*ToDegrees;
    if(Hip.Pitch>Limit)Hip.Pitch=Mix(Hip.Pitch,Limit,Plant);
    const float P=Hip.Pitch*ToRadians;
    const bool Slim=Src.Type==1||Src.Type==10||Src.Type==19;
    const float Edge=P>=0?-12.f:Heavy(Src.Type)?29.f:Slim?19.f:23.f;
    const float Half=Heavy(Src.Type)?13.5f:Slim?9.5f:10.5f;
    const float Leg=(85+Hip.Z+Edge*std::sin(P)-Half*std::abs(std::sin(R))*std::cos(P))/(85*std::cos(R)*std::cos(P));
    Hip.Stretch=Clamp(Mix(A.Stretch,Leg,Plant),.65f,Clamp(Leg,.65f,1.2f));
}
inline void Pose(const FStart& Src,float Age,FJoint (&J)[12])
{
    const int RoleId=Role(Src.Type);
    if(RoleId<0||Src.Tier<0||Src.Tier>2)return;
    if(Age<=0){
        for(int I=0;I<(Src.Tier==0?12:5);++I)J[I]=Src.J[I];
        return;
    }
    // Fit the longer pressure rams to the same ground plane. Retain the
    // stock solution on legacy/fallback actors. See Art/PursuitLand.py.
    static constexpr FSet Pistons[2][3]={
        {{88,31,59.25f,92.25f,59.25f,91.5f,0},{88,31,55.5f,0,55.25f,0,77.25f},{88,31,55.5f,0,55.25f,0,77.25f}},
        {{-39,39,25.25f,33.25f,25.25f,22.5f,0},{-39,39,7,0,6.25f,0,71.5f},{-39,39,7,0,6.25f,0,71.5f}}
    };
    // Razor packs a second regulator behind the spine. Keep both blades
    // outside the support plane when folding from an airborne interruption.
    static constexpr FSet Sabres[2][3]={
        {{88,42,59.25f,71.25f,59.25f,71.f,0},{88,42,55.5f,0,55.25f,0,77.25f},{88,42,55.5f,0,55.25f,0,77.25f}},
        {{-39,39,25.25f,41.75f,25.25f,37.f,0},{-39,39,7,0,6.25f,0,71.5f},{-39,39,7,0,6.25f,0,71.5f}}
    };
    const auto& Land=Src.Razor?Sabres[Src.Compact?1:0][Src.Tier]:
        (Src.Pursuit&&Src.Type==0)?Pistons[Src.Compact?1:0][Src.Tier]:
        Contacts[Src.Compact?1:0][Src.Tier][RoleId];
    const float T=Clamp(Age/Duration(Src.Type),0.f,1.f);
    const float Motion=Src.Calm?0.f:1.f;
    const float L=Clamp((T-.06f)/.57f,0.f,1.f);
    const float Down=L*L*(2.5f-1.5f*L);
    const float Contact=Clamp((T-.63f)/.37f,0,1);
    const float Bounce=6.75f*Contact*(1-Contact)*(1-Contact)*Motion;
    const float Hit=Stage(T,0,.14f)*(1-Stage(T,.14f,.43f))*Motion;
    const float Main=Stage(T,.08f,.76f);
    const float Plant=Stage(T,0,.31f),Slide=Stage(T,.10f,.74f);
    const float Hand=Stage(T,.04f,.56f);
    const float Swing=Src.Side;
    auto& Chest=J[4];
    const auto& Old=Src.J[4];
    const float Kick=Src.Hard?10.f:6.f;
    Chest={Mix(Old.X,Src.Compact?-4.f:-9.f,Down)-Hit*2,0,
        Mix(Old.Z,Land.Height-85,Down)+Bounce*2.1f,
        Mix(Old.Pitch,Land.Pitch,Main)+Kick*Hit,
        Mix(Old.Yaw,Swing*(Src.Compact?2.f:6.f),Main),
        Mix(Old.Roll,Swing*4,Main)+Swing*Hit*3};
    if(Src.Tier==0)
    {
        const FJoint& Mask=Src.J[5];
        const auto Base=At(Old,1,0,67);
        const auto Socket=At(Chest,1,0,67);
        const float Follow=Stage(T,.08f,.83f);
        J[5]={Socket.X+(Mask.X-Base.X)*(1-Follow),Socket.Y+(Mask.Y-Base.Y)*(1-Follow),
              Socket.Z+(Mask.Z-Base.Z)*(1-Follow),
              Mix(Mask.Pitch,Land.Pitch-9.f,Follow)+Hit*Kick*1.6f,
              Mix(Mask.Yaw,-Swing*11,Follow),Mix(Mask.Roll,Swing*7,Follow)};
    }
    for(int I=0;I<2;++I)
    {
        const float S=I?1.f:-1.f;
        const bool Lead=S==Swing;
        PairLeg(Src,J,I,Down,Slide,Plant);
        if(Src.Tier!=0)RigidLeg(Src,J[I],I,Down,Plant,Land.Leg);
        // The shoulder is a fixed point on the folding shell. The elbow
        // leads the hand. A small turn on contact lets the wrist roll out.
        const auto& A=Src.J[2+I];
        auto& Arm=J[2+I];
        Arm=At(Chest,0,S*(Src.Razor?39.f:36.f),53);
        Arm.Pitch=Mix(A.Pitch,Lead?Land.ArmA:Land.ArmB,Hand)+Hit*(Lead?7:4);
        if(Src.Held&&I==1&&Src.Tier&&(Src.Type==0||Src.Type==2||Src.Type==7||Src.Type==16))
        {
            const float Clear=Src.Razor||Src.Type==16?67.f:Src.Type==7&&Src.Tier==1?72.f:
                Src.Type==0?76.75f:77.25f;
            Arm.Pitch=Mix(Arm.Pitch,Clear,Stage(T,.025f,.42f));
        }
        Arm.Roll=Mix(A.Roll,-S*(Src.Tier?16.f:18.f),Hand);
        Arm.Yaw=Mix(A.Yaw,S*(Lead?27.f:20.f),Hand);
        if(Src.Tier==0)
        {
            const auto& G=Src.J[10+I];
            auto& Wrist=J[10+I];
            Wrist=At(Arm,0,0,-29);
            Wrist.Pitch=Mix(G.Pitch,Lead?Land.GripA:Land.GripB,Stage(T,.09f,.61f))+Hit*3;
            Wrist.Roll=Mix(G.Roll,-S*6,Hand);
            Wrist.Stretch=Mix(G.Stretch,1.f,Hand);
            if(Src.Held&&I==1&&(Src.Type==15||Src.Type==19))Wrist.Pitch+=8.f*Hand;
            Wrist.Yaw=Mix(G.Yaw,S*(Lead?32.f:26.f),Hand)+S*Bounce*6;
        }
    }
}
}
