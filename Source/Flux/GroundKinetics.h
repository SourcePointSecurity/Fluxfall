#pragma once
#include <cmath>

// Deterministic miniature articulated rigs. Units cm, angles degrees.
// FEscortPose and the standalone pose sweep share exactly this solver.
namespace GroundKinetics
{
constexpr float Pi=3.14159265359f,Rad=Pi/180.f,Tau=2*Pi;
constexpr int MaxJoints=26;
constexpr int Rime=6,Brim=7,Mica=9;
constexpr bool NewRig(int Id){return Id==Rime||Id==Brim||Id==Mica;}
constexpr int Count(int Id){return NewRig(Id)?(Id==Rime?24:26):Id==2?26:(Id==1||Id==5?22:0);}
constexpr int Feet(int Id){return Id==2?6:4;}
constexpr float Stride(int Id){return Id==Rime?67.f:Id==Brim?38.f:Id==Mica?46.f:Id==1?63.f:Id==2?41.f:70.f;}
constexpr int Channel(int Id,int J)
{
    if(NewRig(Id))return J==2||J==3?0:(J==0||J==4||J==5||J==(Id==Brim?25:22))?1:-1;
    return J==2||J==3?0:(J==4||J==5||(Id==2?J==6:J==0))?1:-1;
}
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
struct Frame
{
    Joint Parts[MaxJoints]{};
    V Tip;
    float Face=0,Lamp=0;
    bool Planted[6]{};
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
inline V Foot(int Id,int I)
{
    const float S=I%2?1.f:-1.f;
    if(Id==2)return {24.f*(1-I/2),34*S,4};
    if(Id==1)return {I<2?24.f:-24.f,14*S,6};
    if(Id==Rime)return {I<2?18.f:-18.f,12.75f*S,I<2?5.1f:5.4f};
    if(Id==Brim)return {I<2?13.6f:-13.6f,20.25f*S,2.9f};
    if(Id==Mica)return {I<2?14.f:-14.f,13.8f*S,4.5f};
    return {I<2?17.f:-16.f,11*S,5};
}
inline float Length(int Id,bool Front)
{
    if(Id==Rime)return Front?18.f:20.f;
    if(Id==Brim)return Front?10.7f:11.2f;
    if(Id==Mica)return Front?14.7f:16.f;
    return Id==2?20.f:Id==1?23.f:Front?16.f:20.f;
}

#include "PartnerGround.inl"

template<typename Pose>
inline void Solve(Frame& F,const Pose& P)
{
    const int Id=P.Id;
    if(!Count(Id))return;
    if(NewRig(Id)){SolvePartner(F,P);return;}
    auto* J=F.Parts;
    const bool Ram=Id==1,Bug=Id==2,Hare=Id==5;
    const float T=P.Time;
    const float Detail=P.Reduced?.38f:1.f;
    const float Air=Sat(P.Air);
    const float Travel=Sat(P.Move)*(1-Air);
    const float Slow=(1-Travel)*(1-Air);
    const float Spin=Limit(P.Pivot,1)*Stride(Id)*4.1f;
    const float GroundSpeed=P.Speed+std::abs(Spin);
    const float TurnWeight=Ease(2,35,std::abs(Spin))*(1-Air);
    const float TravelShare=GroundSpeed>.001f?P.Speed/GroundSpeed:1.f;
    const float TurnShare=GroundSpeed>.001f?Spin/GroundSpeed:0.f;
    const float Radius=Ram?30.f:Bug?36.f:24.f;
    const float Progress=Loop(P.Stride);
    const float Step=Tau*Progress;
    const float Breath=Sin(T*2.7f);
    const float Fleck=Ease(.3f,.81f,Sat(P.Settle))*Slow;
    const float Strike=Sat(P.Strike),Since=1-Strike;
    const float Release=Ease(.02f,.25f,Since)*(1-Ease(.25f,.96f,Since));
    const float Prep=Sat(Ease(.02f,.98f,P.Wind)+(1-Ease(0,.36f,Since)));
    const float EaseOut=1-Ease(.7f,1.f,Since);
    const float Alert=Sat(Prep+Release+.25f*EaseOut);
    const float Ring=1-Sat(P.Call);
    const float Call=Ease(0,.23f,Ring)*(1-Ease(.48f,1,Ring));
    const float Happy=1-Sat(P.Joy);
    const float Joy=Ease(0,.18f,Happy)*(1-Ease(.55f,1,Happy));
    const float Bounce=Joy*(.5f-.5f*Cos(Tau*Happy*2));
    const float K=Detail*(1-.55f*Alert);
    const float Wobble=K*Slow*Sin(2*T+1);
    const float Sniff=Sin(4.4f*T)*.5f+.5f;
    const float Cock=K*Fleck*Ease(.57f,.97f,Sniff)*Sin(T*1.48f);
    const float Aim=Limit(P.Yaw,58)*.61f;
    const float Look=Limit(P.Pitch,40)*.54f;
    const float Hop=Hare?Travel*Ease(.24f,.62f,Progress)*(1-Ease(.68f,.985f,Progress)):0.f;
    const float Lift=Hare?9*Hop:Travel*(1-Cos(2*Step))*(Ram?1.45f:.64f);
    const float Tilt=Hare?Travel*Sin(Step-.52f)*8:Travel*Sin(2*Step)*(Ram?3:1.4f);
    const float Height=Ram?47.f:Bug?24.f:33.f;
    const float BodyZ=Height+Lift+Detail*(.87f*Breath*Slow+Bounce*4)+Air*2
        -(Ram?5:Bug?3:4)*Prep+Release*(Bug?1.f:2.8f);
    const float BodyX=(Hare?-4.f:0.f)+(Ram?-5.f:Bug?-1.6f:-3.f)*Prep+
        (Ram?8.f:Bug?-2.5f:2.6f)*Release;
    const float Pitch=Tilt+K*Breath*(1-Travel)+3*Call+Detail*Bounce*6-4*Air+
        (Ram?-7.f:Bug?-2.f:7.f)*Prep+(Ram?9.f:Bug?-2.f:4.f)*Release;
    const float Roll=2.7f*Sin(Step)*Travel+Wobble*1.6f+K*(Call*4+Joy*Sin(T*13)*3);
    J[0]={{BodyX,0,BodyZ},Pitch,0,Roll};
    const V Spot=J[0].Place(Ram?33.f:Bug?25.f:22.f,0,Bug?3.f:19.f);
    const V Face=Spot+V{Ram?(4*Release+3*Prep):2*Release,0,
        (Hare?2.f:1.f)*Call+1.8f*Bounce-(Ram?5:1)*Prep};
    const float HeadYaw=Aim+K*(Sin(T*1.37f)*5+Cock*7+Call*5);
    const float HeadPitch=Limit(Look+Pitch*.43f+(Bug?4.f:7.f)*Call+K*2*Breath+
        (Ram?-24.f:Bug?5.f:9.f)*Prep+(Ram?4.f:Bug?-5.f:6.f)*Release-3*Cock+4*Bounce,34);
    const float HeadRoll=K*(Cock*12+Call*10-4*Sin(3*Happy*Tau)*Joy)-Roll*.3f;
    J[1]={Face,HeadPitch,HeadYaw,HeadRoll};
    // Silver catchlights live in the same joint as each optical pupil.
    // Keep a sliver visible on a blink; never invert the component.
    const float Blink=Loop(T*.267f+Id*.19f);
    const float Shut=Ease(.91f,.935f,Blink)*(1-Ease(.94f,.978f,Blink))*(1-Alert);
    const float Lid=1-.89f*Shut;
    for(int I=0;I<2;++I)
    {
        const float S=I?1.f:-1.f;
        const float EyeX=Ram?14.f:Bug?11.8f:13.5f;
        const float EyeY=Ram?9.2f:Bug?7.9f:9.1f;
        const float EyeZ=Ram?1.9f:Bug?.55f:.9f;
        J[2+I]={J[1].Place(EyeX,S*EyeY,EyeZ),HeadPitch*.9f,HeadYaw+S*(Bug?8:19),
                HeadRoll+(Joy*13+Release*4-Prep*14)*S,1,1+.12f*Joy,Lid*(1-.22f*Prep+.18f*Call)};
    }
    const float Wag=Sin(5*T)+Joy*Sin(19*T)*2;
    const float Flash=Sat(P.Flash);
    F.Face=1.06f+Flash*(.31f*Call+.15f*Breath+.25f*Joy);
    F.Lamp=.37f+.35f*Call+Flash*(.15f*Breath+1.39f*Prep+2.17f*Release+.56f*Joy);
    if(Bug)
    {
        // Clamshell doors expose a telescoping loader. An annular race
        // indexes with the firing lift before recoil returns the tray.
        const float Open=Sat(Prep+.86f*EaseOut+.8f*Release+.29f*Call+.2f*Bounce);
        for(int I=0;I<2;++I)
        {
            const float S=I?1.f:-1.f;
            J[4+I]={J[0].Place(-7,S*10,6),Pitch-5*Open,0,Roll+S*(3+53*Open)};
        }
        const float Extend=Ease(.37f,.93f,Open);
        const V Deck=J[0].Place(-15+9*Extend-4*Release,0,11+25*Open);
        J[6]={Deck,Pitch+3+Open*(Limit(Look,9.f)+4)-5*Release,HeadYaw*.43f*Extend,0,
            .63f+.37f*Extend,.54f+.46f*Ease(.16f,.66f,Open),1};
        J[7]=Span(J[0].Place(-11,0,1),Deck,21);
        F.Tip=J[6].Place(35,0,0);
    }
    else
    {
        J[7]=Span(J[0].Place(Ram?11.f:8.f,0,5),Face,Ram?25.f:18.f);
        for(int I=0;I<2;++I)
        {
            const float S=I?1.f:-1.f;
            const float Flick=K*Sin(T*(I?7.25f:5.32f)+2*S);
            if(Ram)
            {
                const float Extend=1+.12f*Prep+.07f*Release;
                J[4+I]={J[1].Place(-4,S*13,5),HeadPitch+12*Prep-17*Release+2*Wobble,
                    HeadYaw+S*4,HeadRoll-S*(6*Prep+2*Bounce),Extend,Extend,Extend};
                J[20+I]={J[1].Place(-8,S*12,-3),HeadPitch+14+Flick*8,HeadYaw-S*16,
                    HeadRoll+S*(Flick*6+22*Call-27*Prep)};
            }
            else
            {
                // The longer ear trails, snaps upright to arc and relaxes.
                const float Bend=11+Travel*28+7*Air+9*Hop-9*Call-13*Prep+22*Release;
                J[4+I]={J[1].Place(-3,S*6,11),HeadPitch*.52f+Bend+(I?10.f:-3.f)+4*Flick,
                    HeadYaw,HeadRoll+S*(14+7*Flick+3*Sin(Step)*Travel-6*Prep+15*Release+11*Joy)};
                J[20+I]={J[1].Place(9,S*12,-8.2f),HeadPitch-2+Flick*5,HeadYaw-S*(26+4*Wag),
                       HeadRoll+S*(Wobble*6+Call*17-18*Prep+18*Release)};
            }
        }
        J[6]={J[0].Place(Ram?-31.f:-23.f,0,4),Pitch-19+Wobble*6-9*Call+8*Sin(Step)*Travel,
            K*(Wag*12+8*Call),-Roll};
        F.Tip=Ram?J[1].Place(19,0,9):J[1].Place(17,0,10);
    }

    // The escort advances by actual distance, capped at 4.1 cycles/s.
    // Shorten stance as speed rises, before the paw runs out of reach.
    const float LengthNow=Stride(Id)>GroundSpeed/4.1f?Stride(Id):GroundSpeed/4.1f;
    const float BasePlant=Hare?.36f:Bug?.48f:.51f;
    const float ReachMax=Bug?34.f:Ram?61.f:65.f;
    const float RadiusAt=Radius*(Bug?.17f:Ram?.25f:.31f);
    const float RotationLimit=std::abs(TurnShare)*TurnWeight>.001f?
        1.77f*RadiusAt/(BasePlant*std::abs(TurnShare)*TurnWeight):LengthNow;
    const float MaxArc=ReachMax<RotationLimit?ReachMax:RotationLimit;
    const float Plant=BasePlant*(MaxArc<LengthNow?MaxArc/LengthNow:1);
    const float Ratio=(1-Plant)/Plant;
    const float Extra=Ratio-(1-BasePlant)/BasePlant;
    for(int I=0;I<Feet(Id);++I)
    {
        const float S=I%2?1.f:-1.f;
        const bool Front=I<2;
        const V Base=Foot(Id,I);
        const float Shift=Hare?(Front?.115f:.81f)+(I%2)*.042f:((I%2)^(I/2%2))*.5f;
        const float Cycle=Loop(Progress+Shift);
        const float Swing=Sat((Cycle-Plant)/(1-Plant));
        const float Arch=Sin(Pi*Swing);
        const float Arc=Arch*Arch;
        // C1 return. Match rearward velocity at both ends but attenuate
        // overshoot in the middle of the swing even at a flat-out sprint.
        const float Width=Swing*(1-Swing);
        const float Gain=Ratio/(1+17*Extra*Width);
        const float Return=Ease(0,1,Swing)-.5f-Gain*Width*(1-2*Swing);
        const float Course=Cycle<=Plant?.5f*Plant-Cycle:Plant*Return;
        const float March=Course*LengthNow*Travel*TravelShare;
        const float YawStep=Limit(Course*LengthNow*TurnShare*TurnWeight/Radius,Bug?.17f:Ram?.25f:.31f);
        const float Rise=Arc*TurnWeight*(Ram?6.7f:Bug?5.6f:7.2f);
        const float Jump=Rise+(Hare?(Front?6.f:7.8f):Bug?5.3f:8.2f)*Travel*Arc+Air*(Bug?4.f:8.4f)+Arc*Hop*5;
        const float HighKick=(Ram&&Front?Prep*(1-I)*6:0)+Bounce*(Front?4:1);
        const float Terrain=Limit(P.FootZ[I],12.f)*(1-Air);
        // Stagger the tripod and tuck the forefeet outside the spring hocks.
        const float Reach=Bug?Base.X*.26f*Travel:Hare?(Front?5.f:-9.f)*Travel:(Front?2.f:-2.f)*Travel;
        const float Tuck=Bug?0.f:Front?-4.f:2.f;
        const float Wide=Base.Y+(Bug?0.f:2.f)*S*TurnWeight;
        const V GroundAnchor={Base.X*Cos(YawStep)-Wide*Sin(YawStep),
                              Base.X*Sin(YawStep)+Wide*Cos(YawStep),Base.Z};
        const V Heel=GroundAnchor+V{March+Reach+Tuck*Air+Release*(Ram?4.f:0.f),
            S*(Air*2+Arc*Travel*(Bug?6.f:1.f)+(Hare&&!Front?Travel*3.5f:0.f)),Jump+HighKick+Terrain};
        const V Socket=Bug?J[0].Place(Base.X*.72f,S*13,0):
            J[0].Place((Front?1.f:-1.f)*(Ram?19.f:13.f),Base.Y+(Hare&&!Front?S*3:0),Ram?-1:Front?0.f:1.f);
        const float Len=Length(Id,Front);
        const V Axis=Heel-Socket;
        const V Direction=Axis.Unit();
        const V Pole=Bug?V{0,S*.55f,1}:V{Front||Hare?1.f:-1.f,S*(Hare&&!Front?.31f:.07f),.04f};
        const V Guide=(Pole-Direction*Direction.Dot(Pole)).Unit();
        const float Sqr=Len*Len-Axis.Dot(Axis)*.25f;
        const float MinBend=Bug?5.f:3.4f;
        const float Bend=std::sqrt(Sqr>MinBend*MinBend?Sqr:MinBend*MinBend);
        V Knee=(Heel+Socket)*.5f+Guide*Bend;
        if(Hare&&!Front)
        {
            if(Knee.X>-6)Knee.X=-6;
            if(Knee.Z<Terrain+14.f)Knee.Z=Terrain+14.f;
        }
        const int N=8+3*I;
        const V Side=Bug?V{1,0,0}:V{0,1,0};
        J[N]=Span(Socket,Knee,Len,Side);
        J[N+1]=Span(Knee,Heel,Len,Side);
        J[N+2]={Heel,Jump>0?(Arc*Travel*(Swing-.5f)*24-Air*11):0,
            S*(Bug?90.f-Base.X*.69f:Front?6.f:8.f)+YawStep/Rad,0};
        F.Planted[I]=(Cycle<=Plant||(Travel<.001f&&TurnWeight<.001f))&&Jump+HighKick<.001f;
    }
}
}
