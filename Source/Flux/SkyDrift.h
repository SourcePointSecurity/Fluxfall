#pragma once
#include <cmath>
#include <initializer_list>

// Local centimetres about the landmark's pedestal. Sample at any wall-clock
// position, without accumulating per-frame displacement or using campaign RNG.
namespace SkyDrift
{
constexpr double Turn=6.283185307179586;
constexpr int Count=32;
struct FPoint
{
    double X,Y,Z;
    FPoint operator+(FPoint B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    FPoint operator-(FPoint B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    FPoint operator*(double A)const{return {X*A,Y*A,Z*A};}
};
inline double Wrap(double T){return T-std::floor(T);}
inline FPoint Ring(double Angle,double Radius,double Z)
{
    return {Radius*std::cos(Angle),Radius*std::sin(Angle),Z};
}
struct FFrame
{
    FPoint Position,U,V,W;
    FPoint At(double A,double B,double C)const{return Position+U*A+V*B+W*C;}
};
// Attachment locations match the four rotating Blender assemblies. Each set
// uses the same animated yaw as the rotor, including the timed boost.
inline FPoint Beacon(int Family,int Id)
{
    if(Family==0)return Ring(Id*Turn/3.,191.,81.);
    if(Family==1)return Id?FPoint{179.,Id==1?191.:-191.,48.}:FPoint{98.,0.,76.};
    if(Family==2)return Ring(Id*Turn/3.,221.,138.);
    return Id?Ring(Id*Turn/3.,117.,126.):FPoint{82.,0.,238.};
}
inline FFrame Motion(int Family,int Id,double Time)
{
    const double A=Wrap(.4139+Id*.61803398875),B=Wrap(.7491+Id*.41421356237);
    const double T=Wrap(Time/(4.62+A*3.8)+B);
    const double Spin=Turn*(A+T*(.68+.49*B));
    const double Wave=Turn*(3.*T+B);
    const double Envelope=.032+.968*std::sin(Turn*.5*T);
    FPoint At;
    double Roll,Pitch,Width,Depth,Altitude;
    if(Family==0)
    {
        // Small faceted paper lanterns ride the updraft.
        At=Ring(Spin*.68+A*Turn,264.+118.*B+52.*std::sin(Wave),349.+757.*T);
        Pitch=.12*std::cos(Wave);Roll=.15*std::sin(Wave);
        Width=Depth=8.+A*9.4;Altitude=Width*1.58;
    }
    else if(Family==1)
    {
        // A ring of bubbles expands as the escaping air rises.
        At=Ring(A*Turn+.125*std::cos(Wave),246.+75.*B+84.*T,176.+613.*T+T*T*85.);
        Pitch=1.4+.13*std::sin(Wave);Roll=.19*std::cos(Wave);
        Width=Depth=(8.+A*13.)*(.77+.55*T);Altitude=Width;
    }
    else if(Family==2)
    {
        // Leaves slide sideways before falling edge first.
        At=Ring(Spin,240.+T*171.+56.*std::sin(Wave),700.-546.*T+38.*std::cos(Wave));
        Roll=Wave+.31;Pitch=.6+.54*std::sin(Wave*.5);
        Width=15.+16.*A;Depth=Width*.46;Altitude=Width*.22;
    }
    else
    {
        // Folded paper sheets spiral above the telescope in alternating streams.
        At=Ring((Id%2?1.:-1.)*Spin,292.+103.*B+43.*std::cos(Wave),276.+548.*T+24.*std::sin(Wave));
        Roll=Wave*.42;Pitch=.65+.28*std::cos(Wave);
        Width=15.+A*10.;Depth=Width*.77;Altitude=Width*.36;
    }
    const FPoint Radial=Ring(Spin,1.,0.),Side={-Radial.Y,Radial.X,0.},Up={0.,0.,1.};
    const FPoint Along=Radial*std::cos(Pitch)+Up*std::sin(Pitch);
    const FPoint N=Up*std::cos(Pitch)-Radial*std::sin(Pitch);
    return {At,Along*(Width*Envelope),
        (Side*std::cos(Roll)+N*std::sin(Roll))*(Depth*Envelope),
        (N*std::cos(Roll)-Side*std::sin(Roll))*(Altitude*Envelope)};
}
template<typename Callback>
inline void Facets(int Family,const FFrame& F,Callback Emit)
{
    // A stable triangle order keeps UVs, colors, and topology reusable.
    auto Sheet=[&](FPoint A,FPoint B,FPoint C,FPoint D,int Shade)
    {
        Emit(A,B,C,Shade);Emit(C,D,A,Shade);
        Emit(C,B,A,Shade);Emit(A,D,C,Shade);
    };
    if(Family==0)
    {
        for(int J=0;J<5;++J)
        {
            const double A=Turn*J/5.,B=Turn*(J+1)/5.;
            const auto P=F.At(std::cos(A),std::sin(A),0),Q=F.At(std::cos(B),std::sin(B),0);
            const auto R=F.At(.52*std::cos(A),.52*std::sin(A),-.77),S=F.At(.52*std::cos(B),.52*std::sin(B),-.77);
            Emit(F.At(0,0,1),P,Q,1+J%2);Emit(P,R,S,J%2);Emit(P,S,Q,J%2);Emit(F.At(0,0,-1),S,R,3);
        }
    }
    else if(Family==1)
    {
        for(int J=0;J<8;++J)
        {
            const double A=Turn*J/8.,B=Turn*(J+1)/8.;
            Sheet(F.At(std::cos(A),std::sin(A),0),F.At(std::cos(B),std::sin(B),0),
                  F.At(.81*std::cos(B),.81*std::sin(B),0),F.At(.81*std::cos(A),.81*std::sin(A),0),J<3?1:J==6?2:0);
        }
    }
    else if(Family==2)
    {
        for(int Side:{-1,1})
        {
            auto A=F.At(-1,0,-.55),B=F.At(-.32,Side*.93,.05),C=F.At(1,0,.36),D=F.At(0,0,.72);
            auto E=F.At(.38,Side*.73,-.21);
            Sheet(A,B,E,D,Side<0?0:1);
            Emit(E,C,D,2);Emit(D,C,E,2);
        }
    }
    else
    {
        for(int J=0;J<3;++J)
        {
            const double X=J==0?-1.:J==1?-.12:.07;
            const double Y=J==2?1.:J==1?.07:-.12;
            Sheet(F.At(X,-1,.52*J),F.At(Y,-1,.52*(J+1)),
                  F.At(Y,0,.26*(J+1)-.68),F.At(X,0,.26*J-.68),J==1?3:0);
            Sheet(F.At(X,0,.26*J-.68),F.At(Y,0,.26*(J+1)-.68),
                  F.At(Y,1,-.15*J+.21),F.At(X,1,-.15*J+.36),J==1?3:1);
        }
    }
}
}
