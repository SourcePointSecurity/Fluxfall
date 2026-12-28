#include "SemaphorePose.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <initializer_list>

static void Verify(bool Test,int Line)
{
    if(Test)return;
    std::fprintf(stderr,"Semaphore assertion failed at %d\n",Line);std::exit(2);
}
#define EXPECT(X) Verify(bool(X),__LINE__)
static int Tests=0;
static void Test(const Rehearsal::FTrack& Run,double T,float Glow,int Focus,bool Success)
{
    using namespace BrassSign;
    const auto Marker=Show(Run,true,T,Glow);
    EXPECT(Marker.Target==Focus);
    EXPECT(Show(Run,false,T,Glow).Target==-1);
    if(Focus>=0)
    {
        EXPECT(Marker.Mint==Success);
        EXPECT(Marker.Signal>=10&&Marker.Signal<=27);
        for(int K=0;K<Pieces;++K)
        {
            const auto& P=Marker.Piece[K];
            EXPECT(std::isfinite(P.X+P.Y+P.Z+P.Roll));
            EXPECT(P.Scale>.8f&&P.Scale<=1.01f&&P.Length>=0&&P.Length<=1);
            if(K<2||Success)EXPECT(P.Show);
        }
    }
    ++Tests;
}
int main()
{
    using namespace Rehearsal;
    for(int Study=0;Study<3;++Study)
    {
        FTrack R;R.Study=Study;
        Test(R,-.01f,0,-1,false);
        Test(R,Duration,0,-1,false);
        Test(R,std::numeric_limits<double>::quiet_NaN(),0,-1,false);
        for(int I=0;I<Beats;++I)
        {
            const double Begin=Period*I;
            const int K=R.Next(I);
            for(int Hz:{20,30,60,91,144,240})
            {
                double Size=6;
                for(int N=0;N<Hz*Period;++N)
                {
                    const double X=double(N)/Hz;
                    Test(R,Begin+X,0,X<Cutoff?K:-1,false);
                    if(X>=Cutoff)continue;
                    const auto A=BrassSign::Show(R,true,Begin+X,0);
                    double Sum=0;
                    for(int J=2;J<8;++J)Sum+=A.Piece[J].Length;
                    EXPECT(Sum<=Size+.0001&&std::abs(Sum-6*(1-X/Cutoff))<.0001);
                    Size=Sum;
                }
            }
            FTrack Late=R;
            EXPECT(Late.Deadline(I,Begin+Cutoff));
            Test(Late,Begin+Cutoff,0,-1,false);
            for(int N=1;N<500;++N)
            {
                FTrack Q=R;
                const double T=Begin+.01*N;
                const bool First=Q.Touch(K,T,true,false,true,false,false);
                EXPECT(First==(Study==0));
                const int End=Study==1?Echoes[I]:K;
                if(!First)
                {
                    Test(Q,T,0,End,false);
                    EXPECT(Q.Touch(End,T,Study==1,Study==2,false,false,false));
                }
                Test(Q,T,.84f,End,true);
                Test(Q,T+.41,.43f,End,true);
                Test(Q,T+.84,0,-1,false);
            }
        }
        for(int N=0;N<360;++N)
        {
            FTrack Q=R;
            const bool Win=N>=300;
            if(Study==1&&N>=130)Q.Weapons=1;
            if(Win)Q.Solved=1;
            const float Glow=Win?.84f-(N-300)*(.84f/60):0;
            auto M=BrassSign::Show(Q,true,Win?4.+N*.001:N/60.,Glow);
            std::printf("%d %d %d %d %d",Study,N,M.Target,M.Signal,int(M.Mint));
            for(auto& P:M.Piece)std::printf(" %d %.7g %.7g %.7g %.7g %.7g %.7g",int(P.Show),P.X,P.Y,P.Z,P.Roll,P.Length,P.Scale);
            std::puts("");
        }
    }
    std::fprintf(stderr,"Semaphore PASS / %d clock cases / 1080 motion samples\n",Tests);
}
