#pragma once
// World distances in cm. The server-free simulation advances on arena time,
// including pauses. Visibility, accessibility and frame rate never select victims.
#include <cmath>
#include <cstdint>
namespace Breakshore::Saltwater
{
constexpr int CrownCount=8,Segments=20,Drops=18;
constexpr double Lifetime=.688,Interval=.089,PrimeInterval=.28;
constexpr double Range=255.,Pending=2.45;
constexpr double Pi=3.14159265358979323846;
constexpr double Clamp(double A){return A>0.?(A<1.?A:1.):0.;}
constexpr double Strength(double V){return .84+.54*Clamp((V-.35)/2.65);}
constexpr bool Floor(double Z,double Up){
    return Z>=-7. && Z<=18. && Up>=.71 && Up<=1.00001;
}
constexpr bool Reachable(double Z,double D2){
    return Z>=-12.&&Z<=185.&&D2>=0.&&D2<=Range*Range;
}
struct FCadence
{
    double DrawAt=-1.,PrimeAt=-1.,SoundAt=-1.,FordAt=-1.;
    int Head=0,Visible=0,Scans=0;
    int Accept(double T){
        if(!(T>=0.)||!(T>=DrawAt))return -1;
        DrawAt=T+Interval;
        ++Visible;
        const int I=Head;Head=(Head+1)%CrownCount;
        return I;
    }
    bool Prime(double T){
        if(!(T>=0.)||!(T>=PrimeAt))return false;
        PrimeAt=T+PrimeInterval;++Scans;return true;
    }
    bool Hear(double T){
        if(!(T>=0.)||!(T>=SoundAt))return false;
        SoundAt=T+.165;return true;
    }
    bool Ford(double T){
        if(!(T>=0.)||!(T>=FordAt))return false;
        FordAt=T+.094;return true;
    }
};
struct FSpray
{
    double Born=-1.,Force=1.,Seed=0.;
    int Channel=-1;
    constexpr bool Alive(double T)const{return Channel>=0&&T>=Born&&T<Born+Lifetime;}
    struct FArc{double Radius,Z,Width;};
    constexpr FArc Ring(double Age,int I)const{
        // Fast sheets turn into ripples and return to the surface.
        const double U=Clamp(Age/Lifetime);
        const double Peak=Clamp(Age/.185);
        const double H=(1.-Peak)*Peak*4.*Force*(I%2?23.:36.);
        return {6.+(1.+(I%3-1)*.045)*(132.*Force*U*(1.71-.71*U)),H,Force*6.7*(1.-U)*(1.-U)};
    }
    // Diametrical sections through the splashing sheet. Give each tooth
    // its own crest time. As the lip collapses, an outward circular swell
    // continues until it meets the channel floor.
    struct FLip{double R,H,Froth;};
    constexpr FLip Lip(double Age,int Finger,int Row)const{
        const int K=Finger%Segments;
        const double Phase=((K*3+Channel*5)%11)*.1;
        const double Width=Force*(.9+.6*Phase);
        const double Life=.26+.084*Phase;
        const double A=Clamp(Age/Life);
        const double Rise=4.*A*(1.-A);
        const double Crest=Rise*Rise*Force*(22.+23.*Phase);
        const double Mask=Clamp(Age*40.)*Clamp((.46-Age)*7.8);
        const double Climb=Ring(Age,K).Radius;
        const double Tip=Climb-(5.+3.*Phase)*A;
        const double Point=Row==2?Crest:Row==1?.34*Crest:Row==3?.46*Crest:0.;
        const double Step=Row==0?-14.:Row==1?-7.:Row==2?1.:Row==3?4.:11.;
        const double Fold=Row==0||Row==4?-5.:Row==2?6.85:2.2;
        const double Air=Row==2?.93:Row==3?.51:Row==1?.32:.04;
        const double U=Tip+Step*Width*(.37+.63*Clamp(Age*14.));
        return {U<1.?1.:U,(Point+Fold)*Mask-7.*(1.-Mask),Air*Mask};
    }
    constexpr FArc Drop(double Age,int I)const{
        // Flight time follows an ordinary gravity arc. Once it hits, the
        // spray disappears without an additional scene object or collision.
        const double V=Force*(143.+17.*((I*23+Channel*13)%6));
        const double D=Force*(62.+22.*((I*13+Channel*17)%8));
        const double A=Age-(I%3)*.012;
        if(A<=0.||A*490.>=V||A>=Lifetime)return {0.,0.,0.};
        return {9.+D*A,(V-490.*A)*A,Force*(I%2?2.:3.1)*Clamp(A*59.)*Clamp((V/490.-A)*22.)*Clamp((Lifetime-A)*12.)};
    }
};
}
