#pragma once
#include "MoonStride.h"

// Body-space rig. +X forward, joints over the local floor (air height in UE).
// Angular conventions match FRotator, and the only nonunit scales are link lengths.
namespace VanguardKinetics
{
using MoonStride::FJoint;
using MoonStride::V;
using MoonStride::Ease;
using MoonStride::Clamp;
using MoonStride::Length;
using MoonStride::Rad;
using MoonStride::Tau;
constexpr int Count=21;
struct FInput
{
    int Kind=1;
    float Age=0,Step=0,Move=0,Wind=0,Strike=0,Broken=0,Run=0,Hurt=0,Lift=0,Seed=0;
    bool Telling=false,Mending=false;
};
struct FFrame
{
    FJoint Part[Count]{};
    V Tip[2]{};float Twist[2]{};
    float Open=0,Rush=0,Interrupted=0;
};
struct FState
{
    float Walk=0,Step=0,Prepare=0,Recover=0,Recoil=0,Run=0,Flinch=0,Heal=0;
    bool Started=false;
};
inline float Wave(float U){return std::sin(Clamp(U)*3.14159265f);}
template<class Driver> inline void Follow(Driver& D,const FInput& I,float Dt)
{
    const bool Reset=!D.Started||Dt<=0;
    const float A=Reset?1.f:1-std::exp(-Dt*18);
    const float B=Reset?1.f:1-std::exp(-Dt*35);
    const float Casting=I.Telling?Ease(I.Wind*1.15f):0;
    const float End=I.Strike>0?Ease((I.Strike-.29f)/.13f):0;
    const float Stagger=Ease(I.Broken/.32f);
    const float Attack=I.Strike>0?Ease((.43f-I.Strike)/.085f)*Ease(I.Strike/.29f):0;
    D.Prepare+=((I.Telling?Casting:End)*(1-Stagger)-D.Prepare)*B;
    D.Recover+=(Stagger-D.Recover)*A;
    D.Recoil+=(Attack*(1-Stagger)-D.Recoil)*B;
    D.Flinch+=(Ease(I.Hurt/.13f)-D.Flinch)*B;
    D.Run+=((I.Run>0?Ease(I.Run/.18f):0)-D.Run)*A;
    D.Walk+=(Clamp(I.Move)-D.Walk)*A;
    D.Heal+=((I.Mending?1.f:0.f)-D.Heal)*A;
    D.Started=true;
}
template<class Driver> inline void Solve(FFrame& O,const FInput& I,const Driver& D)
{
    const bool Loom=I.Kind==1,Forge=I.Kind==2,Haven=I.Kind==3,Jet=I.Kind==4;
    const float T=I.Age+I.Seed,Step=I.Step,L=D.Prepare,H=D.Recoil,B=D.Recover,R=D.Run;
    const float Stagger=B*std::sin(T*8);
    const float Hit=D.Flinch;
    const float Sway=std::sin(T*2.83f);
    const float Hover=Jet?Ease(I.Lift/42.f):0;
    const float Move=D.Walk*(1-.82f*L)*(1-B)*(1-H)*(1-Hover);
    const float Plunge=Jet?R:0;
    const float Dip=(Forge?6.f:3.f)*L+9*B+(Forge?8.f:3.f)*H;
    const float Roll=2*Move*std::cos(Step)+B*4;
    const float Bob=2.7f*Move*std::abs(std::sin(Step))+Sway*1.2f-Dip;
    const float Pitch=4*Move+Hit*6+B*9-(Haven?6.f:1.f)*L-13*Plunge;
    const float Lead=H*(Forge?7.f:3.f)+6*Plunge;
    auto* J=O.Part;
    J[0]={{0,0,82+Bob},-.35f*Pitch,4*Move*std::cos(Step),-Roll};
    J[1]={{Lead,0,111+Bob},Pitch,2*Move*std::sin(Step),Roll};
    // Eye and chest remain independent of body bob. Preserve the damage
    // reference at (20,0,164) while the armor flexes around the face mount.
    const float Yaw=(1-L)*((1-R)*Sway*4+3*Stagger);
    const float Face=-8*B+2*Sway*(1-L)-3*Hit-4*R;
    J[2]={{0,0,164-4*B},Face,Yaw,2*Stagger};

    const float RollEye=(std::fmod(I.Age*54,360.f)+L*119-35*B+H*40);
    J[3]={{20-H*2-1.8f*Hit,0,164-3*B},Face*.5f,Yaw*.5f,Loom?7*Sway+H*45:Forge?5*H:Haven?15*Sway+70*L:10*Stagger-17*H};
    J[4]={{32-6*H-3*B,0,122},0,0,-.45f*RollEye};
    O.Open=Clamp(L+.63f*H+.72f*R);O.Interrupted=B;O.Rush=R;
    for(int C=0;C<2;++C)
    {
        const float S=C?1.f:-1.f;
        const float Angle=C?Step+3.14159265f:Step;
        const float Trail=std::sin(Angle)*Move;
        const float Rise=std::cos(Angle)*Move;
        const float Drag=Rise>0?Rise:0;
        const V Hip=J[0].At({0,S*(Forge?18:15),0});
        const float Crouch=Forge?5*L:0;
        const V Ankle={2-23*Trail+S*6*L-21*Hover+39*Plunge,
            S*((Forge?19.f:15.f)+Crouch+L*2),10+13*Drag+Hover*21+Plunge*(C?10.f:6.f)};
        const V Leg=Ankle-Hip;
        const float Span=Length(Leg);
        const V A=Leg*(1.f/Span);
        const V Out={1,S*.11f,0};
        const V Side=Out-A*MoonStride::Dot(Out,A);
        const float Extra=38.5f*38.5f-Span*Span*.25f;
        const V Knee=(Hip+Ankle)*.5f+Side*(std::sqrt(Extra>24?Extra:24)/Length(Side));
        J[5+C]=MoonStride::Link(Hip,Knee);J[7+C]=MoonStride::Link(Knee,Ankle);
        J[9+C]={Ankle,2*Drag-32*Hover+19*Plunge,S*(8+4*L)};
        // The raised shoulders stay laterally outside the interrupt cylinder.
        const float Width=Forge?41.f:Haven?37.f:35.f;
        const V Shoulder={Lead-2,S*Width,128+Bob+S*Roll*.48f};
        float Arm=0,Fore=0,Spread=0,PitchTool=0,Spin=0,Flare=0;
        if(Loom)
        {
            // Alternate winding of the two bobbins. Prongs present together on contact.
            Arm=11+12*Trail+(39+S*8)*L+41*H;
            Fore=62+(50+S*11)*L+25*H;
            Spread=6+12*L-3*H;
            PitchTool=Fore+6+L*8;
            Spin=T*134+441*L+84*H;
            Flare=Sway*5+L*21+H*7;
        }
        else if(Forge)
        {
            // Recoil pistons run downward and shoulders compress after the lift.
            Arm=5+8*Trail+53*L+3*H;
            Fore=26+84*L-15*H+4*Sway;
            Spread=3+3*L;
            PitchTool=Fore-9*H;
            Spin=16*L-16*H;
            Flare=5*L+16*H;
        }
        else if(Haven)
        {
            // A supporting hand under the projector. Other opens into an arc.
            Arm=9+13*Trail+(C?35.f:24.f)*L+21*H;
            Fore=56+(C?66.f:31.f)*L+36*H;
            Spread=5+(C?10.f:2.f)*L;
            PitchTool=Fore+9*D.Heal;
            Spin=-T*61-169*L;
            Flare=8+19*L+7*H+5*D.Heal;
        }
        else
        {
            Arm=-11-Trail*6-27*L+63*R;
            Fore=43-24*L+58*R;
            Spread=9+4*L-4*R;
            PitchTool=Fore+14*R;
            Spin=5*L-16*R;
            Flare=10+22*L-14*R+Sway*3;
        }
        J[11+C]={Shoulder,Arm-Hit*6-12*B,0,-S*Spread};
        const V Elbow=J[11+C].At({0,0,-32});
        J[13+C]={Elbow,Fore*(1-.65f*B)-Hit*5,0,-S*(Spread*.42f)};
        const V Tool=J[13+C].At({0,0,-31});
        J[15+C]={Tool,PitchTool*(1-.65f*B)-4*Hit,0,-S*(Spread*.42f)};
        O.Twist[C]=S*Spin;
        if(Forge)J[15+C].P=J[13+C].At({0,0,-30-9*H+4*L});
        O.Tip[C]=J[15+C].At({0,0,Loom?-21.f:Forge?-12.f:Haven?-11.f:-16.f});
        const float WingX=Jet?-20.f:-17.f;
        J[17+C]={{WingX,S*(Loom?38.f:Forge?35.f:26.f),136-6*B+2*Sway},
            (Jet?-27*R:0),0,S*(Flare-6*B)};
        const float Slot=12+6.4f*O.Open-2*B;
        J[19+C]={{25-4*H,0,122+S*Slot},S*(10*O.Open-6*B)};
    }
}
}
