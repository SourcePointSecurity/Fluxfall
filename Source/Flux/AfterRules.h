#pragma once

namespace EchoRules
{
inline constexpr float Memory=4.f,Frame=1.f/30.f,Outbound=3800.f,Inbound=4600.f,Turn=.10f;
inline constexpr int Frames=132,Contacts=72;
inline constexpr float Lower(float A,float B){return A<B?A:B;}
inline constexpr float Upper(float A,float B){return A>B?A:B;}
inline constexpr float Bound(float X,float A,float B){return Lower(B,Upper(X,A));}
inline constexpr int Limit(int Slots,float Duration,float Interval)
{
    if(Slots<=0||Duration<.4f||Interval<=0)return 0;
    const int Fit=1+int((Duration-.36f)/Interval);
    return Fit<Slots?Fit:Slots;
}
// Preserve captured rhythms where possible. A rapid burst becomes a
// bounded volley. Leave enough time for every remaining event and dissolve.
inline constexpr float Cue(float Relative,int Index,int Count,float Last,float Duration,float Interval)
{
    return Bound(Relative*Duration,Index==0?.23f:Last+Interval,Duration-.13f-(Count-1-Index)*Interval);
}
inline constexpr int Fallback(int Count){return (Count+1)/2;}
inline constexpr float Guard(float HP,float Existing,float Fraction)
{
    return HP<=0||Fraction<=0?0:Lower(Fraction*HP,Upper(0,.25f*HP-Upper(0,Existing)));
}
inline constexpr double Score(double Forward,double D,double Range,bool First)
{
    return D<1.||D>Range||(First&&Forward<.71)?1.e10:
        (1.-Forward)*(First?1.87:.26)+D/Range*(First?.16:1.);
}
inline constexpr bool CanCatch(int Landed,bool Clear,double D){return Landed>0&&Clear&&D<=88.;}
}
