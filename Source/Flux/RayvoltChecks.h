#pragma once
#include "RayvoltMotion.h"

namespace RayvoltMotion
{
    // Continuous 19-second showcase sampled by the Blender master and trial.
    // Frame 1 is the start of the entrance. The real encounter supplies FPursuitState.
    constexpr int LastFrame=571;
    inline FInput Sample(float Frame,float Dt)
    {
        FInput I;
        I.Dt=Dt;
        auto& S=I.State;
        S.Kind=2;
        S.Enraged=Frame>=312;
        S.Arrival=Limit((28.f-Frame)/27.f);
        const int Pattern=Frame<135?1:Frame<235?2:Frame<327?3:Frame<445?1:3;
        const float Start=Frame<135?54.f:Frame<235?135.f:Frame<327?235.f:Frame<445?327.f:445.f;
        const float Duration=Pattern==1?43.f:Pattern==2?54.f:48.f;
        const float Age=Frame-Start;
        S.Pattern=Frame>=54?Pattern:0;
        S.Side=Frame<54?0:Start==135.f||Start==327.f?2:1;
        const bool Interrupted=Start==327.f;
        if(Age>=0&&Age<Duration&&(!Interrupted||Frame<358))S.Tell=.001f+.999f*Age/Duration;
        if(Age>=Duration&&!Interrupted)
        {
            const float Since=Age-Duration;
            S.Strike=Limit(1.f-Since/12.6f);
            if(Pattern==2&&Since<22.2f)S.Rush=Since/22.2f;
        }
        if(Frame>=358.f)
        {
            S.Hit=Limit(1.f-(Frame-358.f)/4.8f);
            S.Broken=Limit(1.f-(Frame-358.f)/54.f);
            S.Breaks=1;
        }
        I.Speed=S.Rush>0?3800.f*std::sin(Pi*S.Rush):
            S.Tell||S.Broken||S.Strike?0.f:172.f+21.f*std::cos(Frame*.037f);
        I.Turn=24.f*std::sin(Frame*.045f)+44.f*std::sin(Frame*.021f);
        return I;
    }

    inline int TraceAim(const FPose& Pose,V Origin,V Direction)
    {
        int Slot=-1;
        float Best=1.e6f;
        for(int I=0;I<6;++I)
        {
            const V Delta=Pose.Body(I)-Origin;
            const float Along=Direction.Dot(Delta);
            const V Across=Delta-Direction*Along;
            const float R=Targets[I].Radius;
            const float D=R*R-Across.Dot(Across);
            if(D<0)continue;
            const float Hit=Along-std::sqrt(D);
            if(Hit>=0&&Hit<Best){Best=Hit;Slot=I;}
        }
        return Slot;
    }

    inline int Check(int& Tests)
    {
        for(int I=0;I<Count;++I)
            if(Parts[I].Parent>=I||Parts[I].Parent<(I?0:-1)||Parts[I].Lamp>=LampCount||Parts[I].Aux>=LampCount)
                return __LINE__;
        bool Good=true;
        int FacesOut=0;
        FWire::Topology([&](int A,int B,int C){
            if(A<0||A>=Vertices||B<0||B>=Vertices||C<0||C>=Vertices||A==B||B==C||A==C)Good=false;
            ++FacesOut;
        });
        if(!Good||FacesOut!=Faces)return __LINE__;
        constexpr int Rates[]={20,30,60,90,120,144,240};
        for(int Hz:Rates)for(int Mode=0;Mode<3;++Mode)
        {
            FDrive Drive;
            for(int K=0;K<=19*Hz;++K)
            {
                FInput Input=Sample(1.f+30.f*K/float(Hz),K?1.f/Hz:0.f);
                Input.Reduced=Mode==2;
                Input.Flash=Mode==1?0.f:1.f;
                Drive.Step(Input);
                const FPose P=Solve(Drive,Input);
                if(Mode&&P.Arcs>0)return __LINE__;
                const auto& S=Input.State;
                for(int J=0;J<Count;++J)
                {
                    const V Q=P.Place(J);
                    if(!std::isfinite(Q.X+Q.Y+Q.Z)||Q.X*Q.X+Q.Y*Q.Y>230.f*230.f||Q.Z<0||Q.Z>300)
                        return __LINE__;
                    ++Tests;
                }
                for(int I=0;I<3;++I)
                {
                    const V Offset=P.Tip(I)-P.Body(I);
                    if(std::abs(std::sqrt(Offset.Dot(Offset))-(I?36.f:32.f))>.01f)return __LINE__;
                    if(I&&((P.Glow[CellL+I-1].X>1.f)!=LiveCoil(S,I)))return __LINE__;
                    ++Tests;
                }
                for(int I=0;I<LampCount;++I)
                {
                    const auto C=P.Glow[I];
                    if(!std::isfinite(C.X+C.Y+C.Z)||C.X<0||C.Y<0||C.Z<0||C.X>4||C.Y>4||C.Z>4)
                        return __LINE__;
                    ++Tests;
                }
                const int Goal=S.Tell>0.f?S.Side:0;
                const V At=P.Body(Goal);
                for(int Yaw=-32;Yaw<=32;Yaw+=16)
                {
                    const float Range=K%3==0?610.f:K%3==1?1360.f:2620.f;
                    const V From{Range*std::cos(Yaw*Rad),Range*std::sin(Yaw*Rad),float(81+K%164)};
                    if(TraceAim(P,From,(At-From).Normal())!=Goal)return __LINE__;
                    ++Tests;
                }
                if(P.Arcs>.001f)
                {
                    FWire Wire;
                    Wire.Form(P,Drive.Age);
                    for(V Q:Wire.Points)
                    {
                        if(!std::isfinite(Q.X+Q.Y+Q.Z)||Q.Z<8||Q.Z>300||Q.X*Q.X+Q.Y*Q.Y>230.f*230.f)
                            return __LINE__;
                        ++Tests;
                    }
                    for(int I=0;I<Lines;++I)
                    {
                        const int N=Rails*(I*(Nodes+ForkNodes)+Nodes-1);
                        const V End=(Wire.Points[N]+Wire.Points[N+1]+Wire.Points[N+2])*(1.f/3.f);
                        const V Error=Terminal(P,I)-End;
                        if(Error.Dot(Error)>.001f)return __LINE__;
                    }
                }
            }
        }
        return 0;
    }
}
