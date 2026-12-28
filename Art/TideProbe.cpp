#include "TideMotion.h"
#include <cstdio>
#include <cstdlib>
using namespace SummitAct;
static void check(bool Pass,int L){ if(!Pass){std::fprintf(stderr,"Tide invariant line %d\n",L);std::exit(2);} }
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
static void verify(const FState& I,const FPose& O)
{
    EXPECT(O.Bodies>1&&O.Bodies<=4);
    for(int N=0;N<TideGarden::Count(I.Kind);++N)
    {
        const auto& J=O.J[N];
        EXPECT(std::isfinite(J.Pitch+J.Yaw+J.Roll));
        EXPECT(Length(J.P)<501&&J.X>.085f&&J.X<2.15f&&J.Y>.5f&&J.Z>.5f);
        if(Channel(N)>=0)
        {
            auto L=Signal(I,O,N);
            EXPECT(L.Tone>=0&&L.Tone<=5&&L.Level>=0&&L.Level<=75);
            if(N==1)EXPECT((I.Open>0)==(L.Tone==1));
        }
    }
    for(int K=0;K<3;++K)
    {
        EXPECT(Length(O.Target[K]-O.J[K+1].P)<.00001f);
        const V Offset=O.Muzzle[K]-O.Target[K];
        EXPECT(Length(Offset)>25&&Length(Offset)<46&&Offset.X>24);
        EXPECT(O.Target[K].Z>=58&&O.Target[K].Z<370);
        if(K)EXPECT(Length(O.Target[K]-O.J[K+5].P)<.0001f&&O.Target[K].Y*(K==2?1.f:-1.f)>100);
    }
    for(int N=0;N<O.Bodies;++N)EXPECT(O.Body[N].R>53&&O.Body[N].R<=103);
    if(I.Kind==33)for(int J=0;J<6;++J)
    {
        const auto Tip=[&](int N){const auto& T=O.J[N];return T.P+T.Forward()*(100*T.X);};
        EXPECT(Length(Tip(9+J*3)-O.J[10+J*3].P)<.001f);
        EXPECT(Length(Tip(10+J*3)-O.J[11+J*3].P)<.001f);
        EXPECT(O.J[11+J*3].P.Z>=16);
    }
    ++States;
}
static void out(V P){std::printf(" %.7g %.7g %.7g",P.X,P.Y,P.Z);}
int main()
{
    for(int Kind=Nacre;Kind<=Weaver;++Kind)
    {
        for(int Rate=30;Rate<=144;Rate=Rate==30?60:Rate==60?144:145)
        {
            FPose O;
            for(int K=0;K<Rate*12;++K)
            {
                const auto I=At(Kind,float(K)/float(Rate));
                TideGarden::Animate(I,O,1.f/float(Rate));verify(I,O);
                if(Rate!=30)continue;
                std::printf("%d %d %d %d %d %d %.7g %.7g %.7g",Kind,K,I.Phase,I.Tell,I.Lit,I.Broken,I.Charge,I.Open,I.Strike);
                for(int N=0;N<TideGarden::Count(Kind);++N)
                {
                    const auto& A=O.J[N];
                    out(A.P);out({A.Pitch,A.Yaw,A.Roll});out({A.X,A.Y,A.Z});
                    out(Channel(N)>=0?Signal(I,O,N).Color:V{});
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
            TideGarden::Animate(I,O,0);verify(I,O);
        }
    }
    std::fprintf(stderr,"Tide pose probe passed %d states, 1080 authored frames\n",States);
}
