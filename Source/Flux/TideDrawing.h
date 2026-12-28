#pragma once
#include "TidePhrases.h"
#include "SummitAct.h"

namespace TideGarden
{
using SummitAct::V;
inline V Point(FPlace Q,float Z){return {Q.X,Q.Y,Z};}
inline V Lob(V From,V To,float T)
{
    const auto Dist=SummitAct::Length(To-From);
    const float Lift=SummitDuel::Limit(62.f+.072f*Dist,100,259);
    return From+(To-From)*T+V{0,0,4*Lift*T*(1-T)};
}
template<class FLine> void Draw(const FClock& S,float Distance,float Level,V Left,V Right,FLine Line)
{
    const bool Cast=S.Play==EPlay::Cast;
    const float U=S.U();
    const FTrace Trace=Shapes(S,Distance,Level,U,U);
    const V Up={0,0,1};
    bool Safe=false;
    for(int I=0;I<Trace.Num;++I)
    {
        const auto& C=Trace.Cells[I];
        const int Tone=C.Active?2:Cast||U>.73f?0:3;
        const float Thickness=C.Active?8.f:3.6f+2.f*U;
        const V A=C.Socket==1?Left:Right;
        const V P=Point(C.P,C.Floor+8);
        const V X0=Point(C.Axis,0),Y0=Point(C.Axis.Side(),0);
        const V Long=X0*C.Along,Wide=Y0*C.Width;
        if(C.Shape==EShape::Wake)
        {
            const V H=Up*(C.Active?12.f:1.f);
            Line(P-Long-Wide,P+Long-Wide,Tone,Thickness);
            Line(P-Long+Wide,P+Long+Wide,Tone,Thickness);
            Line(P+Long-Wide,P+Long+Wide,Tone,Thickness);
            if(C.Active)
            {
                Line(P-Long-Wide,P-Long+Wide,1,5);
                // Three scalloped lobes crest at knee level. Never fill an
                // entire lane with opaque geometry.
                for(int J=0;J<3;++J)
                {
                    const V Start=P+Wide*(J*(2.f/3.f)-1);
                    const V Peak=Start+Wide*(1.f/3.f)+H*3.8f+X0*13;
                    Line(Start,Peak,2,11);Line(Peak,Start+Wide*(2.f/3.f),0,9);
                    Line(Peak-X0*8,Peak-X0*67-Up*14,1,6);
                }
            }
            else
            {
                for(int J=0;J<4;++J)
                {
                    const V Arrow=P+Long*(J*.47f-.71f);
                    Line(Arrow-X0*67+Y0*44,Arrow,Tone,5);
                    Line(Arrow-X0*67-Y0*44,Arrow,Tone,5);
                }
                Line(A,P-Long,Tone,3);
            }
        }
        else if(C.Shape==EShape::Line)
        {
            for(int J=-1;J<=1;J+=2)
            {
                const V Center=P+Wide*float(J);
                Line(Center-Long,Center+Long,Tone,Thickness);
                Line(P+Long*float(J)-Wide,P+Long*float(J)+Wide,Tone,Thickness);
                for(int K=-2;K<=2;++K)
                {
                    const V Tip=Center+Long*(K*.38f);
                    Line(Tip,Tip-Y0*(32.f*J)+X0*22,Tone,6);
                }
            }
            if(!C.Active)
            {
                Line(P-Long*(1-C.Travel),P+Long*(1-C.Travel),Tone,2);
                Line(A,P+Up*26,Tone,3);
            }
            else
            {
                // Alternating heights mark the vertical discharge.
                V Prev=P-Long;
                for(int J=1;J<=12;++J)
                {
                    const float Lift=J%2?146.f+48*std::sin(U*21+J):7;
                    const V Next=P+Long*(J/6.f-1)+Up*Lift;
                    Line(Prev,Next,J%2?0:2,8);Prev=Next;
                }
                Line(A,P+Up*95,2,6);
            }
        }
        else
        {
            const bool Half=C.Shape==EShape::HalfBloom;
            const int N=Half?10:16;
            const float Span=Half?(C.Socket==1?-3.14159265f:3.14159265f):6.2831853f;
            for(int J=0;J<N;++J)
            {
                const float V0=Span*J/N,V1=Span*(J+1)/N;
                const V R0={std::cos(V0),std::sin(V0),0},R1={std::cos(V1),std::sin(V1),0};
                const V Q=P+R0*C.Width;
                Line(Q,P+R1*C.Width,Tone,Thickness);
                if(Half)Line(P+R0*C.Along,P+R1*C.Along,1,5);
                if(!(J%2))Line(Q,Q-R0*37+Up*(C.Active?91.f:3.f),Tone,6);
            }
            if(Half)
            {
                for(int J=-1;J<=1;J+=2)Line(P+X0*(J*C.Along),P+X0*(J*C.Width),Tone,3);
                if(!Safe)
                {
                    Safe=true;
                    Line(P-X0*51,P+Y0*25,1,6);Line(P+Y0*25,P+X0*51-Y0*35,1,6);
                }
            }
            else
            {
                Line(P-X0*33,P+X0*33,Tone,5);Line(P-Y0*33,P+Y0*33,Tone,5);
            }
            const V Seed=Half?P+Y0*(C.Socket==1?-282.f:282.f):P;
            if(!C.Active)
            {
                const float T=Cast?C.Travel:0;
                V Last=Lob(A,Seed,T);
                if(Cast)
                {
                    Line(Last-X0*17,Last+X0*17,0,26);
                    Line(Last,Lob(A,Seed,SummitDuel::Limit(T-.074f,0,1)),1,7);
                }
                for(int J=1;J<=6;++J)
                {
                    const V To=Lob(A,Seed,T+(1-T)*J/6.f);
                    Line(Last,To,Tone,2.4f);Last=To;
                }
            }
            else Line(Seed,Seed+Up*110,Tone,12);
        }
    }
}
}
