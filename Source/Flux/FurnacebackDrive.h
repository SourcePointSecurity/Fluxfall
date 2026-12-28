#pragma once
#include <cmath>
#include "Pursuit.h"

// Distances are local centimeters. The native preview uses this exact handoff.
namespace FurnacebackDrive
{
constexpr float Pi=3.14159265359f,Rad=Pi/180.f,Tau=2*Pi;
constexpr int Count=33;
constexpr float Stride=97.f;
constexpr float TurnArc=81.f;
constexpr float SegmentLen=49.f;
constexpr float FootHeight=19.f;
constexpr float Radius(int I){return I==0?25.f:I<=2?31.f:I==3?71.f:I==4?74.f:53.f;}
struct V
{
    float X=0,Y=0,Z=0;
    V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    V operator*(float A)const{return {X*A,Y*A,Z*A};}
    float Dot(V B)const{return X*B.X+Y*B.Y+Z*B.Z;}
    float Len()const{return std::sqrt(Dot(*this));}
    V Unit()const{const float D=Len();return D<.0001f?V{}:*this*(1.f/D);}
};
struct Joint
{
    V At;
    float Pitch=0,Yaw=0,Roll=0,SX=1,SY=1,SZ=1;
    V Place(float X,float Y=0,float Z=0)const
    {
        const float P=Pitch*Rad,H=Yaw*Rad,R=Roll*Rad;
        const float J=Y*SY*std::cos(R)+Z*SZ*std::sin(R);
        const float K=Z*SZ*std::cos(R)-Y*SY*std::sin(R);
        const float I=X*SX*std::cos(P)-K*std::sin(P);
        return At+V{I*std::cos(H)-J*std::sin(H),I*std::sin(H)+J*std::cos(H),
                    K*std::cos(P)+X*SX*std::sin(P)};
    }
};
inline float Sat(float V0){return V0<0?0:V0>1?1:V0;}
inline float Mix(float A,float B,float N){return A+(B-A)*N;}
inline float Ease(float A,float B,float N){N=Sat((N-A)/(B-A));return N*N*(3-2*N);}
inline float Sin(float T){return std::sin(T);}
inline float Cos(float T){return std::cos(T);}
inline float Loop(float T){return T-std::floor(T);}
inline float Limit(float A,float R){return A<-R?-R:A>R?R:A;}

// Transport a chosen side axis to keep mechanical ankle plates facing
// consistently as a hoof crosses the vertical line below its hip.
inline Joint Span(V A,V B,float Rest,V Side={0,1,0})
{
    const V U=B-A;
    const float H=std::atan2(U.Y,U.X),P=std::atan2(U.Z,std::sqrt(U.X*U.X+U.Y*U.Y));
    const V L={-Sin(H),Cos(H),0},T={-Sin(P)*Cos(H),-Sin(P)*Sin(H),Cos(P)};
    return {A,P/Rad,H/Rad,std::atan2(-Side.Dot(T),Side.Dot(L))/Rad,U.Len()/Rest};
}

struct Motion
{
    FPursuitState State;
    float Time=0,Cycle=0,Forward=0,Right=0,Turn=0,MotionScale=1;
    float Interrupted=0;
};
struct Frame
{
    Joint J[Count]{};
    V Centers[6]{},Tip[3]{},Flue[2]{};
    // Hearth, iris, near and far ear furnaces, trunk, runner lights.
    float Power[6]{};
    bool Planted[4]{};
};
inline V Base(int I){return {I<2?54.f:-78.f,I%2?42.f:-42.f,FootHeight};}
inline float Spread(float T){return Sin(Pi*Sat(T));}
inline float Positive(float A){return A<0?0:A;}

// Joint slots 0-7 body, walking furnace, face, jewel, jaw, forge ivory, tail.
// 8-11 radiating ear panels and independent pressure discs, 12-16 linked trunk.
// 17-28 legs and shoes, 29/30 rising flues, 31/32 pressure vanes.
inline void Solve(Frame& F,const Motion& M)
{
    const auto& S=M.State;
    auto* J=F.J;
    const float T=M.Time,A=Sat(S.Tell+M.Interrupted*Ease(.88f,1,S.Broken)),H=Sat(S.Hit),B=Sat(S.Broken),Venting=Sat(S.Strike);
    const float Drop=Spread(S.Arrival),Snap=Spread(S.Arrival/.46f);
    // De-emphasize decorative roll, tail swing and light modulation only.
    // A comfort setting cannot move a weak spot, fired shell, or foot.
    const float K=Sat(M.MotionScale);
    const float P=Loop(M.Cycle),Step=Tau*P;
    const float Flat=std::sqrt(M.Forward*M.Forward+M.Right*M.Right);
    const float Speed=Flat+std::abs(M.Turn);
    const float Drive=S.Rush>0?0.f:Sat(Speed/45.f);
    const float Shock=Spread(1.28f*(1-Venting));
    const float Stomp=S.Pattern==1?Ease(.08f,.78f,A)*(1-Ease(.88f,1.f,A)):0;
    const float Smash=S.Pattern==1?Shock:0;
    const float Blast=S.Pattern==2?Shock:0;
    const float Crown=S.Pattern==2?Ease(.05f,.86f,A):0;
    const float Hammer=S.Pattern==3?Ease(.02f,.92f,A):0;
    const float Rush=Ease(0,.17f,S.Rush)*(1-Ease(.78f,1.f,S.Rush));
    const float Glide=Rush;
    const float Vow=Sat(Hammer+Glide+(S.Pattern==3?Ease(.09f,.7f,Venting):0));
    const float Kneel=Ease(0,.42f,B)*(1-Ease(.89f,1,B)),Lock=Sat(Kneel+.38f*Snap);
    const float Load=Sat(Crown+(S.Pattern==2?Ease(.11f,.7f,Venting):0));
    const float Idle=(1-.54f*Drive);
    const float Beat=Sin(2.74f*T);
    const float Start=Ease(0.f,.45f,S.Arrival);
    const float Lift=Sat(Stomp+Drop*.42f);
    const float Kick=H*(1-.75f*B);
    const float RushShock=Spread(S.Rush/.23f);
    const float Weight=Drive*(1-Glide);
    const float Breath=Beat*Idle;
    const float Spine=1.28f*Breath-2.6f*Weight*Cos(2*Step)-15*Lock-11*Smash+10*Lift-
        8*Vow-6*Blast+6*Drop-3*RushShock;
    const float Pitch=.62f*Breath+1.12f*Sin(Step+.74f)*Weight+9*Stomp-4.4f*Smash-5*Kneel-
        Vow*4.6f+2.5f*Load+4*Blast-3*Snap;
    const float Roll=2.3f*Sin(Step+.8f)*Weight+Kick*3*(S.Side==2?-1.f:1.f);
    const float Sway=3.f*Weight*Cos(Step)+1.2f*Idle*Sin(T*1.09f);
    J[0]={{-14-6*Stomp+5*Smash-7*Blast-3*Kick+4*Vow,Sway,132+Spine},Pitch,0,Roll};
    J[1]={J[0].Place(-26,0,52+2.1f*Breath+3.1f*Load),Pitch*.68f,0,Roll*.82f};
    // The guide eye stays on its own gimbal. The trunk and jaw are free
    // to trail impacts rather than carrying the target off the brow.
    const float Tilt=Pitch*.36f+1.3f*Beat-4.8f*Weight*Cos(2*Step-.52f)+8*Stomp-8*Smash+
        5*Blast-11*Vow-6*Lock+5*Kick-3*Drop;
    const float Look=(3.4f*Sin(T*1.4f)+Weight*2*Cos(Step))*(1-Sat(A*2))+Kneel*3;
    const V Head=J[0].Place(81,0,15+2.6f*Breath+4*Kick+6*Load);
    J[2]={Head,Tilt,Look,Roll*.76f};
    J[3]={J[2].Place(54,0,22),Tilt*.55f,Look*.65f,Roll-7*T*K-51*Lock};
    J[4]={J[2].Place(-5,0,-15),Tilt-5-13*Load-11*Stomp-8*Start-5*Kick-7*Glide,Look,Roll};
    J[7]={J[0].Place(-96,0,-5),-23+16*Vow+4*Beat,
        K*(17*Sin(T*2.16f-.58f)+6*Sin(Step-1)*Weight),Roll};
    F.Centers[0]=J[3].Place(8);
    F.Centers[3]=J[0].Place(62,0,-20);
    F.Centers[4]=J[0].Place(-41,0,-17);
    F.Centers[5]=J[0].Place(8,0,-61);
    const float CycleHeat=.5f+.5f*Sin(6.1f*T);
    F.Power[0]=.78f+.24f*CycleHeat*K+1.2f*A+1.43f*Venting+(S.Enraged?.62f:0);
    F.Power[1]=Kneel>0?1.74f+Kneel+Kick:.66f+.24f*CycleHeat+.62f*H;
    F.Power[4]=.31f+1.41f*Load+1.78f*Blast+1.35f*Venting;
    F.Power[5]=.32f+1.5f*Hammer+2*Glide+Stomp+2*Smash;
    for(int I=0;I<2;++I)
    {
        const float Side=I?1.f:-1.f;
        const bool Armed=S.Side==I+1;
        const float Steam=Armed?Sat(Ease(0,.23f,A)+.5f*Venting):0.f;
        const float SpreadEar=Steam+Vow*.42f;
        const float Flick=Sin(T*(I?3.9f:4.2f)+Side*1.64f);
        J[5+I]={J[2].Place(32,Side*35,-16),Tilt*.6f+3*Stomp-4*Vow,Look*.48f+Side*(1+.35f*Stomp),Roll*.4f};
        // Rear-running cable loom forms the ear. Vent cap spins inside
        // its fixed circular socket so a moving target has a stable center.
        const float EarYaw=Side*(18+3*Flick+2*Weight*Sin(Step)-14*Steam+7*Glide);
        const float EarPitch=Pitch*.25f+7*Steam-8*Lock+3*Flick+4*Kick;
        J[8+I]={J[0].Place(71,Side*87,34+Steam*4-8*Lock+2*Flick),EarPitch,EarYaw,Roll*.4f};
        const V Port=J[8+I].Place(26);
        J[10+I]={Port,EarPitch,EarYaw,Side*K*(T*24+120*(A+Venting)*(Armed?1.f:0.f))};
        J[31+I]={J[8+I].Place(13-9*Steam,0,30+11*Steam),EarPitch-20*Steam,EarYaw,Roll*.4f};
        J[29+I]={J[1].Place(-7,Side*26,26+6*SpreadEar+3*Sin(T*2.1f+Side)*K-7*Blast),
                 Pitch*.62f+7,0,Roll*.55f+Side*(9+5*Load)};
        F.Flue[I]=J[29+I].Place(0,0,29);
        F.Centers[I+1]=J[10+I].Place(15);
        F.Power[2+I]=Armed&&S.Tell>0?1.66f+.37f*Sin(11*T)*K+1.03f*A+.62f*H:
            .67f+.24f*CycleHeat+.65f*(Armed?Venting:0.f)-.49f*Kneel;
    }

    // Five short bellows turn the trunk into a forward-facing injector.
    // A local ground guard preserves nozzle clearance through the deep kneel.
    V End=J[2].Place(47,0,-20);
    const float Curl=Sat(Load+Vow*.65f+Lock*.49f);
    constexpr float Down[5]={-68,-83,-77,-54,-12};
    constexpr float Blow[5]={-66,-75,-32,26,14};
    for(int I=0;I<5;++I)
    {
        const float Len=I<3?20.f:18.f;
        const float Flow=Sin(2.61f*T-.46f*I);
        float Angle=Mix(Down[I],Blow[I],Curl)+3.5f*Flow+2.1f*Cos(2*Step-.29f*I)*Weight;
        if(I<2)Angle+=Tilt*.27f;
        if(I>=3)Angle+=(6.f*Blast+6.f*Stomp+2.f*Kick);
        const float Guard=(19-End.Z)/Len;
        if(Sin(Angle*Rad)<Guard)Angle=std::asin(Limit(Guard,.9f))/Rad;
        const float Bend=Look*.49f+Sin(T*2.32f-.51f*I)*(6+I)*(1-.9f*Curl);
        const float Dist=std::sqrt(End.X*End.X+End.Y*End.Y);
        const float Margin=184-Dist;
        const float Need=Positive(Cos(Angle*Rad))*Len;
        const float Size=Margin<Need?Limit(Margin/Need,1.f):1.f;
        J[12+I]={End,Angle,Bend,Roll+4*Flow*K,Size<.46f?.46f:Size};
        End=J[12+I].Place(Len);
    }
    F.Tip[0]=End;
    // Opposing diagonal footfalls. Match exact ground speed through stance
    // including turn-in-place. Very high charge speeds use contact skates.
    const float Path=Speed>Stride*2.6f?Speed/2.6f:Stride;
    const float Plant=.55f*(Path>Stride?Stride/Path:1.f);
    const float Gain=Drive*(1-Glide);
    const float Ratio=(1-Plant)/Plant;
    for(int I=0;I<4;++I)
    {
        const float Side=I%2?1.f:-1.f;
        const bool Front=I<2;
        const V Root=Base(I);
        const float Gait=Loop(P+(I==0||I==3?.0f:.5f));
        const float Swing=Sat((Gait-Plant)/(1-Plant));
        const float Arc=Spread(Swing);
        const float Width=Swing*(1-Swing);
        const float Bias=Ratio/(1+18*Positive(Ratio-1.f)*Width);
        const float Sweep=Ease(0,1,Swing)-.5f-Bias*Width*(1-2*Swing);
        const float Track=(Gait<=Plant?.5f*Plant-Gait:Plant*Sweep)*Gain*Path;
        const float Prop=Speed>.01f?Track/Speed:0;
        const float Yaw=Limit(M.Turn*Prop/TurnArc,.49f);
        const float D=Front?1.f:-1.f;
        const float Up=Gain*Arc*Arc*17+(Front?33*Lift:2*Drop);
        const float XT=Limit(M.Forward*Prop,28.f);
        const float YT=Limit(M.Right*Prop,10.f);
        const V Shoe={Root.X*Cos(Yaw)-Root.Y*Sin(Yaw)+XT+7*Vow*D+(Front?11*Stomp:0),
          Side*(Root.Y*Side+3*Glide)+Root.X*Sin(Yaw)+Root.Y*(Cos(Yaw)-1)+YT,
          FootHeight+Up};
        const V Hip=J[0].Place(Front?58.f:-59.f,42*Side,-27);
        const V Travel=Shoe-Hip;
        const V Axis=Travel.Unit();
        const V Pole={D,.115f*Side,0};
        const V KneeDir=(Pole-Axis*Axis.Dot(Pole)).Unit();
        float Bend=std::sqrt(Positive(SegmentLen*SegmentLen-.25f*Travel.Dot(Travel)));
        Bend=10+Limit(Positive(Bend-10),19.f);
        const V Knee=(Hip+Shoe)*.5f+KneeDir*Bend;
        const int N=17+3*I;
        J[N]=Span(Hip,Knee,SegmentLen);
        J[N+1]=Span(Knee,Shoe,SegmentLen);
        J[N+2]={Shoe,Up>.001f?(Arc*Arc*Gain*(Swing-.5f)*28+(Front?7*Lift:0.f)):0,
            Side*(Front?5.f:7.f)+Yaw/Rad,0};
        if(Front)F.Tip[1+I]=J[N+1].Place(6,0,24);
        F.Planted[I]=(Gait<=Plant||Gain<.001f)&&Up<.001f&&Glide<.001f;
    }
}
}
