#include "../Source/Flux/MaelKinetics.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
using namespace MaelKinetics;
void Require(bool V,const char* Reason)
{
    if(!V){std::fprintf(stderr,"FAIL %s\n",Reason);std::exit(1);}
}
int main()
{
    for(int T:{11,21})
    {
        float Lo=99,Hi=0,Eye=0,Gap=0,Low=999;
        int Samples=0;FPose P;
        for(int F=1;F<=50240;++F)
        {
            const bool Clip=F<=240;
            auto Rnd=[](){return float(std::rand())/RAND_MAX;};
            FState I;I.Kraken=T==11;
            I.Rage=Clip?F>106:Rnd()>.5f;
            const int Stage=F<90?F-38:F<163?F-111:F-188;
            const int Mask=T==11?3:7;
            if(Clip)
            {
                I.Cast=(I.Kraken?1:4)+(F<90?0:F<163?1:2);I.Want=F>89&&F<163?1:Mask;
                I.Time=F/30.f;I.Step=.26f*F;
                I.Walk=Ease((36-F)/13.f)+Ease((F-219)/13.f);
                I.Aim=-10+5*std::sin(F*.061f);
                I.Lit=Stage>0&&Stage<=45?(F<90?Mask:F<163?1:Mask):0;
                I.Charge=I.Lit?Limit(Stage/45.f):0;
                I.Raise=F<163?Ease((Stage-46)/3.f)*(1-Ease((Stage-49)/10.f)):0;
                I.Broken=F>207?(F>222?Mask:1):0;
                I.Open=F>222?1.8f:0;
                I.Struck=F>=208&&F<218?(218-F)*.03f:0;
            }
            else
            {
                I.Cast=(I.Kraken?1:4)+(F%3);I.Want=Mask;
                I.Time=3600*Rnd();I.Step=6.29f*Rnd();I.Walk=Rnd();I.Aim=32*Rnd()-19;
                I.Lit=std::rand()%(Mask+1);I.Broken=std::rand()%(Mask+1);
                I.Charge=Rnd();I.Raise=Rnd();I.Open=F%11?0.f:Rnd();
                I.Struck=.3f*Rnd();I.Disabled=F%7?0.f:Rnd();
            }
            Solve(I,P,Clip?1.f/30:0);
            const auto& J=P.J;
            const auto V=P.Target[I.Kraken?2:1];
            Eye=std::max(Eye,Length(V-V3{0,0,164}));
            auto Chain=[&](int N,int Count)
            {
                for(int K=N;K<N+Count;++K)
                    Gap=std::max(Gap,Length(At(J[K],{30,0,0})-J[K+1].P));
            };
            for(int K=0;K<(I.Kraken?4:2);++K)
            {
                const int A=(I.Kraken?4:2)+3*K;
                Chain(A,2);Low=std::min(Low,J[A+2].P.Z-11);
            }
            if(I.Kraken){Chain(16,5);Chain(22,5);Chain(28,3);Chain(32,3);}
            else{Chain(8,4);Chain(14,4);Chain(20,4);Chain(26,3);Chain(30,1);Chain(32,1);}
            for(int K=0;K<(I.Kraken?40:34);++K)
            {
                const FJoint& A=J[K];
                Lo=std::min(Lo,A.Sx);Hi=std::max(Hi,A.Sx);
                Require(std::isfinite(A.Pitch+A.Yaw+A.Roll+A.Sx+A.Sy+Length(A.P)),"invalid joint");
                if(Clip)std::printf("%d %d %d %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n",T,F,K,A.P.X,A.P.Y,A.P.Z,A.Pitch,A.Yaw,A.Roll,A.Sx,A.Sy);
            }
            ++Samples;
        }
        std::fprintf(stderr,"ID %d %d poses, scale %.3f..%.3f eye %.3f gap %.6f sole floor %.4f\n",T,Samples,Lo,Hi,Eye,Gap,Low);
        Require(Lo>.2f&&Hi<2.1f&&Eye<28&&Gap<.001f&&Low>=0,"joint envelope");
    }
}

