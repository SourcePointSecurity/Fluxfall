#include "../Source/Flux/SummitAct.h"
#include <cstdio>
#include <cstdlib>
using namespace SummitAct;
static void check(bool Pass,int L){ if(!Pass){std::fprintf(stderr,"Summit invariant line %d\n",L);std::exit(2);} }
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
    for(int N=0;N<Parts(I.Kind);++N)
    {
        const auto& J=O.J[N];
        EXPECT(std::isfinite(J.Pitch+J.Yaw+J.Roll));
        EXPECT(Length(J.P)<501&&J.X>.30f&&J.X<2.1f&&J.Y>.5f&&J.Z>.5f);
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
        EXPECT(Length(Offset)>25&&Length(Offset)<37&&Offset.X>24);
        EXPECT(O.Target[K].Z>=89&&O.Target[K].Z<345);
        if(K)EXPECT(Length(O.Target[K]-O.J[K+5].P)<.0001f&&O.Target[K].Y*(K==2?1.f:-1.f)>100);
    }
    for(int N=0;N<O.Bodies;++N)EXPECT(O.Body[N].R>53&&O.Body[N].R<=103);
    for(int J=0;J<2;++J)
    {
        auto attached=[&](int K,int Dest,float Len)
        {
            const FNode& A=O.J[K];
            EXPECT(Length(A.P+A.Forward()*(Len*A.X)-O.J[Dest].P)<.0005f);
        };
        if(I.Kind==Nacre)
        {
            int K=9+3*J;
            attached(K,K+1,60);attached(K+1,K+2,60);attached(K+6,K+7,92);attached(K+7,2+J,101);
            EXPECT(O.J[K+2].P.Z>=23);
        }
        if(I.Kind==Anvil)
        {
            EXPECT(O.J[9+2*J].P.Z==64);
            EXPECT(Length(O.J[15+J].P+V{53,0,0}-O.J[2+J].P)<.0001f);
        }
        if(I.Kind==Weaver)
        {
            const int K=15+3*J;
            attached(K,K+1,48);attached(K+1,K+2,48);attached(21+J,2+J,122);
        }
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
                Solve(I,O,1.f/float(Rate));verify(I,O);
                if(Rate!=30)continue;
                std::printf("%d %d %d %d %d %d %.7g %.7g %.7g",Kind,K,I.Phase,I.Tell,I.Lit,I.Broken,I.Charge,I.Open,I.Strike);
                for(int N=0;N<Parts(Kind);++N)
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
            Solve(I,O,0);verify(I,O);
        }
    }
    std::fprintf(stderr,"Summit pose probe passed %d states, 1080 authored frames\n",States);
}
