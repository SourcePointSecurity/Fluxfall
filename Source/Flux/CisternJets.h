#pragma once
#include <cmath>

// Pure local-space geometry. No reads of the game clock, frame rate or RNG.
// +X is away from the wall. Z is in cm and the source plane is 556 cm high.
namespace CisternJets
{
constexpr double Tau=6.283185307179586;
constexpr double Gravity=980.;
constexpr double DropTime=1.015;
struct FPoint
{
    double X,Y,Z;
    FPoint operator+(FPoint D)const{return {X+D.X,Y+D.Y,Z+D.Z};}
    FPoint operator-(FPoint D)const{return {X-D.X,Y-D.Y,Z-D.Z};}
    FPoint operator*(double S)const{return {X*S,Y*S,Z*S};}
};
struct FVertex
{
    FPoint Pos;
    double U,V,White,Shade;
};
inline double Positive(double A){return A>0.?A:0.;}
inline double Cycle(double T){return T-std::floor(T);}
inline double Height(double T)
{
    // The initial jet emerges with a small downward velocity before free fall.
    constexpr double Initial=(548.-.5*Gravity*DropTime*DropTime)/DropTime;
    return 551.-T*(Initial+.5*Gravity*T);
}
inline FVertex Stream(double Across,double Phase,double Offset,int Jet,bool Clock)
{
    const double Elapsed=Phase*DropTime;
    const double Lobe=std::cos(Across*2.2+Jet*1.19);
    const double Bend=std::sin(Phase*4.+Jet*3.13+Offset);
    const double Center=(Jet-2)*48.;
    const double Skew=(2-Jet)*Phase*1.12;
    const double X=6.+(Clock?31.:39.)*Phase+(3.2+Lobe*2.)*Phase*Phase+1.8*Bend+Lobe;
    const double Y=Center+Across*(21.-3.4*Phase)+Skew+1.43*Bend;
    const double Foam=.042+.39*std::pow(Phase,8.)+.26*std::pow(std::abs(Across),5.);
    return {{X,Y,Height(Elapsed)},Across*.23+Jet*.69,Phase*2.52+Jet*.179,Foam,.8+Lobe*.21};
}
inline FPoint Rotate(double X,double Y,double Z,double A)
{
    const double C=std::cos(A),S=std::sin(A);
    return {X*C-Y*S,Y*C+X*S,Z};
}
template<class T> inline void Wall(T& Out,int Tier,double Offset,bool Clock)
{
    const int Rows=Tier==2?18:9,Width=Tier==2?6:3;
    for(int J=0;J<5;++J)for(int K=0;K<Rows;++K)for(int L=0;L<Width;++L)
    {
        auto S=[&](int X,int Y){return Stream(2.*X/Width-1.,double(Y)/Rows,Offset,J,Clock);};
        Out.Quad(S(L,K),S(L+1,K),S(L+1,K+1),S(L,K+1));
    }
    // A thin, rippled fan of foam extends away from the foot of each sheet.
    for(int J=0;J<28;++J)
    {
        auto P=[&](int I,int K)->FVertex
        {
            const double U=I/28.,Sine=std::sin(U*Tau*6.+Offset);
            return {{2.+K*(75.+5.*Sine),259.*(U-.5),1.7+.67*Sine+K*.8},U*2.,K*.69,K?.29:.85,1.};
        };
        Out.Quad(P(J,0),P(J,1),P(J+1,1),P(J+1,0));
    }
}
template<class T> inline void Tower(T& Out,int Tier,bool Clock)
{
    // Clock: six carved lips feed the glazed cups. Reservoir: shorter,
    // narrower releases fall from sockets above the drainage channel.
    const int N=Tier==2?13:7,W=Tier==2?5:3;
    for(int J=0;J<6;++J)
    {
        const double Angle=Tau*(J+(Clock?0.:.5))/6.;
        const auto P=[&](int Row,int X)->FVertex
        {
            const double T0=double(Row)/N,U=2.*X/W-1.;
            const double Radius=Clock?264.-21.*T0+8.*std::sin(Tau*.5*T0):296.+18.*T0;
            const double Z=(Clock?304.:88.)-(Clock?172.:83.)*T0*T0;
            const double Flute=1.71*std::cos(4.2*U+J*1.67);
            const auto Q=Rotate(Radius+Flute,(Clock?11.6:7.1)*U*(1.-.12*T0),Z,Angle);
            return {Q,U*.29+J*.51,T0*1.46,.16+.62*T0*T0*T0,.91+.09*Flute};
        };
        for(int I=0;I<N;++I)for(int K=0;K<W;++K)
            Out.Quad(P(I,K),P(I,K+1),P(I+1,K+1),P(I+1,K));
    }
}
template<class T> inline void Drop(T& Out,FPoint Center,FPoint Across,FPoint HeightVector,double Brightness)
{
    const auto P=[&](double X,double Y)->FVertex
    {
        return {Center+Across*X+HeightVector*Y,X*.125,Y*.122,Brightness,1.18};
    };
    Out.Quad(P(-1,0),P(0,1),P(1,0),P(0,-1));
}
template<class T> inline void Spray(T& Out,double Time,double Offset,bool Hero,bool Clock)
{
    // Ballistic arcs parameterized by time of flight. Keep topology stable
    // while recycling droplets, and shrink at each birth and landing.
    const int Count=Hero?36:55;
    for(int J=0;J<Count;++J)
    {
        const double Key=J*2.3999632+Offset;
        const double Duration=.34+.127*std::sin(Key*1.36);
        const double T0=Cycle(Time/Duration+J*.671927);
        const double T=T0*Duration;
        const double Z=.5*Gravity*T*(Duration-T);
        const double Scale=.21+std::sin(T0*Tau*.5)*(.92+.39*std::cos(Key*3.3));
        if(Hero)
        {
            const double Angle=Tau*((J%6)+(Clock?0.:.5))/6.;
            const double Radius=(Clock?243.:313.)+(.14+T0)*(Clock?16.:21.)*std::cos(Key);
            const auto Spot=Rotate(Radius,(T0*15.+3.)*std::sin(Key),Z+(Clock?133.:5.),Angle);
            Drop(Out,Spot,Rotate(0.,Scale,0.,Angle),Rotate(-.88*Scale,0.,2.38*Scale,Angle),.88);
        }
        else
        {
            const double X=(Clock?37.:45.)+T0*(22.+14.*std::cos(Key*1.22));
            const double Y=(J%5-2)*48.+std::cos(Key)*(10.+T0*24.);
            const FPoint Spot{X,Y,5.+Z};
            Drop(Out,Spot,{0.,Scale*1.2,0.},{Scale,Scale*.41,Scale*3.8},.81);
        }
    }
    if(Hero)return;
    // Thin transverse filaments race ahead of the textured curtain.
    for(int J=0;J<34;++J)
    {
        const int Column=J%5;
        const double U=.72*std::cos(1.73*J+Offset);
        const double F=Cycle(Time*(1.02+.093*std::sin(J+Offset))+J*.7236);
        auto Q=Stream(U,F,Offset,Column,Clock).Pos;
        Q.X+=2.7;
        const double Width=.24+std::sin(F*Tau*.5)*.9;
        const double Half=.44+F*(1.-F)*59.;
        Drop(Out,Q,{0.,Width,0.},{-.68,0.,Half},.52+.18*std::cos(1.7*J));
    }
}
}
