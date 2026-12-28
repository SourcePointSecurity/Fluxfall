#pragma once

// Keep display policy usable in a native probe without starting a renderer.
namespace FluxAperture
{
    enum ELight { Original, Fast, Detail, Shafts };
    constexpr bool Valid(int N){return N>=0&&N<4;}
    constexpr int Style(int N){return Valid(N)?N:0;}
    constexpr int Edges(int N){return N==1?1:N==2?2:N==3?4:-1;} // FXAA, TAA, TSR
    struct FShot
    {
        int Splits;
        float Span, Exponent, Seam, Contact;
        bool Volume;
    };
    constexpr FShot Sample(int N,FShot Standard)
    {
        switch(N)
        {
        case Fast:   return {2,8100.f,2.55f,.15f,0,false};
        case Detail: return {4,17200.f,2.28f,.16f,.0085f,false};
        case Shafts: return {4,17200.f,2.28f,.16f,.0085f,true};
        default:     return Standard;
        }
    }
    // Fog has a short history. Keep transient light sources out of it.
    // Preserve an uninterrupted foreground around the weapon and contacts.
    constexpr float NearFog(float Start) {return Start<1170.f?1170.f:Start;}
    constexpr float Gain(float Density)
    {
        return Density<.017f?.59f:Density>.042f?.31f:.59f-11.2f*(Density-.017f);
    }
    constexpr float FogExtent=8800.f, Fade=1430.f;
}
