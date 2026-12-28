#pragma once
#include "ImpactMotion.h"

// Authored knee lengths, sole widths and ankle pivots are in local centimetres.
// This operates on a display copy only. The original joints, root, aim samples,
// tactical time, collision and the telescoping legs on flat levels are intact.
namespace RailSoles
{
using SightlineMotion::FJoint;
using SightlineMotion::Clamp;
using SightlineMotion::ToRadians;
using SightlineMotion::ToDegrees;

struct FGrade
{
    float X=0,Y=0,Rate=0,Low=0,High=0;
    float Height(float Q)const
    {
        return Rate*(Clamp(Q,Low,High)-Clamp(0,Low,High));
    }
    float Project(float A,float B)const{return A*X+B*Y;}
    // Support the whole sole over a concave ramp toe and touch the ridge,
    // rather than the chord between the ends, when stepping over a crest.
    float Chord(float Center,float Left,float Right,float& Tangent)const
    {
        const float L=Center+Left,H=Center+Right;
        Tangent=(Height(H)-Height(L))/(H-L);
        const float Edge=Clamp(High,L,H);
        return Height(Edge)+(Center-Edge)*Tangent;
    }
};

struct FBoot
{
    float Front,Half;
    bool Spurs;
    explicit FBoot(int Type)
    {
        const bool Heavy=ImpactMotion::Heavy(Type);
        const bool Slim=Type==1||Type==10||Type==19;
        Spurs=Type==0;
        Front=Heavy?29.f:Slim?19.f:23.f;
        Half=Heavy?13.5f:Slim?9.5f:10.5f;
    }
};

inline void Close(FJoint& Hip,FJoint& Shin,const FJoint& Foot)
{
    using SightlineMotion::At;
    const float X=Foot.X-Hip.X,Y=Foot.Y-Hip.Y,Z=Hip.Z-Foot.Z;
    // Unfold a short telescoping section when a downhill stride would
    // otherwise open a gap between the ankle and the end of the shin.
    const float D=std::sqrt(X*X+Z*Z+.0001f);
    const float Reach=std::sqrt(D*D+Y*Y);
    const float Grow=Clamp(Reach-80.f,0.f,4.f);
    const float Length=Reach>=84.f?Reach:82.f+Grow*Grow*.125f;
    const float R=-std::asin(Clamp(Y/Length,-.97f,.97f));
    const float Stretch=Length/82.f;
    const float A=40*Stretch*std::cos(R),B=42*Stretch*std::cos(R);
    const float Pitch=std::atan2(X,Z);
    Hip.Pitch=(Pitch+std::acos(Clamp((A*A+D*D-B*B)/(2*A*D),-1,1)))*ToDegrees;
    Hip.Roll=R*ToDegrees;
    Hip.Stretch=Stretch;
    Shin=At(Hip,0,0,-40*Stretch);
    Shin.Pitch=(Pitch-std::acos(Clamp((B*B+D*D-A*A)/(2*B*D),-1,1)))*ToDegrees;
    Shin.Roll=Hip.Roll;
    Shin.Stretch=Stretch;
}

inline void Articulated(const FGrade& G,const FBoot& Shape,FJoint& Hip,FJoint& Shin,FJoint& Foot)
{
    const float Yaw=Foot.Yaw*ToRadians;
    const float C=std::cos(Yaw),S=std::sin(Yaw);
    const float A=G.Project(C,S),B=G.Project(-S,C);
    const float Q=G.Project(Foot.X,Foot.Y);
    float M=0,Rise=0;
    // Reproject along the chamfered contact patch. The signed shift of the
    // sole is important at a crest where the ankle is already on the deck.
    for(int I=0;I<4;++I)
    {
        const float Cosine=1.f/std::sqrt(1.f+M*M);
        const float D=1.f/std::sqrt(1.f+M*M*A*A);
        const float X=A*D,Y=B*Cosine/D;
        const float Offset=10.f*M*Cosine+(Shape.Front-12.f)*.5f*X;
        const float U=std::abs(X),V=std::abs(Y);
        const float Spread=(Shape.Front+12.f)*.5f*U+Shape.Half*V-4.f*(U<V?U:V);
        const float Old=M;
        Rise=G.Chord(Q,Offset-Spread,Offset+Spread,M);
        if(std::abs(Old-M)<.0001f)break;
    }
    const bool Probe=Shape.Spurs && std::abs(G.Low-Q)<36;
    if(!Probe&&std::abs(Rise)+std::abs(M)<.00001f)return;
    const float P=std::atan(M*A);
    Foot.Z+=Rise+10*(std::sqrt(1.f+M*M)-1.f);
    Foot.Pitch+=P*ToDegrees;
    Foot.Roll-=std::atan(M*B*std::cos(P))*ToDegrees;
    if(Probe)
    {
        // Vanguard's twin toe spurs extend past the tread. Include their
        // low bevel when a toe is just starting to climb the next incline.
        float Extra=0;
        for(int I=0;I<4;++I)
        {
            const auto Tip=SightlineMotion::At(Foot,I&1?29.668f:29.758f,
                (I&2?-1.f:1.f)*(I&1?6.419f:5.524f),-8.724f);
            const float Dip=G.Height(G.Project(Tip.X,Tip.Y))-85-Tip.Z;
            if(Dip>Extra)Extra=Dip;
        }
        if(Extra+std::abs(Rise)+std::abs(M)<.00001f)return;
        Foot.Z+=Extra;
    }
    Close(Hip,Shin,Foot);
}

// A distant rig bakes the leg, ankle and foot into a single mesh. Intersect
// the eight corners along the leg's local extension, respecting the original
// swing clearance and the actual limits of the sloping interval.
inline void Rigid(const FGrade& G,const FBoot& Shape,FJoint& Hip)
{
    const float P=Hip.Pitch*ToRadians,R=Hip.Roll*ToRadians;
    const float C=std::cos(P),S=std::sin(P),V=std::cos(R),W=std::sin(R);
    const float Normal=C*V,Across=G.Project(S*V,-W);
    const float K=G.Rate*Across;
    const float Cur=85.f*Hip.Stretch;
    const float Base=85.f+Hip.Z+(S>=0?-12.f:Shape.Front)*S-Shape.Half*std::abs(W)*C-Cur*Normal;
    float Best=200.f;
    const float Deck=G.Height(G.High);
    float LastQ=0,LastZ=0;
    for(int Edge=0;Edge<=8;Edge++)
    {
        const int I=Edge&7;
        const float X=(I>=2&&I<=5?Shape.Front:-12.f)+
            (I==1||I==6?4.f:I==2||I==5?-4.f:0.f);
        const float Y=(I<=3?1.f:-1.f)*(Shape.Half-(I==1||I==2||I==5||I==6?0.f:4.f));
        const float Z=85.f+Hip.Z+S*X-C*W*Y-Base;
        const float Q=G.Project(Hip.X+C*X+S*W*Y,Hip.Y+V*Y);
        const float Length=(Z-G.Rate*(Q-Clamp(0,G.Low,G.High)))/(Normal+K);
        const float Hit=Q+Across*Length;
        const float Goal=Hit>=G.Low&&Hit<=G.High?Length:(Z-G.Height(Hit))/Normal;
        if(Goal<Best)Best=Goal;

        if(Edge&&std::abs(G.High)<120.f)
        {
            // A crest may contact the edge before either corner lands.
            const float Span=(Q-LastQ)*Normal+(Z-LastZ)*Across;
            if(std::abs(Span)>.00001f)
            {
                const float T=((G.High-LastQ)*Normal-(LastZ-Deck)*Across)/Span;
                const float Touch=(LastZ+(Z-LastZ)*T-Deck)/Normal;
                if(T>0&&T<1&&Touch<Best)Best=Touch;
            }
        }
        LastZ=Z;
        LastQ=Q;
    }
    Hip.Stretch=Clamp(Best/85.f,.58f,1.45f);
}

inline void Set(FGrade G,int Type,int Tier,FJoint (&Pose)[12],float Weight=1)
{
    G.Rate*=Weight;
    if(G.Rate<=0||Tier<0||Tier>2)return;
    const FBoot Shape(Type);
    for(int I=0;I<2;++I)
    {
        if(Tier==0)Articulated(G,Shape,Pose[I],Pose[6+I],Pose[8+I]);
        else Rigid(G,Shape,Pose[I]);
    }
}
}
