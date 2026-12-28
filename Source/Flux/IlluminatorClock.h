#pragma once
// Pure functions used by the animation adapter and the offline camera / contact test.
namespace Illuminator
{
constexpr int Finish(int Count){return Count>=20?2:Count>=5?1:0;}
constexpr float Saturate(float V){return V<0.f?0.f:V>1.f?1.f:V;}
constexpr float Ease(float V){const float T=Saturate(V);return T*T*(3.f-2.f*T);}
constexpr bool Nearby(bool WasNear,double RangeSq)
{
    return RangeSq<=(WasNear?2350.*2350.:2060.*2060.);
}
constexpr float GuideHeight=13.f,GuideSeat=18.f,Axle=4.6f,Span=15.f;
struct FSetting
{
    float Carriage,Scale,Angle[3],Fill[3];
};
constexpr FSetting Shape(float Claim,bool Gentle)
{
    const float C=Saturate(Claim);
    FSetting Out{};
    const float Travel=C*(Gentle?21.f:37.f);
    Out.Carriage=GuideSeat+GuideHeight+Travel;
    Out.Scale=1.f+Travel/GuideHeight;
    for(int I=0;I<3;++I)
    {
        Out.Fill[I]=Ease(3.f*C-float(I));
        Out.Angle[I]=6.f+(Gentle?8.f:18.f)*C+(Gentle?28.f:43.f)*Out.Fill[I];
    }
    return Out;
}
}
