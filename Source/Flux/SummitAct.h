#pragma once
#include <cmath>

// Portable local-space pose solver. Centimeters, +X forward, +Y right.
// Animation does not tick combat timers or change the gameplay facing.
namespace SummitAct
{
constexpr int Nacre=33,Anvil=34,Weaver=35,Capacity=32;
constexpr float Rad=.0174532925199433f,Half=3.14159265359f,Tau=2*Half;
inline int Parts(int Kind){return Kind==Nacre?27:Kind==Anvil?25:Kind==Weaver?29:0;}
inline float Bound(float X,float A=0,float B=1){return X<A?A:X>B?B:X;}
inline float Ease(float X){const float T=Bound(X);return T*T*(3-2*T);}
inline float Wave(float T){return std::sin(T);}
inline float Abs(float X){return std::abs(X);}
struct V
{
    float X=0,Y=0,Z=0;
    V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    V operator*(float S)const{return {X*S,Y*S,Z*S};}
};
inline float Length(V A){return std::sqrt(A.X*A.X+A.Y*A.Y+A.Z*A.Z);}
struct FNode
{
    V P;
    float Pitch=0,Yaw=0,Roll=0;
    float X=1,Y=1,Z=1;
    V Forward()const
    {
        const float C=std::cos(Pitch*Rad);
        return {C*std::cos(Yaw*Rad),C*Wave(Yaw*Rad),Wave(Pitch*Rad)};
    }
};
inline FNode Span(V A,V B,float Unit)
{
    const V D=B-A;
    const float L=Length(D);
    return {A,std::atan2(D.Z,std::sqrt(D.X*D.X+D.Y*D.Y))/Rad,std::atan2(D.Y,D.X)/Rad,0,L/Unit,1,1};
}
inline FNode Scaled(V P,float Pitch,float Yaw,float Roll,float Scale)
{
    return {P,Pitch,Yaw,Roll,Scale,Scale,Scale};
}
struct FState
{
    int Kind=Nacre,Phase=0,Tell=0,Lit=0,Broken=0;
    float Age=0,Step=0,Stride=0,Aim=0,Strike=0,Charge=0,Open=0,Flash=0;
};
struct FDrive
{
    float Turn=0,Guard=0,Hit=0,Major=0,Lock[2]={},Sag[2]={},Smash[2]={};
    bool Started=false;
    void Advance(const FState& I,float Dt)
    {
        const bool Snap=!Started||Dt<=0;
        const float Fast=Snap?1.f:1-std::exp(-32*Dt);
        const float Slow=Snap?1.f:1-std::exp(-15*Dt);
        Turn=Snap?I.Age:Turn+Dt*(1+.54f*float(I.Phase));
        const float Release=Ease(I.Strike/.42f);
        const float Cue=Ease(I.Charge);
        // Keep the exact critical line exposed for every vulnerable frame.
        // The hinged end travel and rebound are damped after the latch releases.
        Guard+=((I.Open>0?1.f:0.f)-Guard)*Slow;
        Hit+=(Bound(I.Flash*9)-Hit)*Fast;
        Major+=((I.Tell==4?Cue:0.f)-Major)*Slow;
        for(int J=0;J<2;++J)
        {
            const int Bit=1<<J;
            const bool Broken=(I.Broken&Bit)!=0;
            const bool Wants=I.Tell==J+1||I.Tell==3||I.Tell==4;
            const bool Active=(I.Lit&Bit)!=0||Wants;
            const float Load=Active&&!Broken?(.21f+.79f*Cue):0.f;
            const bool Attack=I.Strike>0&&!Broken&&(Active||Lock[J]>.09f||Smash[J]>.015f);
            Lock[J]+=(Load-Lock[J])*Fast;
            Sag[J]+=((Broken?1.f:0.f)-Sag[J])*Slow;
            Smash[J]+=((Attack?Release:0.f)-Smash[J])*Fast;
        }
        Started=true;
    }
};
struct FBall {V P;float R=0;};
struct FPose
{
    FDrive Drive;
    FNode J[Capacity];
    V Target[3],Muzzle[3];
    FBall Body[4];
    int Bodies=0;
};
struct FMotion
{
    float Time,Walk,Step,Open,Brace,Hurt,Phase,Pulse,Major;
};
inline void Emit(FPose& O,int Slot,V At,float Pitch,float Yaw,float Roll,float Offset)
{
    O.J[Slot+1]={At,Pitch,Yaw,Roll};
    O.Target[Slot]=At;
    O.Muzzle[Slot]=At+O.J[Slot+1].Forward()*Offset;
}
inline void NacrePose(const FState& I,FPose& O,const FMotion& A)
{
    const float T=A.Time;
    const float Bob=3*Wave(T*1.91f)+3*A.Walk*Wave(A.Step*2)-9*A.Hurt-10*A.Brace;
    const V Torso={-5*A.Hurt,0,198+Bob};
    const V Core={89-6*A.Hurt,0,218+Bob};
    O.J[0]={Torso,-2*A.Hurt,0,0};
    Emit(O,0,Core,I.Aim*.57f,0,5*Wave(T*2),34);
    O.J[8]={{-7,0,298+Bob},0,0,O.Drive.Turn*16};
    O.Body[0]={{-4,0,101+Bob*.4f},77};
    O.Body[1]={Torso,91};
    O.Body[2]={{-7,0,277+Bob},71};
    O.Bodies=3;
    for(int J=0;J<2;++J)
    {
        const float S=J?1.f:-1.f;
        const auto& D=O.Drive;
        const float L=D.Lock[J],Fire=D.Smash[J],Sag=D.Sag[J];
        const float W=Wave(T*2.35f+S);
        const V Mirror={103+22*L-18*Fire+6*Sag, S*(155+12*L+4*W),
            231+Bob+6*W+19*L-28*Fire-32*Sag};
        const float Aim=I.Aim*.82f-14*Sag;
        Emit(O,J+1,Mirror,Aim,-S*8,S*(14*W+31*Fire),31);
        O.J[6+J]=Scaled(Mirror,Aim,-S*8,S*(T*44+128*L+52*Fire),1+.085f*L-.07f*Sag);
        const float Spread=A.Open;
        O.J[4+J]={{136-88*Spread,S*(25.8f+48*Spread),Core.Z+6*Spread},
            0,S*(88*Spread),S*(5*Spread)};
        // Planted roller-foot sequence. Thigh/shin local X axes face the next joint.
        const float C=A.Step+float(J)*Half;
        const float Lift=Bound(Wave(C));
        const V Hip={-6,S*46,127+Bob*.75f};
        const V Ankle={1-29*std::cos(C)*A.Walk,S*51,23+21*A.Walk*Lift*Lift};
        const V Axis=Ankle-Hip;
        const float H=std::sqrt(Axis.X*Axis.X+Axis.Z*Axis.Z);
        const float Bend=std::sqrt(Bound(60*60-H*H*.25f,.25f,3600.f));
        const V Knee=(Hip+Ankle)*.5f+V{-Axis.Z/H*Bend,0,Axis.X/H*Bend};
        O.J[9+3*J]=Span(Hip,Knee,60);
        auto& Shin=O.J[10+3*J];
        Shin=Span(Knee,Ankle,60);
        // Resolve roll even as the shin approaches vertical. Keep the
        // embossed greave normal pointing out over the toes.
        const float Angle=Shin.Yaw*Rad;
        Shin.Roll=std::atan2(-Wave(Angle),-Wave(Shin.Pitch*Rad)*std::cos(Angle))/Rad;
        O.J[11+3*J]={Ankle,5*Lift*Wave(C*2)*A.Walk,S*6,0};
        const V Shoulder={-8,S*77,248+Bob};
        const V Elbow={22-9*L,S*(129+14*Fire),177+Bob+16*L-23*Sag};
        O.J[15+3*J]=Span(Shoulder,Elbow,92);
        O.J[16+3*J]=Span(Elbow,Mirror,101);
        O.J[17+3*J]={Shoulder,-9*Sag+4*L,0,S*(16+8*L)};
        // These fluted sails fan out behind the shell to signal the phase.
        O.J[21+J]={{-52,S*16,211+Bob},0,S*(5*W+8*A.Major),S*(2+2*W+3*A.Phase+5*L)};
        O.J[23+J]={{-47,S*55,168+Bob},-8*W-13*A.Walk,0,S*(7+3*W+8*A.Phase)};
        O.J[25+J]={{17,S*69,279+Bob},0,S*9,S*(18*W+52*L-15*Sag)};
    }
}
inline void AnvilPose(const FState& I,FPose& O,const FMotion& A)
{
    const float T=A.Time;
    const float Bounce=1.8f*Wave(T*3+I.Step)*A.Walk-6*A.Hurt-5*A.Brace;
    O.J[0]={{0,0,133+Bounce}};
    const V Core={111-5*A.Hurt,0,188+Bounce};
    Emit(O,0,Core,I.Aim*.32f,0,A.Time*10,31);
    O.J[8]={{-43,0,229+Bounce+5*A.Major},0,O.Drive.Turn*23,0};
    O.Body[0]={{14,0,98+Bounce},99};
    O.Body[1]={{4,0,180+Bounce},97};
    O.Body[2]={{-79,0,151+Bounce},77};
    O.Bodies=3;
    for(int J=0;J<2;++J)
    {
        const float S=J?1.f:-1.f;
        const auto& D=O.Drive;
        const float L=D.Lock[J],Fire=D.Smash[J],Sag=D.Sag[J];
        const float W=Wave(T*2.9f+S);
        // The over-center hammer follows its crown. The dropped piston
        // is the readable follow-through after the warning has ended.
        const float Extension=31*L-53*Fire-33*Sag;
        const V Ram={69+11*L,S*143,205+Bounce+Extension};
        const V Target=Ram+V{53,0,0};
        const float Tilt=I.Aim*.36f-6*Sag;
        Emit(O,J+1,Target,Tilt,-S*6,S*5*Fire,28);
        O.J[6+J]=Scaled(Target,Tilt,-S*6,S*(18*A.Time+98*L+82*Fire),1+.064f*L);
        O.J[4+J]={{151-19*A.Open,0,Core.Z+S*(24.74f+65*A.Open)},S*(19*A.Open),0,0};
        for(int K=0;K<2;++K)
        {
            // Step is signed distance divided by rolling radius for this rig.
            const float X=K?85.f:-85.f;
            O.J[9+2*J+K]={{X,S*82,64},-I.Step/Rad,0,0,1,.61f,1};
        }
        O.J[13+J]={{-123,S*46,224+Bounce},4*W+9*A.Phase,0,S*(7+7*A.Phase+13*A.Major)};
        O.J[15+J]={Ram,0,0,0};
        const V Axle={-53,S*120,229+Bounce};
        const V Yoke=Ram+V{0,0,29};
        O.J[17+J]=Span(Axle,Yoke,146);
        O.J[19+J]={{-85,S*105,166+Bounce},-7*A.Major,0,0};
        O.J[21+J]=Span({-27,S*111,138+Bounce},Ram+V{-18,0,-12},103);
        O.J[23+J]={{4,S*76,240+Bounce+9*L+2.2f*W},0,S*(10+5*A.Phase),0};
    }
}
inline void WeaverPose(const FState& I,FPose& O,const FMotion& A)
{
    const float T=A.Time;
    const float Float=10*Wave(T*1.72f)-10*A.Hurt-13*A.Brace+15*A.Major;
    const V Origin={0,0,224+Float};
    const V Core={84-6*A.Hurt,0,235+Float};
    O.J[0]={Origin,1.9f*Wave(T*1.91f),0,3*Wave(T*1.45f)};
    Emit(O,0,Core,I.Aim*.54f,0,T*23,32);
    O.J[8]={{-37,0,242+Float},13*Wave(T*.77f),14*Wave(T*.85f),O.Drive.Turn*13};
    O.Body[0]={{-4,0,165+Float},77};
    O.Body[1]={{1,0,245+Float},86};
    O.Bodies=2;
    for(int J=0;J<2;++J)
    {
        const float S=J?1.f:-1.f;
        const auto& D=O.Drive;
        const float L=D.Lock[J],Fire=D.Smash[J],Sag=D.Sag[J];
        const float W=Wave(T*2.24f+S);
        const V Spool={87+16*L-16*Fire+12*Sag,S*(134+8*W+7*L+8*Sag),
            250+Float+12*W+14*L-30*Sag-16*Fire};
        const float Tilt=I.Aim*.64f-9*Sag;
        Emit(O,J+1,Spool,Tilt,-S*8,S*14*W,29);
        O.J[6+J]=Scaled(Spool,Tilt,-S*8,S*(T*31+114*L+44*Fire),1+.067f*L-.03f*Sag);
        O.J[4+J]={{128-89*A.Open,S*(25+49*A.Open),Core.Z+5*A.Open},0,S*88*A.Open,S*11*A.Open};
        // Each side has a narrow crown lance, a swept wing and a split hem.
        for(int K=0;K<3;++K)
        {
            const float Sway=Wave(2.08f*T+S-.62f*float(K));
            const float Fold=7*Sway+4*A.Phase+6*L-12*Fire-11*Sag;
            const float Roll=K==0?50+Fold*.57f:K==1?9+Fold*.84f:-34+Fold;
            O.J[9+J*3+K]={{-21-float(K)*13,S*(40+6*float(K)),235+Float-float(K)*13},
                0,S*(6+8*Sway+9*L),-S*Roll};
        }
        V Anchor={-16,S*44,164+Float};
        for(int K=0;K<3;++K)
        {
            const float Bend=Wave(T*2.63f-float(K)*.85f+S);
            const float Dy=14+16*Bend+4*float(K)+8*A.Phase;
            const V End=Anchor+V{-17+8*Bend-12*A.Walk,S*Dy,-40+7*Bend};
            O.J[15+J*3+K]=Span(Anchor,End,48);
            Anchor=End;
        }
        O.J[21+J]=Span({1,S*53,246+Float},Spool,122);
        O.J[23+J]={{-2,S*61,185+Float},0,S*(7+7*W),-S*(14+9*W+6*L)};
        O.J[25+J]={{7,S*66,272+Float},S*4*W,-S*6,-S*(10*W+16*L)};
        const float Arc=T*1.4f+S*Half*.5f;
        O.J[27+J]={{9+7*Wave(Arc),96*std::cos(Arc),232+Float+102*Wave(Arc)},0,T*80,S*39*W};
    }
}
inline void Solve(const FState& I,FPose& O,float Dt)
{
    O.Drive.Advance(I,Dt);
    const FDrive& D=O.Drive;
    const float Open=I.Open>0?.77f+.23f*D.Guard*Ease(I.Open*6):0.f;
    const FMotion A={I.Age,Bound(I.Stride),I.Step,Open,D.Guard,D.Hit,float(I.Phase),Wave(I.Age*9),D.Major};
    switch(I.Kind)
    {
        case Nacre:NacrePose(I,O,A);break;
        case Anvil:AnvilPose(I,O,A);break;
        case Weaver:WeaverPose(I,O,A);break;
        default:O.Bodies=0;break;
    }
}
struct FLight
{
    int Tone,Level;
    V Color;
};
// R255 G53 B92 is the animated enamel. Only these six sections allocate a MID.
inline int Channel(int N){return N==1?0:N==2||N==6?1:N==3||N==7?2:N==8?3:-1;}
inline FLight Signal(const FState& I,const FPose& O,int N)
{
    const int C=Channel(N);
    const V Idle=I.Kind==Nacre?V{.15f,.93f,1.f}:I.Kind==Anvil?V{1.f,.22f,.06f}:V{.56f,.26f,1.f};
    const int J=C==2?1:0;
    const bool Broken=(I.Broken&(1<<J))!=0;
    const bool Lit=(I.Lit&(1<<J))!=0||I.Tell==3||I.Tell==4||I.Tell==J+1;
    const int Tone=C==0?(I.Open>0?1:2):C==3?(I.Phase==2?3:I.Phase==1?4:0):
        Broken?2:O.Drive.Smash[J]>.2f?3:Lit?(I.Charge>.82f?5:4):0;
    const float Level=Tone==1?4.6f+.5f*Wave(I.Age*7):Tone==2?.068f:Tone==3?3.5f:
        Tone==4||Tone==5?2.9f+2*O.Drive.Lock[J]+.45f*Wave(I.Age*12):1.44f;
    const V Color=Tone==1?V{.29f,1.f,.84f}:Tone==2?V{.38f,.45f,.62f}:Tone==3?V{1.f,.085f,.025f}:
        Tone==4?V{1.f,.57f,.062f}:Tone==5?V{1.f,.91f,.55f}:Idle;
    const int L=int((C==3?.56f:N>=6?.77f:1.f)*Level*10+.5f);
    return {Tone,L,Color*(float(L)*.1f)};
}
}
