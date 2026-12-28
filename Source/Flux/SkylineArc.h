#pragma once
#include <cmath>

// A pair of coronal loops spans the gap between the upper bearings and the
// fractured moon. The mesh is built once at reveal. No per-frame subdivision,
// billboarding, random changes, light sources or combat effect pool entries.
namespace MoonsailSky::Filament
{
    struct FKnot
    {
        float X,U,V;
    };
    struct FPoint
    {
        float X,Y,Z,S,T;
    };
    inline FPoint At(FKnot P,float U,float V,float S,float T)
    {
        return {P.X,P.X*(P.U+U),166.f+P.X*(P.V+V),S,T};
    }
    template<class Emit>
    void Weave(Emit&& Quad)
    {
        unsigned Seed=92519u;
        const auto Noise=[&]()
        {
            Seed=1664525u*Seed+1013904223u;
            return float((Seed>>8)&65535u)*(2.f/65535.f)-1.f;
        };
        const auto Spark=[&](FKnot P,float A,float B)
        {
            Quad(At(P,-A,-B,0,0),At(P,A,-B,1,0),At(P,A,B,1,1),At(P,-A,B,0,1));
        };
        const auto Line=[&](const FKnot* P,int N,float Start,float End)
        {
            FPoint L{},R{};
            for(int I=0;I<=N;++I)
            {
                const auto A=P[I>0?I-1:0],B=P[I<N?I+1:N];
                const float X=B.U-A.U,Y=B.V-A.V;
                const float T=float(I)/float(N);
                const float Radius=(Start+(End-Start)*T)/std::sqrt(X*X+Y*Y+1.e-12f);
                const float U=-Y*Radius,V=X*Radius;
                const auto NextL=At(P[I],U,V,.5f,0),NextR=At(P[I],-U,-V,.5f,1);
                if(I)Quad(L,R,NextR,NextL);
                L=NextL;R=NextR;
            }
        };
        for(int Side=-1;Side<=1;Side+=2)
        {
            const float Sign=float(Side);
            FKnot Main[25];
            for(int I=0;I<=24;++I)
            {
                const float T=float(I)/24.f;
                const float Arch=4.f*T*(1.f-T);
                const float X=15450.f+6330.f*T+Arch*(220.f*Sign+100.f*Noise());
                const float U=Sign*(.473f-.369f*T)-.057f*T+Arch*Noise()*.007f;
                const float V=.430f+.064f*T+Arch*(.022f+.017f*Noise()+.009f*Sign*std::sin(21.f*T));
                Main[I]={X,U,V};
            }
            Line(Main,24,.0158f,.0107f);
            Spark(Main[0],.052f,.046f);
            Spark(Main[24],.046f,.048f);
            for(int K=0;K<5;++K)
            {
                const int Index=3+4*K+(Side>0?1:0);
                const float Lift=K%2==0?1.f:-1.f;
                FKnot Twig[8];
                const FKnot Root=Main[Index];
                for(int I=0;I<=7;++I)
                {
                    const float T=float(I)/7.f;
                    const float U=Root.U-T*Sign*(.061f+.011f*Noise());
                    const float V=Root.V+T*(Lift*(.064f+T*.026f)+.015f*Noise());
                    Twig[I]={Root.X+T*804.f,U,V<.399f?.399f:V};
                }
                Line(Twig,7,.0071f,.0009f);
                Spark(Root,.022f,.020f);
                if(K!=2)
                {
                    auto P=Twig[3];
                    FKnot Split[]={P,{P.X+101.f,P.U+.013f*Sign,P.V+.011f},
                        {P.X+370.f,P.U+.016f*Sign,P.V+.023f},{P.X+591.f,P.U+.037f*Sign,P.V+.042f}};
                    Line(Split,3,.0044f,.0007f);
                }
            }
        }
    }
}
