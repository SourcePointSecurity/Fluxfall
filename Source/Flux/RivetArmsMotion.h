#pragma once
#include "RivetGuardMotion.h"
#include "RailSoles.h"

// Pose data shared with foot troop navigation. Distances are in world cm.
// The navigator alone owns the jump arc and its collision response.
namespace RivetArms
{
using SightlineMotion::At;
using SightlineMotion::Clamp;
using SightlineMotion::Ease;
using SightlineMotion::FInput;
using SightlineMotion::FJoint;
using SightlineMotion::ToRadians;
constexpr float Cycle=6.28318531f;
inline float Blend(float A,float B,float W){return A+(B-A)*W;}

struct FPlant
{
    float X=0,Y=0,Yaw=0,Phase=1;
    bool Held=false;
    // Positions are in the current local frame. Transport last frame's toe
    // through the inverse heading and displacement to preserve a planted sole
    // during acceleration, braking or a lateral change of heading.
    void Track(float P,float Duty,float Dx,float Dy,float Turn,float Ax,float Ay,float Twist)
    {
        if(P<Duty)
        {
            if(Held&&P>=Phase)
            {
                const float C=std::cos(Turn*ToRadians),S=std::sin(Turn*ToRadians);
                const float OldX=X;
                X=C*X+S*Y-Dx;
                Y=C*Y-S*OldX-Dy;
                Yaw-=Turn;
            }
            else
            {
                X=Ax;Y=Ay;Yaw=Twist;
            }
            Held=true;
        }
        else if(Held)
        {
            // Leave the ground over the first part of swing. Never retain
            // a boot through the return stroke, even on a long hitch.
            const float Release=Ease((P-Duty)/.115f);
            X=Blend(X,Ax,Release);Y=Blend(Y,Ay,Release);Yaw=Blend(Yaw,Twist,Release);
            if(Release>=1)Held=false;
        }
        Phase=P;
    }
};

struct FBody
{
    // Air is lift over the current nav deck. At zero height, a positive Climb
    // indicates the short compression before takeoff. Land decays from one;
    // Dodge is signed lateral intensity, positive toward the right.
    float Air=0,Climb=0,Land=0,Dodge=0;
    float Brace=0,Forward=0,Across=0,Turn=0;
    FPlant Foot[2]{};

    void Observe(const StudioMotion::FStride& G,float X,float Y,float Heading,float Dt,
        bool Close,bool Heavy,bool Moving,bool Still,float Strafe)
    {
        if(!(Dt>0))return;
        const float D=std::sqrt(X*X+Y*Y);
        const bool Cut=D>1000.f*Dt||std::abs(Heading)>42||Dt>.1f;
        const float A=1-std::exp(-Dt*13);
        const bool Travel=D>Dt*3&&Moving&&!Cut;
        const float Scale=Travel?1.f/D:0.f;
        Forward=Blend(Forward,X*Scale,A);
        Across=Blend(Across,Y*Scale,A);
        Turn=Blend(Turn,Cut?0.f:Clamp(Heading/(Dt*285.f),-1.f,1.f),A);
        if(Cut){Forward=Across=Turn=0;}
        Brace=Air<=0&&Climb>0?Clamp(Brace+Dt/.11f,0,1):Clamp(Brace-Dt/.078f,0,1);
        for(int K=0;K<2;++K)
        {
            auto& Lock=Foot[K];
            if(!Close||!Moving||Still||Cut||G.Blend<.18f||Air>0||Land>0||
               Brace>0||std::abs(Dodge)>.015f||!Travel)
            {Lock.Held=false;continue;}
            const float S=K?1.f:-1.f;
            float Dx=0,Dy=0,U=0,Lift=0,Toe=0;
            G.Endpoint(S,Heavy,Dx,Dy,U,Lift,Toe);
            const float Phase=G.Phase+(K?.5f:0.f);
            Lock.Track(Phase>=1?Phase-1:Phase,G.Stance,X,Y,Heading,Dx,S*17+Dy,S*4+Strafe*7);
        }
    }

    void Pose(const FInput& I,const StudioMotion::FStride& G,bool Still,bool Locked,
        FJoint (&J)[12]) const
    {
        if(RivetGuardMotion::Index(I.Type)<0)return;
        const bool Close=I.Tier==0,Heavy=ImpactMotion::Heavy(I.Type);
        const float Rise=Ease(Air/25.f);
        const float Launch=Ease(Brace)*(1-Rise);
        const float Compress=Ease(Land)*(1-Rise);
        const float Coil=Clamp(Launch+Compress,0,1);
        const float ClimbBlend=Ease(.5f+Climb/815.f);
        const float Tuck=Rise*(.74f+.26f*ClimbBlend);
        const float Sign=Dodge>=0?1.f:-1.f;
        const float Slide=Clamp(std::abs(Dodge),0,1);
        const float Drift=Sign*Slide;
        const float Free=(!Still&&!Locked)?(1-Clamp(Coil+Rise+Slide,0,1)):0.f;
        const float Walk=Free*Ease((G.Blend-.06f)*1.11f);
        const float Unloaded=(Still?.48f:1.f)*(Heavy?.79f:1.f);
        if(Coil+Rise+Slide<.0001f&&Walk<=.0001f&&Free*std::abs(Turn)<.0001f)return;
        const float P=Cycle*(G.Phase-.5f*G.Stance);
        const float Support=-std::cos(P)*Walk;
        const float Spin=std::sin(P)*Walk;
        const float Load=Spin*Spin;
        const float Pivot=Free*Turn;
        const float Side=Support+Across*Walk;
        const float Drop=(7.7f*Coil+2.7f*Slide+1.4f*Rise+1.18f*Load)*Unloaded;
        const float Twist=(5.2f*Spin*Forward-3.4f*Support*Across+4.8f*Pivot-6.f*Drift)*Unloaded;
        const float Shift=(1.91f*Side+4.86f*Drift)*Unloaded;
        const float Lunge=(1.31f*Forward*Walk-2.6f*Launch+1.42f*Compress)*Unloaded;
        const float Lean=(-4.3f*Coil-3.91f*Tuck-1.84f*Walk*Forward)*Unloaded;
        const float Roll=(6.9f*Drift+1.4f*Support+2.75f*Across*Walk+1.52f*Pivot)*Unloaded;
        auto& Chest=J[4];
        Chest.Y+=Close?Shift:Shift*.41f;
        Chest.X+=Lunge;
        Chest.Z-=Close?Drop:Drop*.72f;
        Chest.Pitch+=Close?Lean:Lean*.42f;
        Chest.Roll+=Close?Roll:Roll*.46f;
        Chest.Yaw+=Twist;
        if(Close)
        {
            auto& Head=J[5];
            // Keep the lens inside the original tier-independent critical zone.
            Head.X=Clamp(Head.X+.33f*Lunge,-4.f,2.2f);
            Head.Y=Clamp(Head.Y+.27f*Shift,-3.9f,3.9f);
            Head.Z=Clamp(Head.Z-.68f*Drop,60.5f,69.f);
            Head.Yaw+=2.31f*Pivot-1.18f*Spin+.72f*Drift;
            Head.Pitch=Clamp(Head.Pitch-.33f*Lean+2.54f*Rise*(1-2*ClimbBlend),-14,13);
            Head.Roll+=.26f*Roll;
        }
        else
        {
            // The helmet is baked into the torso at distance. Correct a few
            // cm of lean when a large lateral bank would take the optics off
            // their original critical sample.
            const auto Eye=At(Chest,19,0,79);
            const float Z=Eye.Z-79;
            const float Room=26.f*26.f-Eye.Y*Eye.Y-Z*Z;
            if(Eye.X*Eye.X>Room)Chest.X-=Clamp(Eye.X-std::sqrt(Clamp(Room,144,676)),0.f,6.f);
        }
        for(int K=0;K<2;++K)
        {
            const float S=K?1.f:-1.f;
            const float Lead=S*(std::abs(Dodge)>.01f?Sign:I.Alternation);
            auto& Hip=J[K];
            const float ArmSpan=I.Type==4?39.f:36.f;
            auto& Arm=J[2+K];
            const auto Mount=At(Chest,0,ArmSpan*S,53);
            Arm.X=Mount.X;Arm.Y=Mount.Y;Arm.Z=Mount.Z;
            Arm.Pitch+=(-3.4f*Spin*S-19.f*Launch-15.f*Rise*Lead+6.7f*Compress+
                4.8f*Drift*S)*Unloaded;
            Arm.Yaw+=.73f*Twist;
            Arm.Roll-=S*(9.6f*Rise+6.1f*Slide+1.7f*Coil)*Unloaded;
            if(Close)
            {
                auto& Wrist=J[10+K];
                const auto Elbow=At(Arm,0,0,-29);
                Wrist.X=Elbow.X;Wrist.Y=Elbow.Y;Wrist.Z=Elbow.Z;
                Wrist.Yaw+=.48f*Twist;
                Wrist.Pitch+=(-4.22f*Spin*S-10.f*Launch+8.4f*Rise*(1-Lead)-3.65f*Compress)*Unloaded;
                Wrist.Roll+=S*(5.5f*Rise+3.72f*Drift)*Unloaded;
                auto& Sole=J[8+K];
                Hip.X+=Lunge+S*Twist*.16f;
                Hip.Y+=Shift;
                Hip.Z+=.43f*S*Support-Drop;
                const auto& Bind=Foot[K];
                if(Bind.Held&&Free>.999f)
                {
                    // Limit only the outlying contacts of a very sharp turn.
                    Sole.X=Clamp(Bind.X,-33.f,33.f);
                    Sole.Y=S*Clamp(S*Bind.Y,12.f,42.f);
                    Sole.Yaw+=Clamp(Bind.Yaw-Sole.Yaw,-16.f,16.f);
                }
                if(Rise+Slide+Coil>.00001f)
                {
                    const float Gather=Clamp(Rise+Slide+Coil,0,1);
                    Sole.X=Blend(Sole.X,19.f*Lead*Tuck+S*(2.8f*Slide+5.5f*Coil),Gather);
                    Sole.Y=Blend(Sole.Y,S*(17+2.2f*Tuck+6.6f*Slide+3.7f*Coil)+Drift*3.1f,Gather);
                    const float Lift=(22+14*Lead)*Tuck+3.5f*Slide*(1-Lead);
                    Sole.Z=Blend(Sole.Z,-75.f+Lift*Unloaded,Gather);
                    Sole.Pitch=Blend(Sole.Pitch,(-17+8*Lead)*Tuck*Unloaded,Gather);
                    Sole.Yaw=Blend(Sole.Yaw,S*(6.7f+7.15f*Coil)+13.f*Drift,Gather);
                }
                RailSoles::Close(Hip,J[6+K],Sole);
            }
            else
            {
                // Rigid distant legs keep the same floor contact while hips
                // compress. An airborne leg is free to shorten and trail.
                Hip.Z-=.72f*Drop;
                Hip.Stretch=Clamp(Hip.Stretch-.72f*Drop/85.f-.096f*Tuck*Unloaded,.68f,1.2f);
                Hip.Pitch+=11.f*Lead*Tuck*Unloaded;
                Hip.Roll-=S*3.31f*Slide*Unloaded;
            }
        }
    }
};

// Compact ballistics for a disabled rig. Preserve a small amount of upward
// momentum, then put the hip on the authored folding plane before it settles.
inline float Descent(float Height,float Velocity,float Age)
{
    if(Height<=0)return 0;
    const float Initial=Clamp(Velocity,-820.f,116.f);
    const float Free=(Initial+std::sqrt(Initial*Initial+4150.f*Height))/2075.f;
    const float Touch=Clamp(Free,.002f,.286f);
    if(Age>=Touch)return 0;
    const float T=Clamp(Age/Touch,0,1);
    return Clamp(Height*(1-T*T)+Initial*Age*(1-T),0,Height+4.f);
}
}
