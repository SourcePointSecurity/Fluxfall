#pragma once

#include <cmath>

// Shared sampler for live Unreal attachments, Blender's pose keys and the
// portable art study. Each joint is relative to a real host socket or an
// earlier overlay joint. No links are derived from a gameplay hit sample.
namespace HighcourtArt::Motion
{
inline constexpr int Cast=36,MaxLinks=40;
struct FTriple
{
    double X,Y,Z;
};
struct FKey
{
    double Pitch,Yaw,Roll,X,Y,Z;
    void Add(const FKey& Move,double Weight)
    {
        Pitch+=Weight*Move.Pitch;
        Yaw+=Weight*Move.Yaw;
        Roll+=Weight*Move.Roll;
        X+=Weight*Move.X;
        Y+=Weight*Move.Y;
        Z+=Weight*Move.Z;
    }
};
struct FLink
{
    int Parent,Socket,Mask,Count,Sections;
    double Rate,Delay;
    FTriple At,Spin;
    FKey Track[7];
};
struct FCard
{
    int Chassis,Element,Count,Triangles,Sections;
    double Size;
    FTriple Low,High;
    unsigned int Ink[14];
    const FLink* Link;
};
struct FBox
{
    FTriple Center,Half;
};
inline double Limit(double T){return T<=0?0.:T>=1?1.:T;}
inline double Ease(double T){T=Limit(T);return T*T*(3.-2.*T);}
inline double Larger(double A,double B){return A>B?A:B;}
inline bool Valid(int Id){return Id>=0&&Id<Cast;}
inline double Fade(double Value,double Goal,double Dt,double Rise,double Release)
{
    return Value+(Goal-Value)*(1.-std::exp(-Dt*(Goal>Value?Rise:Release)));
}
// Movement and attacks may be paused separately. The caller supplies
// elapsed simulation seconds. The response is independent of render rate.
inline void Follow(float (&Signal)[5],float (&Cover)[4],const float (&Goal)[4],
    double Tell,double Strike,double Open,double Surge,int Phase,double Dt,bool Initial)
{
    const double Input[5]={Limit(Tell),Limit(Strike),Limit(Open),Limit(Surge),Limit(.5*Phase)};
    const double Attack[5]={28.,55.,22.,13.,2.6};
    const double Decay[5]={11.,12.,9.,7.,2.6};
    for(int J=0;J<5;++J)
        Signal[J]=float(Initial?Input[J]:Fade(Signal[J],Input[J],Dt,Attack[J],Decay[J]));
    for(int J=0;J<4;++J)
        Cover[J]=float(Initial?Goal[J]:Fade(Cover[J],Goal[J],Dt,18.,3.8));
}
inline FBox Clearance(const FCard& Card,int Sector)
{
    // Sample outboard regions, leaving the center to the existing chassis
    // travel test. A lintel folds the crown without collapsing both arms.
    FTriple L=Card.Low,H=Card.High;
    const double Width=Larger(-L.Y,H.Y);
    const double Height=H.Z-L.Z;
    if(Sector==0)H.Y=-.54*Width;
    if(Sector==1)L.Y=.54*Width;
    if(Sector==2)L.Z=H.Z-.28*Height;
    if(Sector==3){
        H.X=L.X*.51;
        L.Y*=.69;
        H.Y*=.69;
    }
    if(Sector!=2)L.Z+=Height*.11;
    const double Pad=3.8*Card.Size;
    return {{.5*(H.X+L.X),.5*(H.Y+L.Y),.5*(H.Z+L.Z)},
            {Larger(2.,.5*(H.X-L.X)+Pad),Larger(2.,.5*(H.Y-L.Y)+Pad),Larger(2.,.5*(H.Z-L.Z)+Pad)}};
}
inline FKey Sample(const FLink& L,double Time,double Rotor,
    const float (&Signal)[5],const float (&Cover)[4])
{
    double Tucked=0.;
    for(int K=0;K<4;++K)if(L.Mask&(1<<K))Tucked=Larger(Tucked,Cover[K]);
    Tucked=Ease(Tucked);
    const double Room=1.-.91*Tucked;
    const double T=Time*L.Rate-L.Delay*5.7;
    const double Idle=.81*std::sin(T)+.19*std::sin(T*1.71+.64);
    const double Tell=Ease((Signal[0]-L.Delay)/(1.-L.Delay));
    const double Strike=Ease(Signal[1]);
    const double Open=Ease(Signal[2]);
    const double Surge=Ease(Signal[3]);
    FKey K{0.,0.,0.,L.At.X,L.At.Y,L.At.Z};
    K.Add(L.Track[0],Idle*(1.-.68*Tell)*(1.-.41*Open)*Room);
    K.Add(L.Track[1],Tell*(1.-Open)*(1.-.84*Strike)*Room);
    K.Add(L.Track[2],Strike*(1.-.68*Open)*Room);
    K.Add(L.Track[3],Open*Room);
    K.Add(L.Track[4],Surge*(1.-.54*Open)*Room);
    K.Add(L.Track[5],Signal[4]*Room);
    K.Add(L.Track[6],Tucked);
    if(L.Spin.X!=0.)K.Pitch+=std::fmod(Rotor*L.Spin.X,360.);
    if(L.Spin.Y!=0.)K.Yaw+=std::fmod(Rotor*L.Spin.Y,360.);
    if(L.Spin.Z!=0.)K.Roll+=std::fmod(Rotor*L.Spin.Z,360.);
    return K;
}
inline double Rate(const float (&Signal)[5])
{
    return 1.+.91*Signal[0]+.64*Signal[1]-.78*Signal[2]+.33*Signal[3]+.18*Signal[4];
}
}
