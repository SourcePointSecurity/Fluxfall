#include "OpalMotion.h"
#include <cstdio>
#include <cstdlib>
using namespace SummitAct;
static void check(bool Pass,int L){ if(!Pass){std::fprintf(stderr,"Opal invariant line %d\n",L);std::exit(2);} }
#define EXPECT(X) check((X),__LINE__)
static int States=0;
static FState At(int Kind,float Time)
{
    FState I;
    I.Kind=Kind;I.Age=Time;I.Phase=Time<4?0:Time<8?1:2;
    I.Aim=-6+7*Wave(Time*2);I.Stride=.57f+.43f*Wave(Time*1.13f);I.Step=Time*6;
    const float T=std::fmod(Time,4.f);
    if(T>=.68f&&T<2.4f)
    {
        I.Tell=I.Phase==0?1:I.Phase==1?2:4;
        I.Lit=I.Tell==4?3:I.Tell;
        I.Charge=(T-.68f)/1.72f;
    }
    if(I.Phase<2)
    {
        if(T>=2.4f&&T<2.82f)I.Strike=2.82f-T;
        if(T>=3&&T<3.15f)I.Flash=3.15f-T;
    }
    else
    {
        if(T>1.76f)I.Broken|=1;
        if(T>=2.4f){I.Broken=3;I.Open=4.f-T;I.Tell=5;}
    }
    return I;
}
static void solve(const FState& I,FPose& O,float Dt)
{
    const float Phase=std::fmod(I.Age,4.f);
    const float Fold=I.Phase&&Phase<.68f?Wave(Phase*Half/.68f):0.f;
    if(!I.Kind)OpalAct::Conduct(I,O,Dt,Fold);
    else OpalAct::Dance(I,O,Dt);
}
static V tip(const FPose& O,int N){auto& J=O.J[N];return J.P+J.Forward()*(100*J.X);}
static void verify(const FState& I,const FPose& O)
{
    for(int N=0;N<OpalAct::Count(I.Kind);++N)
    {
        auto& J=O.J[N];EXPECT(std::isfinite(J.Pitch+J.Roll+J.Yaw));
        EXPECT(Length(J.P)<590&&J.X>.08f&&J.X<2.9f&&J.Y>.45f&&J.Z>.45f);
        if(N==1||(!I.Kind&&Channel(N)>=0))
        {
            auto L=Signal(I,O,N);
            EXPECT(L.Tone>=0&&L.Tone<=5&&L.Level>=0&&L.Level<=75);
            if(N==1)EXPECT((I.Open>0)==(L.Tone==1));
        }
    }
    for(int K=0;K<(I.Kind?1:3);++K)
    {
        EXPECT(Length(O.Target[K]-O.J[K+1].P)<.00001f);
        const V Offset=O.Muzzle[K]-O.Target[K];
        EXPECT(Length(Offset)>11&&Length(Offset)<46&&Offset.X>9);
        EXPECT(O.Target[K].Z>=110&&O.Target[K].Z<384);
        if(K)EXPECT(Length(O.Target[K]-O.J[K+5].P)<.0001f&&O.Target[K].Y*(K==2?1.f:-1.f)>100);
    }
    if(!I.Kind)
    {
        EXPECT(O.Bodies==2);
        for(int K=24;K<=29;++K)EXPECT(Length(tip(O,K)-O.J[K+1].P)<.001f);
        for(int K=0;K<2;++K)
        {
            EXPECT(Length(tip(O,9+K*3)-O.J[10+K*3].P)<.001f);
            EXPECT(Length(tip(O,10+K*3)-O.J[2+K].P)<.001f);
        }
    }
    else for(int N=2;N<10;N+=2)EXPECT(Length(tip(O,N)-O.J[N+1].P)<.001f&&tip(O,N+1).Z>5.5f);
    ++States;
}
static void out(V P){std::printf(" %.7g %.7g %.7g",P.X,P.Y,P.Z);}
int main()
{
    for(int Kind=0;Kind<=2;++Kind)
    {
        for(int Rate=30;Rate<=144;Rate=Rate==30?60:Rate==60?144:145)
        {
            FPose O;
            for(int K=0;K<Rate*12;++K)
            {
                const auto I=At(Kind,float(K)/float(Rate));
                solve(I,O,1.f/float(Rate));verify(I,O);
                if(Rate!=30)continue;
                std::printf("%d %d %d %d %d %d %.7g %.7g %.7g",Kind,K,I.Phase,I.Tell,I.Lit,I.Broken,I.Charge,I.Open,I.Strike);
                for(int N=0;N<OpalAct::Count(Kind);++N)
                {
                    const auto& A=O.J[N];
                    out(A.P);out({A.Pitch,A.Yaw,A.Roll});out({A.X,A.Y,A.Z});
                    const float E=2.f+I.Charge*3;
                    const V Eye=I.Flash>.07f?V{3,3,3}:I.Strike>0?V{2.9f,.14f,.13f}:I.Lit?V{E,.52f*E,.06f}:V{.3f,1.f,1.2f};
                    out(Kind?Eye:(Channel(N)>=0?Signal(I,O,N).Color:V{}));
                }
                std::puts("");
            }
        }
        // Snap samples cover all masks and phases, with and without swing or recoil.
        for(int Q=0;Q<7;++Q)for(int C=0;C<6;++C)for(int P=0;P<3;++P)
        for(int L=0;L<4;++L)for(int B=0;B<4;++B)for(int K=0;K<8;++K)
        {
            FPose O;auto I=At(Kind,Q*1.321f+K*.113f);
            I.Stride=float(K&1);I.Aim=K&4?-14.f:14.f;I.Phase=P;I.Lit=L;I.Broken=B;
            I.Strike=K&2?.42f:0;I.Charge=float(Q)/6;I.Tell=C;I.Open=C==5?1.f:0.f;I.Flash=Q&1?.15f:0;
            solve(I,O,0);verify(I,O);
        }
    }
    std::fprintf(stderr,"Opal pose probe passed %d states, 1080 authored frames\n",States);
}
