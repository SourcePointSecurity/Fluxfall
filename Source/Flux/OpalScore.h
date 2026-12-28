#pragma once
#include "SummitDuel.h"

// One, two, three beats. No world time, delayed events, projectiles or timers
// survive the clock's interruption, defeat or removal. Local XY origin is the
// point where the player stood when the conductor lowered her baton.
namespace OpalScore
{
using SummitDuel::FClock;
using SummitDuel::EPlay;
constexpr float Range=6400.f;
constexpr float Active=.122f;
constexpr float Gap(const FClock& C){return C.Level?1.01f:1.13f;}
constexpr float Track=.21f;
constexpr float Release(const FClock& C,int K){return K*Gap(C);}
constexpr int Count(const FClock& C){return C.Stage+1;}
constexpr int Cue(int Stage,int Turn)
{
    constexpr int Plan[3][6]={{1,2,3,4,1,3},{3,4,2,3,1,4},{4,3,1,4,2,3}};
    return Plan[Stage][Turn%6];
}
constexpr float Wind(const FClock& C)
{
    return (C.Move<3?1.53f:C.Move==3?1.87f:2.13f)-(C.Level?.14f:0);
}
constexpr float Power(const FClock& C,int K)
{
    return K==0?(C.Move==4?20.f:C.Move==3?16.f:14.f):10.f;
}
inline int Advance(FClock& C,float Dt,bool InView)
{
    const int Event=C.Step(Dt,InView);
    const float Carry=C.Length-C.Left;
    if(Event==SummitDuel::Raise)
    {
        C.Move=Cue(C.Stage,(C.Turn+7)%8);
        // Use the six-mark cycle even when the stock counter would wrap at 8.
        C.Turn%=6;
        C.Set(EPlay::Tell,Wind(C),Carry);
    }
    if(Event==SummitDuel::Release)C.Set(EPlay::Cast,Release(C,C.Stage)+.48f,Carry);
    if(Event==SummitDuel::Reveal)C.Set(EPlay::Open,C.Level?1.6f:1.95f,Carry);
    return Event;
}
inline int Showing(const FClock& C)
{
    if(!C.Live())return 0;
    const float Age=C.Length-C.Left;
    int N=0;
    while(N<C.Stage&&Age>Release(C,N)+Active)++N;
    return N;
}
struct XY
{
    float X=0,Y=0;
    XY operator+(XY B)const{return {X+B.X,Y+B.Y};}
    XY operator*(float Scale)const{return {X*Scale,Y*Scale};}
    float Dot(XY B)const{return X*B.X+Y*B.Y;}
    XY Side()const{return {-Y,X};}
};
enum class EShape:unsigned char { Line, Wing, HalfMoon };
struct FMark
{
    EShape Shape;
    XY Axis;
    int Side;
    float Along,Width;
    bool Inside(XY Point)const
    {
        const float X=Axis.Dot(Point),Y=Axis.Side().Dot(Point);
        if(Shape==EShape::Line)return std::abs(X)<=Along&&std::abs(Y)<=Width;
        if((Side==1?Y:-Y)>0)return false;
        if(Shape==EShape::Wing)return std::abs(X)/Along+std::abs(Y)/Width<=1.f;
        const float Q=Point.Dot(Point);
        return Q>=Width*Width&&Q<=Along*Along;
    }
    template<class F> void Draw(float Progress,bool Hit,F Stroke)const
    {
        const float S=Side==1?-1.f:1.f;
        const int Color=Hit?2:Shape==EShape::Wing?3:Shape==EShape::Line?0:2;
        const float Height=Hit?28.f:8.f, W=Hit?9.f:5.4f;
        auto P=[&](float X,float Y){return Axis*X+Axis.Side()*(Y*S);};
        auto Edge=[&](XY A,XY B){Stroke(A,Height,B,Height,Color,W);};
        auto Up=[&](XY A){Stroke(A,6.f,A,30+58*Progress,Color,3.2f);};
        if(Shape==EShape::Line)
        {
            for(float Dir:{-1.f,1.f})
            {
                Edge(P(Along*Dir,Width),P(Along*Dir,-Width));
                Edge(P(Along,Width*Dir),P(-Along,Width*Dir));
                for(float X:{-354.f,0.f,354.f})
                {
                    const XY Point=P(X,Width*Dir);
                    Up(Point);
                    // Clear the stripe on either side.
                    for(float D:{-1.f,1.f})Edge(P(X+D*41,Width*Dir*.22f),Point);
                }
            }
            Edge(P(-Along*Progress,0),P(Along*Progress,0));
        }
        else if(Shape==EShape::Wing)
        {
            for(float Dir:{-1.f,1.f})
            {
                const XY End=P(Dir*Along,0);
                Up(End);
                Edge(End,P(0,Width));
                Edge(End,P(0,0));
                for(float X:{.24f,.54f,.79f})
                    Edge(P(Along*Dir*X,0),P(Along*Dir*X,(1-X)*Width*Progress));
            }
            Up(P(0,Width));
        }
        else
        {
            // Angular sampling is fixed, including an inner blue arc when it is safe.
            auto Point=[&](float Radius,int J)
            {
                const float T=J*.2617993878f;
                return P(std::cos(T)*Radius,std::sin(T)*Radius);
            };
            for(int J=0;J<12;++J)
            {
                Edge(Point(Along,J),Point(Along,J+1));
                if(Width>0)Stroke(Point(Width,J),11.f,Point(Width,J+1),11.f,1,W);
                if(J%4==2)
                {
                    const float R=Width>0?Width:Along;
                    const float Start=Width>0?R+85:R-85;
                    const XY Target=Point(R,J);
                    for(int D:{-1,1})Edge(Point(Start,J+D),Target);
                    Up(Target);
                }
            }
            for(float Dir:{-1.f,1.f})Edge(P(Width*Dir,0),P(Along*Dir,0));
        }
    }
};
inline FMark Mark(const FClock& C,int K,int Side)
{
    const bool Answer=(K%2)!=0;
    if(C.Move==4)return {EShape::HalfMoon,{1,0},Side,Answer?630.f:181.f,Answer?111.f:0.f};
    if(C.Move==3)return {EShape::Wing,Answer?XY{0,1}:XY{1,0},Side,604.f,188.f};
    return {EShape::Line,{.8660254f,(Answer==(Side==1))?.5f:-.5f},Side,955.f,122.f};
}
inline int Contact(const FClock& C,int K,XY Feet,float Z)
{
    if(!C.Live()||K<0||K>C.Stage||Z< -64.f||Z>(C.Move<3?70.f:222.f))return 0;
    for(int Bit=1;Bit<=2;++Bit)if((C.Live()&Bit)&&Mark(C,K,Bit).Inside(Feet))return Bit;
    return 0;
}
template<class F> void Draw(const FClock& C,F Stroke)
{
    const int Mask=C.Lit()|C.Live();
    if(!Mask)return;
    const int K=Showing(C);
    const float Elapsed=C.Length-C.Left-Release(C,K);
    if(C.Live()&&Elapsed>Active)return;
    const float Progress=C.Lit()?C.U():SummitDuel::Limit(1+Elapsed/Gap(C),0.f,1.f);
    for(int Bit=1;Bit<=2;++Bit)if(Mask&Bit)
        Mark(C,K,Bit).Draw(Progress,C.Live()&&Elapsed>=0,Stroke);
}
}
