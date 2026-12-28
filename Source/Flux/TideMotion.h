#pragma once
#include "SummitAct.h"

// Three rooted hydrocultures. Local coordinates in centimetres, +X towards
// the player. Span modules have unit length 100 and a positive axial scale.
namespace TideGarden
{
using SummitAct::V;
using SummitAct::FPose;
using SummitAct::FState;
using SummitAct::FNode;
using SummitAct::Wave;
using SummitAct::Emit;
using SummitAct::Span;
constexpr float Pi=SummitAct::Half;
constexpr float Deg=SummitAct::Rad;
constexpr int Count(int Type){return Type==33?32:Type==34?30:Type==35?32:0;}
constexpr float Sign(int J){return J?1.f:-1.f;}
inline V Sweep(V P,float Az,float R,float Lift)
{
    return P+V{R*std::cos(Az),R*Wave(Az),Lift};
}
inline float Slip(float T,float Gain)
{
    return Gain*(.68f*Wave(T)+.32f*Wave(T*2.13f+.6f));
}
// Pitch of the pupil is independent of the armour around the gimbal.
// Sockets are always in front of their shrouds. The gold ring spins with
// pressure and the dial grounds as soon as its feeding stalk is severed.
inline void Bud(const FState& I,FPose& O,int J,V Q,float Pitch,float Yaw)
{
    const float S=Sign(J);
    const auto& M=O.Drive;
    const float Roll=S*(12*Wave(I.Age*2)-38*M.Sag[J]+68*M.Lock[J]+27*M.Smash[J]);
    Emit(O,J+1,Q,Pitch,Yaw,Roll,36);
    O.J[6+J]={Q,Pitch,Yaw,S*(38*M.Turn+138*M.Lock[J])+Roll};
}
inline void Crown(const FState& I,FPose& O,V P,float Roll,float Open)
{
    const auto& M=O.Drive;
    Emit(O,0,P,I.Aim*.61f,0,Roll,44);
    // Two overlapping lids part laterally. The first frame of vulnerability
    // has a clear pupil, then a damped overshoot follows on the next beat.
    for(int J=0;J<2;++J)
    {
        const float S=Sign(J);
        O.J[4+J]={P+V{5-21*Open,S*(41+24*Open),-8*Open},
                    -3*Open,S*(4+23*Open),S*(6*Wave(I.Age*2)+32*Open-18*M.Major)};
    }
}
inline void Tiller(const FState& I,FPose& O,float Open)
{
    const auto& D=O.Drive;
    const float T=I.Age;
    const float Recoil=D.Smash[0]+D.Smash[1];
    const V P={-6*D.Hit-3*Recoil,0,164+Slip(T*1.72f,5)-8*D.Hit-14*D.Major-10*D.Guard};
    O.J[0]={P,-4*D.Major-2*D.Hit,0,Slip(T*1.5f,2)};
    Crown(I,O,P+V{102,0,15},T*11,Open);
    O.J[8]={P+V{-51,0,125},0,0,8*D.Turn};
    O.J[31]={P+V{-69,0,91},0,0,-34*D.Turn-89*D.Major};
    O.Body[0]={{-8,0,70},64};O.Body[1]={P,94};
    O.Body[2]={P+V{-52,0,112},68};O.Bodies=3;
    for(int J=0;J<2;++J)
    {
        const float S=Sign(J),Load=D.Lock[J],Hit=D.Smash[J],Drop=D.Sag[J];
        const V Claw=P+V{100+22*Hit-7*Load,S*(157+12*Load-6*Hit+Slip(T*2+S,5)),24+28*Load-11*Hit-28*Drop+Slip(T*2,6)};
        Bud(I,O,J,Claw,I.Aim*.45f-15*Drop,-S*8);
        O.J[27+J]=Span(P+V{-1,76*S,4},Claw+V{-14,-12*S,-4},100);
        O.J[29+J]={Claw+V{-17,S*8,9},-7*Hit,6*S,S*(8+26*Load-11*Hit-18*Drop)};
        // Six walking roots in two interlaced tripods. The two links solve
        // to the pad, which stays flat when the shell yields under load.
        for(int K=0;K<3;++K)
        {
            const int N=9+9*J+3*K;
            const float Y=S*(.73f+.81f*K);
            const float G=I.Step+Pi*((K+J)%2);
            const float Lift=I.Stride*SummitAct::Bound(Wave(G))*22;
            const V Hip=Sweep(P,Y,69,-14);
            const V Pad=Sweep({0,0,0},Y+.092f*I.Stride*std::cos(G),214-19*D.Major,16+Lift);
            const V Knee=Sweep(P,Y,165+3*Wave(T+Y),-12+Lift*.62f-11*K+6*Wave(T*2+K));
            O.J[N]=Span(Hip,Knee,100);
            O.J[N+1]=Span(Knee,Pad,100);
            O.J[N+2]={Pad,0,Y/Deg,0};
        }
    }
}
inline void Nectarion(const FState& I,FPose& O,float Open)
{
    const auto& D=O.Drive;
    const float T=I.Age;
    const float Recoil=D.Smash[0]+D.Smash[1];
    const V Flower={4+Slip(T*1.8f,9)-13*D.Major+4*Recoil,Slip(T*1.24f,10),
                     214+Slip(T*1.68f,6)-16*D.Hit+12*D.Major-26*D.Guard};
    O.J[0]={Flower,0,0,Slip(T,3)};
    Crown(I,O,Flower+V{77,0,4},8*Wave(T*2.1f),Open);
    O.J[8]={Flower+V{0,0,86},0,D.Turn*23,0};
    O.Body[0]={{0,0,86},75};O.Body[1]={Flower+V{0,0,14},96};O.Bodies=2;
    const V Low={6*Wave(T*2),-7*Wave(T),71};
    const V High=Flower+V{-16,-11*Wave(T),-91};
    O.J[9]=Span({0,0,15},Low,100);O.J[10]=Span(Low,High,100);
    O.J[11]=Span(High,Flower,100);
    O.J[12]={{0,0,0}};
    // A back-hinged pitcher hood recoils on release.
    O.J[13]={Flower+V{-94,0,84},39+15*D.Major-13*Recoil-14*D.Guard+Slip(T,4),0,0};
    for(int K=0;K<6;++K)
    {
        const float A=(K+.5f)*Pi/3;
        O.J[14+K]={Sweep(Flower,A,63,74),23+27*D.Major+4*Wave(T*3+A)-26*D.Guard,A/Deg,6*Wave(T+A)};
    }
    for(int J=0;J<2;++J)
    {
        const float S=Sign(J),Load=D.Lock[J],Hit=D.Smash[J],Drop=D.Sag[J];
        const V Cup=Flower+V{83+13*Hit-11*Load,S*(172+7*Load+Slip(T*1.34f+S,5)),29+32*Load-16*Hit-54*Drop+Slip(T*1.59f+S,6)};
        Bud(I,O,J,Cup,4+10*Load-22*Drop+I.Aim*.42f,-S*8);
        const V Joint=Flower+V{-33,S*(133+14*Load),-52-24*Drop+Slip(T+S,6)};
        O.J[20+2*J]=Span(Flower+V{0,0,-67},Joint,100);
        O.J[21+2*J]=Span(Joint,Cup,100);
        // Worker moths travel around the lip. Stay behind the capsule faces.
        const float A=2.31f*T+S*1.4f;
        const V W=Flower+V{37*std::cos(A)-23,S*(208+32*Wave(A)),171+21*Wave(A*2)};
        const int N=24+3*J;
        O.J[N]={W,12*Wave(A),A/Deg*S,0};
        for(int K=0;K<2;++K)
            O.J[N+K+1]={W,39+34*Wave(22*T+S),A/Deg*S+(K?90.f:-90.f),0};
    }
}
inline void Thundersilk(const FState& I,FPose& O,float Open)
{
    const auto& D=O.Drive;
    const float T=I.Age;
    const float H=Slip(T*1.55f,15)+16*D.Major-23*D.Hit-37*D.Guard;
    const V Bell={Slip(T*1.1f,9),Slip(T*1.46f,8),275+H};
    const float Breathe=1.f+.018f*Wave(T*2)+.047f*D.Major-.021f*D.Guard;
    O.J[0]={Bell,-2*D.Guard,0,Slip(T,2),Breathe,Breathe,2.f-Breathe};
    Crown(I,O,Bell+V{98,0,-15},-T*24,Open);
    O.J[8]={Bell+V{0,0,120},0,D.Turn*28,0};
    O.Body[0]={Bell+V{0,0,-114},64};O.Body[1]={Bell+V{0,0,23},100};O.Bodies=2;
    O.J[29]={Bell+V{0,0,-82},0,-19*D.Turn,0};
    O.J[30]={Bell+V{0,0,13},0,-24*D.Turn-108*D.Major,0,Breathe,Breathe,1};
    O.J[31]={Bell+V{0,0,146+Slip(T*3,6)},0,54*D.Turn,0};
    for(int J=0;J<2;++J)
    {
        const float S=Sign(J),Load=D.Lock[J],Hit=D.Smash[J],Drop=D.Sag[J];
        const V Pod=Bell+V{107+8*Hit-7*Load,S*(178+13*Load+Slip(T*2+S,9)),
                           -81+23*Load-44*Drop+Slip(1.81f*T+S,8)};
        Bud(I,O,J,Pod,6*Wave(T*1.51f+S)-15*Drop+I.Aim*.6f,-S*7);
        O.J[27+J]=Span(Bell+V{19,93*S,33},Pod+V{-7,0,24},100);
        for(int K=0;K<3;++K)
        {
            const float Y=S*(.55f+.9f*K);
            const float A=T*2.4f+K*1.35f+S;
            const float WaveA=Wave(A);
            const float Width=91+37*K+28*D.Major-22*D.Guard;
            const float Curl=Wave(A-.9f);
            const V Root=Sweep(Bell,Y,69,-49);
            const V Bend=Sweep(Bell,Y+.17f*WaveA,74+14*WaveA,-105);
            const V Bend2=Sweep(Bell,Y+.32f*Curl,.79f*Width+15*Curl,-156);
            const V Tip=Sweep(Bell,Y+.44f*Wave(A-1.45f),Width+17*Curl,-196+25*D.Guard+18*Curl);
            const int N=9+9*J+3*K;
            O.J[N]=Span(Root,Bend,100);O.J[N+1]=Span(Bend,Bend2,100);O.J[N+2]=Span(Bend2,Tip,100);
        }
    }
}
inline void Animate(const FState& I,FPose& O,float Dt)
{
    O.Drive.Advance(I,Dt);
    const float Open=I.Open>0?.72f+.28f*O.Drive.Guard:.65f*O.Drive.Guard;
    if(I.Kind==33)Tiller(I,O,Open);
    else if(I.Kind==34)Nectarion(I,O,Open);
    else Thundersilk(I,O,Open);
}
}
