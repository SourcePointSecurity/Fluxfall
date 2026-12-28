#pragma once
#include <cmath>

// Shared pure solve, actor-local centimeters. All links run from zero to +30 X.
// The draw path, counter sockets and Blender study consume the same transforms.
namespace MaelKinetics
{
constexpr float Rad=.01745329251994f;
constexpr int Capacity=40;
inline float Limit(float V,float A=0,float B=1){return V<A?A:V>B?B:V;}
inline float Ease(float V){V=Limit(V);return V*V*(3-2*V);}
struct V3
{
    float X=0,Y=0,Z=0;
    V3 operator+(V3 V)const{return {X+V.X,Y+V.Y,Z+V.Z};}
    V3 operator-(V3 V)const{return {X-V.X,Y-V.Y,Z-V.Z};}
    V3 operator*(float S)const{return {X*S,Y*S,Z*S};}
};
inline float Dot(V3 A,V3 B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
inline float Length(V3 V){return std::sqrt(Dot(V,V));}
inline V3 Unit(V3 V){const float L=Length(V);return L>.001f?V*(1/L):V3{1,0,0};}
struct FJoint
{
    V3 P;
    float Pitch=0,Yaw=0,Roll=0,Sx=1,Sy=1;
};
struct FState
{
    bool Kraken=true,Rage=false;
    int Lit=0,Broken=0,Cast=0,Want=0;
    float Time=0,Step=0,Walk=0,Aim=0,Charge=0,Open=0,Struck=0,Raise=0,Disabled=0;
};
struct FDrive
{
    // Keep light events immediate. Short mechanical follow-through absorbs
    // discontinuities when a slot breaks or its firing mask is cleared.
    float Load[3]{},Droop[3]{},Fire=0,Open=0;
    bool Started=false;
    void Advance(const FState& I,float Dt)
    {
        const bool Reset=!Started||Dt<=0;
        const float A=Reset?1.f:1-std::exp(-34*Dt);
        const float B=Reset?1.f:1-std::exp(-19*Dt);
        Fire+=(Limit(I.Raise)-Fire)*A;
        Open+=(Ease(I.Open*4)-Open)*B;
        for(int K=0;K<3;++K)
        {
            const int Mask=1<<K;
            const float Want=(I.Lit&Mask)&&!(I.Broken&Mask)?Ease(I.Charge):0.f;
            Load[K]+=(Want-Load[K])*A;
            Droop[K]+=((I.Broken&Mask?1.f:0.f)-Droop[K])*B;
        }
        Started=true;
    }
};
struct FPose
{
    FDrive Drive;
    FJoint J[Capacity]{};
    V3 Target[3]{},Muzzle[3]{};
    float Active[3]{},Vulnerable=0;
};
inline V3 At(const FJoint& J,V3 V)
{
    const float P=J.Pitch*Rad,Y=J.Yaw*Rad,R=J.Roll*Rad;
    const float A=(V.Y*std::cos(R)+V.Z*std::sin(R))*J.Sy;
    const float B=(V.Z*std::cos(R)-V.Y*std::sin(R))*J.Sy;
    const float C=V.X*J.Sx*std::cos(P)-B*std::sin(P);
    return J.P+V3{C*std::cos(Y)-A*std::sin(Y),C*std::sin(Y)+A*std::cos(Y),B*std::cos(P)+V.X*J.Sx*std::sin(P)};
}
inline FJoint Segment(V3 A,V3 B,float R=1,float Roll=0)
{
    const V3 D=B-A;
    return {A,std::atan2(D.Z,std::sqrt(D.X*D.X+D.Y*D.Y))/Rad,std::atan2(D.Y,D.X)/Rad,Roll,Length(D)/30,R};
}
inline V3 Cubic(V3 A,V3 B,V3 C,V3 D,float T)
{
    const float S=1-T;
    return A*(S*S*S)+B*(3*S*S*T)+C*(3*S*T*T)+D*(T*T*T);
}
// Arc-length sampling of a 12-subdivision curve. Retain joint intervals
// during violent contraction, with modest extension shared across sleeves.
inline void Flex(FJoint* Out,int Count,V3 A,V3 B,V3 C,V3 D,float R0,float R1,float Bank=0)
{
    V3 P[13]={A};float Dst[13]={};
    for(int I=1;I<=12;++I)
    {
        P[I]=Cubic(A,B,C,D,I/12.f);
        Dst[I]=Dst[I-1]+Length(P[I]-P[I-1]);
    }
    int N=1;V3 Prev=A;
    for(int I=1;I<=Count;++I)
    {
        const float T=float(I)/float(Count),S=Dst[12]*T;
        while(N<12&&Dst[N]<S)++N;
        const float L=Dst[N]-Dst[N-1];
        const V3 Next=I==Count?D:P[N-1]+(P[N]-P[N-1])*(L>.0001f?(S-Dst[N-1])/L:0.f);
        Out[I-1]=Segment(Prev,Next,R0+(R1-R0)*(T-.5f/Count),Bank);
        Prev=Next;
    }
}
inline void Limb(FJoint* J,V3 Hip,V3 Foot,V3 Pole,float A,float B,float Toe)
{
    const V3 Axis=Unit(Foot-Hip);
    const V3 Bend=Unit(Pole-Axis*Dot(Axis,Pole));
    const float D=Length(Foot-Hip);
    const float Along=Limit((D*D+A*A-B*B)/(2*D),1,A-.04f);
    const V3 Knee=Hip+Axis*Along+Bend*std::sqrt(A*A-Along*Along);
    J[0]=Segment(Hip,Knee);J[1]=Segment(Knee,Foot);J[2]={Foot,0,Toe,0};
}
inline void Solve(const FState& I,FPose& O,float Dt=0)
{
    auto& J=O.J;
    auto& Motor=O.Drive;
    Motor.Advance(I,Dt);
    const float T=I.Time,W=I.Step,R=I.Rage?1.f:0.f;
    const float Stun=Ease(I.Disabled*5),Open=Motor.Open,Limp=Limit(Stun+Open);
    const float Flinch=Ease(I.Struck/.3f),Charge=Ease(I.Charge)*(1-Limp);
    const float Fire=Motor.Fire*(1-Limp),Move=Limit(I.Walk)*(1-Limp);
    const float Sine=std::sin(W),Float=std::sin(T*2.36f);
    const float Dip=Float*1.45f-2.5f*Move*Sine*Sine-6*Limp-4*Fire+2*Charge;
    const float Pitch=Limit(I.Aim,-17,11);
    const float Bank=Move*Sine*3;
    O.Vulnerable=Open;
    for(int K=0;K<3;++K)
    {
        O.Active[K]=Motor.Load[K]*(1-Limp);
    }
    if(I.Kraken)
    {
        const float Well=I.Cast==1?Charge:0,Ripple=I.Cast==3?Charge:0;
        J[0]={{-2*Flinch,0,104+Dip},3*Charge-6*Fire-4*Limp,3*Move*Sine,Bank};
        J[1]={{3-2*Flinch,0,164+Dip*.62f},Pitch*.68f-5*Flinch,2*Float,Bank};
        O.Target[2]=At(J[1],{21,0,0});O.Muzzle[2]=At(J[1],{27,0,0});
        J[2]={At(J[0],{36,0,23}),J[0].Pitch,J[0].Yaw,38*T+224*Well+R*83*std::sin(T*2)};
        J[3]=J[0];J[3].P=At(J[0],{-21,0,46});J[3].Pitch+=4*Float+8*Charge;
        for(int K=0;K<4;++K)
        {
            const float S=K%2?1.f:-1.f,A=K<2?1.f:-1.f;
            const float Lift=Limit(S*A*std::cos(W));
            const V3 Foot={A*39+S*A*16*Move*Sine,S*41,11+13*Move*Lift*Lift};
            Limb(J+4+K*3,At(J[0],{A*15,S*19,-23}),Foot,{A*.53f,S,.32f},49,55,S*(A>0?27.f:58.f));
        }
        for(int K=0;K<2;++K)
        {
            const float S=K?1.f:-1.f;
            const float Alert=O.Active[K],Broken=Motor.Droop[K];
            const float Rest=Limit(Limp+Broken);
            const float Wave=std::sin(T*2.8f+.74f*S),Swing=std::sin(T*1.83f+S*1.3f);
            const float Lash=Fire*(1-Rest)*((I.Want==0||I.Want&(1<<K))?1.f:.15f);
            const V3 A=At(J[0],{-8,S*28,15});
            const V3 B={-49-8*Wave,S*(126+21*Alert-21*Well),196+18*Swing+14*Alert-35*Rest};
            const V3 C={9+11*Swing,S*(165+15*Alert),62+18*Wave+25*Alert+22*Ripple-19*Rest};
            const V3 D={38+10*Swing+12*Alert+32*Lash-14*Well,S*(83+7*Wave+7*Alert-15*Lash),
                104+14*Swing+27*Alert-25*Lash+12*Ripple-39*Rest-9*Flinch+Dip};
            const int N=16+6*K;
            Flex(J+N,5,A,B,C,D,1.18f,.81f,23*S);
            J[N+5]={D,Pitch+8*Wave-19*Rest+9*Lash,S*(-9+6*Swing-13*Lash),S*(40*Wave+85*Alert)};
            O.Target[K]=At(J[N+5],{15,0,0});O.Muzzle[K]=At(J[N+5],{22,0,0});
            // Mantle streamers continue the motion behind the rear edge.
            const V3 Start=At(J[0],{-21,S*19,-8});
            Flex(J+28+4*K,4,Start,{-99,S*111,83+14*Wave},{-73,S*(134+16*Wave),196},
                {-45+17*Swing,S*(81+11*Float),194+12*Wave+25*Charge-42*Limp},.96f,.62f);
            // Pairs of flexing intake fangs framing the pilot light.
            J[36+K]={At(J[0],{28,S*26,22}),10+12*Alert+14*Fire,S*(12+25*Charge),-S*11};
            J[38+K]={At(J[0],{-22,S*21,26}),12+10*Wave+15*Charge+25*Ripple-23*Limp,S*(73+13*Swing),S*12};
        }
    }
    else
    {
        J[0]={{-2*Flinch,0,88+Dip},4*Charge-6*Fire-6*Limp,4*Move*Sine,Bank};
        J[1]={At(J[0],{36,0,20}),J[0].Pitch,J[0].Yaw,-36*T-135*Charge};
        for(int K=0;K<2;++K)
        {
            const float S=K?1.f:-1.f,Lift=Limit(S*std::cos(W));
            const V3 Foot={5+S*23*Move*Sine,S*24,11+19*Move*Lift*Lift};
            Limb(J+2+3*K,At(J[0],{-4,S*19,-4}),Foot,{1,.24f*S,0},46,48,12*S);
            const V3 Hand=At(J[0],{-4,S*30,13});
            const V3 Hinge=At(J[0],{3+10*Float,S*(50+9*Charge),-19+16*Charge-10*Limp});
            J[30+2*K]=Segment(Hand,Hinge);
            J[31+2*K]={Hinge,-13+17*Charge-17*Fire+5*Float,S*(12-13*Fire),S*13};
        }
        for(int K=0;K<3;++K)
        {
            const int N=8+6*K;
            const float S=float(K-1),Outer=S*S,Q=O.Active[K];
            const float Rest=Limit(Limp+Motor.Droop[K]);
            const float Wave=std::sin(T*2.5f+S*1.83f),Flow=std::cos(T*2.12f+S*2.53f);
            const float Attack=Fire*(1-Rest)*((I.Want==0||I.Want&(1<<K))?1.f:.15f),Rear=Limit(Q+Attack);
            const float Choir=I.Cast==6?Q:0,Cross=I.Cast==5?Q:0;
            const V3 A=At(J[0],{-11,S*22,20});
            const V3 B={-62-7*Flow,S*37,124+14*Wave+Dip};
            const V3 C={-43-6*Wave,S*(75+6*Flow+14*Choir),145+20*Rear+15*Flow-22*Rest};
            const V3 D={-4+2*Flow-3*Q+(4+10*Outer)*Attack-3*Flinch,
                S*(58+4*Flow+5*Q-3*Attack)+1.6f*Wave,164+Dip*.57f-19*Outer+3*Wave+5*Q+12*Outer*Choir-(4+14*Outer)*Rest};
            Flex(J+N,4,A,B,C,D,1.08f,.81f);
            const float Tilt=Pitch+4*Flow-10*Attack+16*Choir-(5+7*Outer)*Rest;
            J[N+4]={D,Tilt,S*(5+14*Rear-28*Cross)+3*Wave,4*Flow+Bank};
            J[N+5]={At(J[N+4],{0,0,-7}),Tilt-5-24*Q-28*Attack+3*Rest,J[N+4].Yaw,J[N+4].Roll};
            O.Target[K]=At(J[N+4],{22,0,0});O.Muzzle[K]=At(J[N+4],{31,0,-4});
        }
        Flex(J+26,4,At(J[0],{-27,0,-12}),{-49,21*Float,28},{-101,31*Sine,21},
            {-127,44*std::sin(T*2),36+18*Float+18*Charge},1.16f,.42f);
    }
}
}
