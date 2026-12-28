#pragma once
#include "AetherGuard.h"
#include "VanguardKinetics.h"

namespace AetherGuard
{
// The stance half-cycle translates backwards by exactly the travelled
// distance. The returning foot has matching tangents at both endpoints.
inline float ReachStep(int Kind,float Side)
{
    const float Span=Kind==2?20.f:25.f;
    return Span-(Span-10.f)*std::abs(Side);
}
// Body space, centimetres. Coordinates match the actual head damage reference.
// One transform per movable component. Distal swivels postmultiply local yaw.
template<class Driver> inline void Pose(VanguardKinetics::FFrame& O,
        const VanguardKinetics::FInput& I,const Driver& D,float Bearing=0)
{
    using MoonStride::V;
    using MoonStride::Clamp;
    using MoonStride::Length;
    using MoonStride::Ease;
    const bool Duel=I.Kind==1,Heavy=I.Kind==2,Air=I.Kind==4;
    const float Time=I.Age+I.Seed,Step=I.Step;
    const float Dodge=D.Flinch,Loose=D.Recover;
    const float Fire=Ease(D.Recoil*1.28f)*(1-Loose);
    const float Draw=D.Prepare*(1-Fire)*(1-Loose);
    const float Rush=Air?D.Run*(1-Loose):0.f;
    const float Float=Air?Ease(I.Lift/50.f):0.f;
    const float Along=std::cos(Bearing*MoonStride::Rad);
    const float Across=std::sin(Bearing*MoonStride::Rad);
    const float Stride=ReachStep(I.Kind,Across);
    const float Pace=Ease(2.5f*D.Walk)*(1-Loose)*(1-Fire)*(1-Draw)*(1-Float);
    const float Breath=std::sin(Time*(Heavy?2.84f:3.22f));
    const float StepSide=std::sin(Step)*Pace;
    const float Sway=std::cos(Step)*Pace;
    const float Compress=(Heavy?14:5)*Fire+(Duel?7:4)*Draw+9*Loose;
    const float Bob=Breath*1.08f-Compress+2.2f*std::abs(Sway);
    const float Kick=Fire*(Heavy?6:4)+9*Rush;
    const float Lean=3*Pace+7*Loose+6*Dodge-(Heavy?7:4)*Draw-13*Rush-6*Fire;
    auto* J=O.Part;
    J[0]={{0,Sway*1.6f,(Heavy?80.f:84.f)+Bob},-Lean*.3f,-5*StepSide,3*Sway};
    J[1]={{Kick,0,111+Bob},Lean,6*StepSide+(Duel?9*Draw-13*Fire:0),-3*Sway+2*Dodge};
    const float Tilt=Breath*2-6*Dodge-7*Loose-3*Rush;
    const float Track=5*Breath*(1-Draw)*(1-Rush)+2*StepSide;
    J[2]={{0,0,164-3*Loose},Tilt,Track,-3*Sway+4*Loose};
    J[3]={{20-1.7f*Fire-Dodge,0,164-3*Loose},Tilt*.75f,Track*.65f,
          Duel?2*Sway+7*Fire:Heavy?12*Draw-19*Fire:-8*Draw+6*Breath};
    const float Rotor=std::fmod(Time*(Duel?53.f:Heavy?-19.f:93.f),360.f);
    J[4]={{32-5*Fire-3*Loose,0,122},0,0,Rotor+Draw*237-68*Fire};
    O.Open=Clamp(Draw+Fire+.8f*Rush);
    O.Interrupted=Loose;O.Rush=Rush;
    for(int N=0;N<2;++N)
    {
        const float S=N?1.f:-1.f;
        const float Phase=Step+N*MoonStride::Tau*.5f;
        // The foot translates back through stance, sweeps forward while
        // raised and plants flat. A two-link IK solve keeps the sole grounded.
        const float Tick=std::fmod(Phase/MoonStride::Tau,1.f)*2;
        const float U=Clamp(Tick-1);
        const float Distance=(Tick<1?1-2*Tick:-1-2*U+4*Ease(U))*Pace;
        const float Swing=-Distance*Along;
        const float Rise=VanguardKinetics::Wave(U);
        const float Lift=Rise*Rise*Pace;
        const float Lane=Heavy?19.f:Duel?15.f:14.f;
        const V Hip=J[0].At({0,S*Lane,0});
        const float Width=Lane+(Heavy?5:2)*Draw+2*Fire+9*std::abs(Across)*Pace;
        const V Sole={1-Stride*Swing+(Duel?11*S*Draw:0)-22*Float+28*Rush,
            S*Width+Stride*Distance*Across,10+13*Lift+19*Float+Rush*(N?14:10)};
        const V Axis=Sole-Hip;
        const float Span=Length(Axis);
        const V A=Axis*(1/Span),KneeAxis={1,S*.12f,0};
        const V Outside=KneeAxis-A*MoonStride::Dot(KneeAxis,A);
        const float Rest=Heavy?37.f:39.3f;
        const float Bend=Rest*Rest-Span*Span*.25f;
        const V Knee=(Hip+Sole)*.5f+Outside*(std::sqrt(Bend>32?Bend:32)/Length(Outside));
        J[5+N]=MoonStride::Link(Hip,Knee);J[7+N]=MoonStride::Link(Knee,Sole);
        J[9+N]={Sole,8*Swing*Lift-29*Float+14*Rush,S*(6+8*Draw)};
        const float Spread=Heavy?42.f:Duel?36.f:33.f;
        const V Hinge={Kick-3,S*Spread,130+Bob+2*S*Sway};
        float A1=0,A2=0,Cant=0,Wrist=0,Spin=0,Fan=0;
        if(Duel)
        {
            // The first fork leads, the second catches up, then both snap flat.
            A1=10+18*Swing+Draw*(42+S*12)+49*Fire;
            A2=58+(63-S*14)*Draw+25*Fire+3*Breath;
            Cant=5+Draw*10;
            Wrist=A2+8*Draw+8*Fire;
            Spin=14*Breath+Draw*94+Fire*184;
            Fan=9+Draw*18+6*Fire+3*Breath;
        }
        else if(Heavy)
        {
            // Brace, cock the travelling ram, swing the hammer down on release.
            A1=6+12*Swing+Draw*(59+5*S)-4*Fire;
            A2=30+2*Breath+93*Draw-22*Fire;
            Cant=3+5*Draw;
            Wrist=A2-7*Fire;
            Spin=3*Breath+17*Draw+4*Fire;
            Fan=4+12*Draw+17*Fire;
        }
        else
        {
            A1=-8-9*Swing-26*Draw+52*Rush;
            A2=39-23*Draw+61*Rush;
            Cant=7+10*Draw+4*Rush;
            Wrist=A2+3*Rush;
            Spin=14*Draw-23*Rush;
            Fan=10+26*Draw-12*Rush+3*Breath;
        }
        J[11+N]={Hinge,A1-8*Dodge-14*Loose,0,-S*Cant};
        const V Elbow=J[11+N].At({0,0,-32});
        J[13+N]={Elbow,A2*(1-.63f*Loose)-4*Dodge,0,-S*Cant*.38f};
        const float Throw=Heavy?30-6*Draw+18*Fire:31;
        const V Palm=J[13+N].At({0,0,-Throw});
        J[15+N]={Palm,Wrist*(1-.67f*Loose),0,-S*Cant*.38f};
        O.Twist[N]=S*Spin;
        O.Tip[N]=J[15+N].At({0,0,Duel?-28.f:Heavy?-22.f:-21.f});
        // Pinions rotate about the dorsal harness, never the eye line.
        J[17+N]={{-22,S*(Air?22.f:Heavy?29.f:28.f),134+Bob*.45f},
                 (Air?-28.f*Rush:Heavy?9*Fire:4*Draw),0,S*(Fan-7*Loose)};
        const float Door=13+9*O.Open;
        J[19+N]={{25-3*Fire,S*Door,122},0,S*(17*O.Open-4*Loose),S*3*O.Open};
    }
}
}
