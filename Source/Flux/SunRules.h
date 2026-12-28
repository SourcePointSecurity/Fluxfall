#pragma once

// Portable policies, also exercised by VerifyHelio.py and Flux.Crew.Helio.
namespace SunRules
{
constexpr float Cut=.22f;
constexpr double Facing=.4694715627858908; // cos(62 degrees)
constexpr bool Guard(int Count,int Capacity,float Elapsed,float Duration,double Toward)
{
    return Count<Capacity && Elapsed>=0.f && Elapsed<Duration && Toward>=Facing;
}
// The caller already clipped the frame segment and verified a cylinder
// contact. Recover its entry time, including a frame ending inside the bolt
// radius. Bisection stays monotone up to the known interior point.
constexpr double Entry(double X,double Y,double Z,double DX,double DY,double DZ)
{
    if(X*X+Y*Y<55.*55.&&Z>-93.&&Z<93.)return 0.;
    double A=0.,B=1.;
    for(int I=0;I<14;++I)
    {
        const double T=.5*(A+B),U=X+DX*T,V=Y+DY*T,H=Z+DZ*T;
        if(U*U+V*V<55.*55.&&H>-93.&&H<93.)B=T;
        else A=T;
    }
    return B;
}
constexpr float Damage(float Base,bool Duel,float Health,float Maximum)
{
    return Base*((Duel&&Health<Maximum*.35f)?1.25f:1.f);
}
constexpr float Shield(float Existing,float Maximum,float Award)
{
    const float Raised=Existing+Award*Maximum;
    const float Cap=Maximum*.25f;
    return Existing>=Cap ? Existing : Raised>Cap ? Cap : Raised;
}
constexpr float Due(int N,float Interval){return .16f+Interval*N;}
constexpr bool Hold(int N){return N%3==0;}
constexpr double Abs(double A){return A<0?-A:A;}
constexpr bool Cross(double Prev,double Now,double SideA,double SideB,double Z0,double Z1,double Half,double Travel)
{
    if(Travel>290.||Prev==Now||(Prev>0&&Now>0)||(Prev<0&&Now<0))return false;
    const double T=Prev/(Prev-Now);
    return T>=0. && T<=1. && Abs(SideA+(SideB-SideA)*T)<=Half &&
        Abs(Z0+(Z1-Z0)*T)<=66. && Abs(Z0-Z1)<=90.;
}
}
