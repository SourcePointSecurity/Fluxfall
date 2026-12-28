#include <cstdio>
#include <initializer_list>
#include <cassert>
#include <cmath>
#include "CourtMotion.h"
using namespace CourtMotion;
void Samples()
{
    auto* Out=std::fopen("CourtSamples.csv","w");assert(Out);
    int Samples0=0;
    int Observed=0;
    int Shadowed=0;
    for(int K=1;K<=4;++K)
    {
        const char* Name[]={"","red","teal","veil","gold"};
        for(int T=0;T<162;++T)
        {
            Input I;I.Kind=K;I.Time=T/30.f;
            if(T>=1&&T<=48)
            {
                I.Walk=1;I.Phase=std::fmod(T/16.f,1.f);
                I.Heading=T<=16?0.f:T<=32?90.f:-110.f;
            }
            if(T>=49&&T<=96)I.Tell=(T-48)/48.f;
            if(T>=97&&T<=116)I.Strike=(117-T)/20.f;
            if(T>=117&&T<=135)I.Broken=(136-T)/19.f;
            if(T>=136){I.Tell=1;I.Hit=(T%4)/3.f;I.LowMotion=T%2==1;}
            Rig R;Solve(R,I);
            for(int J=0;J<Count(K);++J)
            {
                const auto& M=R.Part[J];
                assert(std::isfinite(M.Stretch+M.Pitch+M.Yaw+M.Roll+M.At.Len())&&M.Stretch>.015f&&M.Stretch<4);
                assert(M.At.Len()<300);
                std::fprintf(Out,"%d,%d,%d,fold_%s_%s,%f,%f,%f,%f,%f,%f,%f\n",K,T,J,Name[K],PartName(K,J),M.At.X,M.At.Y,M.At.Z,M.Yaw,M.Pitch,M.Roll,M.Stretch);
                ++Samples0;
            }
            if((T>=49&&T<=96)||T>=136||T==0)
            {
                auto Face=R.Part[1].Place({5.25f,0,.5f});
                for(float Scale:{.88f,.95f,1.f,1.07f,1.08f})
                for(float Yaw:{-45.f,-35.f,-20.f,0.f,20.f,35.f,45.f})
                for(float D:{185.f,275.f,550.f,1800.f})
                {
                    auto Eye=V{std::cos(Yaw*Radians)*D,std::sin(Yaw*Radians)*D,162.f-(K==3?85.f:0.f)};
                    auto Delta=Face*Scale-Eye;
                    float Depth=Delta.Len();auto Dir=Delta*(1.f/Depth);
                    bool Hidden=false;
                    for(int H:{35,78,121})
                    {
                        auto To=V{0,0,H*Scale}-Eye;
                        float L=To.X*Dir.X+To.Y*Dir.Y+To.Z*Dir.Z;
                        if(L>0&&L<Depth&&(To-Dir*L).Len()<39*Scale)Hidden=true;
                    }
                    ++Observed;Shadowed+=Hidden;
                }
            }
            for(int N=0;N<2;++N)
            {
                auto Check=[&](int A,int B,float Z=0.f){assert((R.Part[A].Place({40,0,0})-R.Part[B].At-V{0,0,Z}).Len()<.0001f);};
                Check(5+N,7+N);Check(7+N,9+N);
                if(K!=3){Check(11+N,13+N);Check(13+N,15+N,11);}
                assert(R.Tip[N].Z>10);
            }
        }
    }
    std::printf("Mask sample shots %d, body shadowed %d\n",Observed,Shadowed);
    assert(!Shadowed);
    std::fclose(Out);
    std::printf("Folded Court pose samples %d across 648 rigs\n",Samples0);
}
