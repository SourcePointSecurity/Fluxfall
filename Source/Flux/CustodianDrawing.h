#pragma once
#include "CustodianDuel.h"
namespace Custodian
{
// The budget includes both socket brackets, all moving cues and the safe hub.
// Every strand is drawn with the same strike axes used by Contains.
template<class FLine>
inline void Paint(const FClock& S,float Range,FLine Line)
{
    if(!(S.Live()|S.Lit()))return;
    const auto Set=Pattern(S,Range);
    const float Age=CutAge(S);
    const bool Cast=S.Play==EPlay::Cast;
    const float Cue=Cast?1.f:S.U();
    auto Arc=[&](V O,float Radius,int N,int Color,float Gauge){
        V Last=O+V{Radius,0};
        for(int J=1;J<=N;++J){
            const V Next=O+Axis(360.f*float(J)/float(N))*Radius;
            Line(Last,7.f,Next,7.f,Color,Gauge);Last=Next;
        }
    };
    auto Arrow=[&](V P,V D,int Ink,float H){
        for(int Side:{-1,1})Line(P,H,P-D*67+D.Left()*(float(Side)*38),H,Ink,4.4f);
    };
    const bool Answer=Return(S)&&Age>=Tail(S)-.61f;
    if(S.Zone==1){
        Arc({-445,0},144,16,1,7.f);
        Arc({-445,0},903,22,3,2.f);
    }
    for(int I=0;I<Set.Num;++I){
        const FStroke& L=Set.Lines[I];
        const bool Later=L.Start>=Tail(S)-.01f;
        if(Later!=Answer||Age>L.Start+L.Time)continue;
        const bool Now=Cast&&L.Live(Age);
        const bool Next=Cast&&Age<L.Start;
        const float U=L.Local(Age);
        const int Ink=Now?2:Next||Cue<.71f?3:0;
        const float H=Now?16.f:7.f;
        const float Thickness=Now?7.8f:3.3f+1.4f*Cue;
        const V P=L.Point(U,0,0),D=L.Along(U),W=D.Left();
        auto Block=[&](V Begin,V End,V Side,int Color,float Size){
            Line(Begin+Side,H,End+Side,H,Color,Size);
            Line(Begin-Side,H,End-Side,H,Color,Size);
            Line(Begin-Side,H,Begin+Side,H,Color,Size);
            Line(End-Side,H,End+Side,H,Color,Size);
        };
        const V Stop=P+D*L.Length;
        Block(P,Stop,W*L.Width,Ink,Thickness);
        if(L.Path==EPath::Cable){
            Line(P,Now?47.f:26.f,Stop,Now?47.f:26.f,Ink,Now?10.f:4.f);
            const V Run=W*(L.Sweep<0?-1.f:1.f);
            for(int J=0;J<3;++J){
                const V At=P+D*(L.Length*(.2f+J*.3f));
                Arrow(At+Run*(Now?155.f:225.f),Run,Ink,12);
                Line(At,11,At+Run*(Now?144.f:217.f),11,Ink,2.8f);
            }
            const V End=L.First(1);
            Line(End,6,End+D*L.Length,6,3,2);
        }else if(L.Path==EPath::Hand){
            const V Run=W*(L.Sweep<0?-1.f:1.f);
            Line(P,29,Stop,29,Ink,Thickness*1.3f);
            for(int J=0;J<2;++J)Arrow(P+D*(290.f+J*317.f)+Run*165,Run,Ink,18);
            V Root=L.Point(U,.84f,0);
            for(int J=1;J<=8;++J){
                const V End=L.Point(U+(1-U)*J/8.f,.84f,0);
                Line(Root,9,End,9,Ink,2.8f);Root=End;
            }
            if(Now)Line(Stop,17,Stop,L.Height,Ink,7.f);
            if(Cast&&S.Move==4&&S.Level)Arrow(L.Point(1,.7f,0),L.Along(1).Left()*(L.Sweep<0?1.f:-1.f),3,19);
        }else if(L.Path==EPath::Dive){
            const V End=L.Point(1,1,0);
            Block(P,End,W*L.Width,3,3.f);
            for(int J=-1;J<=2;++J)Arrow(W*L.A.Y+D*(312.f*J),D,Ink,11);
            if(Now){
                Line(P-W*L.Width,36,P,123,2,10);
                Line(P,123,P+W*L.Width,36,2,10);
            }
        }else{
            // The cross on the ground visibly fills from alternate ends.
            const V Side=W*L.Width;
            const float TravelU=Now?U:Next?SummitDuel::Limit(1-(L.Start-Age)/.63f,0,1):Cue;
            for(int J:{-1,1}){
                const V Pin=P+D*(L.Length*(.5f+.5f*(1-TravelU)*J));
                Line(Pin-Side,H+5,Pin+Side,H+5,Ink,5);
            }
            Arrow(P+D*198,D,Ink,16);Arrow(Stop-D*198,D*(-1),Ink,16);
            if(Now){
                Line(P,23,Stop,83,2,14);
                Line(P+Side,15,Stop-Side,65,0,6);
            }
        }
    }
}
}
