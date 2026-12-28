#include "FireflyMotion.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

using namespace FireflyMotion;
static void Need(bool OK,const char* Message)
{
    if(!OK){std::fprintf(stderr,"FAILED %s\n",Message);std::exit(1);}
}
static bool Finite(const Joint& P)
{
    return P.Light>0&&P.Scale>.2&&std::isfinite(P.At.X+P.At.Y+P.At.Z+P.Rx+P.Ry+P.Rz+P.Light+P.Scale);
}
static void Frame(int Number,const char* Stem,const char* Name,const Joint& J,int Notes)
{
    std::printf("%d,%s%s,%0.7f,%0.7f,%0.7f,%0.8f,%0.8f,%0.8f,%0.4f,%0.4f,%d\n",
        Number,Stem,Name,J.At.X,J.At.Y,J.At.Z,J.Rx,J.Ry,J.Rz,J.Scale,J.Light,Notes);
}
int main()
{
    Joint A[FoxCount],B[BellCount];
    int Checks=0;
    double Min=1.e9,Max=-1.e9,Slip=0;
    for(int Speed: {0,40,100,153,205,310,710})
    for(int K=0;K<=4096;++K)
    {
        const double D=StrideLength*K/4096.;
        const double Time=7.*K/4096.;
        RunFox(A,D,Speed,Fraction(Time),Time,true);
        for(const auto& J:A){Need(Finite(J),"fox transform");++Checks;}
        constexpr double Offsets[]={0,.14,.56,.42};
        for(int I=0;I<4;++I)
        {
            const int Index=Limbs+I*3;
            const Point P=A[Index+2].At;
            const double Phase=Fraction(D/StrideLength+Offsets[I]);
            Min=std::min(Min,P.Z);Max=std::max(Max,P.Z);
            if(Phase<.28)
            {
                const double DX=(I>1?-1.:2.)+StrideLength*(.14-Phase)*Smooth(Speed/205.);
                Slip=std::max(Slip,std::abs(P.X-A[Index].At.X-DX)+std::abs(P.Z-5));
            }
            ++Checks;
        }
        StrikeBell(B,Fraction(Time/1.4),K%2!=0,K%7,Time,Time-.9*Fraction(Time),true);
        for(const auto& J:B){Need(Finite(J),"peal transform");++Checks;}
        for(int I=0;I<6;++I)
        {
            const auto& J=B[Chimes+I];
            Need((J.Scale==1)==(I<K%7),"note progression");
            ++Checks;
        }
    }
    std::fprintf(stderr,"Ankle range %.6f to %.6f cm. Worst stance discrepancy %.7f cm.\n",Min,Max,Slip);
    Need(Min>4.999&&Max<17.001&&Slip<.0001,"stance");
    RunFox(A,785,710,1,5,false);
    for(int I=0;I<4;++I)Need(std::abs(A[Limbs+I*3+2].At.Z-5)<1.e-6,"quiet paws");
    StrikeBell(B,.45,true,6,4,3.95,false);
    for(const auto& J:B)Need(!(J.Rx||J.Ry||J.Rz),"quiet peal");
    std::fprintf(stderr,"%d sampled joints and stance/note checks passed, plus quiet poses.\n",Checks);
    std::puts("frame,part,x,y,z,rx,ry,rz,scale,light,notes");
    double Distance=0;
    // One second at rest, approach, settle, two diversions. Six bell beats.
    for(int K=0;K<=252;++K)
    {
        const double T=K/30.;
        const double Speed=563*Smooth((T-1)*3)*Smooth((3.18-T)*3);
        Distance+=Speed/30.;
        const double Pulse=std::max(Smooth(1-std::abs(T-3.67)*2.6),Smooth(1-std::abs(T-5.33)*2.6));
        const int Notes=std::min(6,int(std::floor(T/1.4+.5)));
        const double Phase=Fraction(T/1.4);
        RunFox(A,Distance,Speed,Pulse,T,true);
        StrikeBell(B,Phase,std::abs(.5-Phase)<=.17858,Notes,T,(Notes-.5)*1.4,true);
        for(int I=0;I<FoxCount;++I)Frame(K+1,"foxfire_",FoxNames[I],A[I],0);
        for(int I=0;I<BellCount;++I)Frame(K+1,"peal_",BellNames[I],B[I],Notes);
    }
}
