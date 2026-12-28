#include "MoonsailDrive.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <vector>
using namespace MoonsailDrive;
#define CHECK(test) do{if(!(test)){std::fprintf(stderr,"Probe error %d sample %d sequence %d\n",__LINE__,N,Seq);std::exit(1);}}while(false)
static Motion Action(float T)
{
    Motion M;
    M.Clock=T;
    M.Entry=Sat(T/1.65f);
    M.Fall=Sat((T-15.5f)/1.8f);
    M.Phase=T<1.65f?-1:T<5.7f?0:T<9.35f?1:T<15.5f?2:3;
    M.Banners=.5f*Rise(T,5.7f,6.49f)+.5f*Rise(T,9.35f,10.14f);
    M.Forward=Sin(T*2.9f)*.82f;
    M.Slip=Sin(T*2.6f)*.8f;
    const auto cast=[&](float Start,float Delay,int K,int Pick)
    {
        const float Fraction=T-Start;
        if(Fraction<0||Fraction>Delay+.46f)return;
        M.Action=K;M.Target=Pick;
        M.Raise=Fraction<Delay?Sat(Fraction/Delay):0;
        M.Strike=Fraction>=Delay?Sat(1-(Fraction-Delay)/.46f):0;
    };
    cast(2.41f,1.72f,1,1);cast(6.18f,1.805f,2,2);cast(9.4f,2.12f,3,0);
    cast(12.25f,1.49f,1,2);
    if(T>=13.27f)
    {
        M.Broken=2;
        M.Stagger=Sat(1-(T-13.27f)*.5f);
        M.Strike=0;
        M.Raise=.685f*Rise(M.Stagger,.91f,1.f);
    }
    M.Hurt=Sat(1-std::fabs(1.99f-T)*12.f);
    return M;
}
static Motion Stress(int N)
{
    // Deterministic phase sweeps. No gameplay or entropy source is needed.
    Motion M;
    const float T=N/127.f;
    M.Clock=T;M.Forward=Sin(T*7.81f);M.Slip=Sin(T*3.96f);
    M.Phase=N%3;
    M.Hurt=N%7==0?Sin(T)*.5f+.5f:0;
    M.Action=1+N/83%3;M.Target=M.Action==3?0:1+N/61%2;
    const float W=float((N*17)%131)/130;
    switch((N/29)%6)
    {
    case 0:M.Raise=W;break;
    case 1:M.Strike=W;break;
    case 2:M.Stagger=W;M.Broken=M.Target;M.Action=0;M.Target=-1;break;
    case 3:M.Phase=-1;M.Entry=W;M.Action=0;M.Target=-1;break;
    case 4:M.Phase=3;M.Fall=W;M.Action=0;M.Target=-1;break;
    default:break;
    }
    return M;
}
int main(int argc,char** argv)
{
    std::vector<V> Hull[Count];
    if(argc>1)
    {
        std::ifstream File(argv[1]);
        for(auto& Part:Hull)
        {
            int Num=0;
            if(!(File>>Num)||Num<4||Num>8000)return 2;
            Part.resize(Num);
            for(V& P:Part)if(!(File>>P.X>>P.Y>>P.Z))return 3;
        }
    }
    float Floor=1e5f,Top=0,Widest=0;
    int LowJoint=0,HighJoint=0,WideJoint=0,Sample=0;
    float Small[Count],Large[Count],zmin=1000,zmax=0,radius=0;
    for(int I=0;I<Count;++I){Small[I]=1000;Large[I]=0;}
    int Samples=0;
    for(int Seq=0;Seq<2;++Seq)for(int N=0;N<(Seq?68000:865);++N)
    {
        const Motion M=Seq?Stress(N):Action(N/50.f);
        Frame F;Solve(F,M);++Samples;
        if(M.Phase>=0&&M.Phase<3)CHECK((F.Center[0]-V{63,0,220}).Len()<.001f);
        CHECK((F.Center[0]-F.Part[1].At).Len()<.001f);
        if(!Seq)
        {
            std::printf("%d %d %d %d %.7g %.7g %.7g %.7g %.7g",N,M.Phase,M.Action,M.Target,M.Raise,M.Strike,M.Stagger,M.Entry,M.Fall);
            for(float L:F.Level)std::printf(" %.7g",L);
        }
        for(int J=0;J<Count;++J)
        {
            const auto& P=F.Part[J];
            CHECK(std::isfinite(P.Pitch+P.Yaw+P.Roll+P.SX+P.At.Len()));
            if(argc>1)
            {
                const V X=P.Place(1)-P.At,Y=P.Place(0,1)-P.At,Z=P.Place(0,0,1)-P.At;
                for(const V& Point:Hull[J])
                {
                    const auto At=P.At+X*Point.X+Y*Point.Y+Z*Point.Z;
                    const float RR=At.X*At.X+At.Y*At.Y;
                    if(At.Z<Floor){Floor=At.Z;LowJoint=J;Sample=N;}
                    if(At.Z>Top){Top=At.Z;HighJoint=J;}
                    if(RR>Widest){Widest=RR;WideJoint=J;}
                }
            }
            Small[J]=std::min(Small[J],P.SX);Large[J]=std::max(Large[J],P.SX);
            CHECK(P.SX>.05f&&P.SX<2.33f&&P.At.Z>0&&P.At.Z<=540);
            zmin=std::min(zmin,P.At.Z);zmax=std::max(zmax,P.At.Z);
            radius=std::max(radius,std::sqrt(P.At.X*P.At.X+P.At.Y*P.At.Y));
            if(!Seq)std::printf(" %.7g %.7g %.7g %.7g %.7g %.7g %.7g",P.At.X,P.At.Y,P.At.Z,P.Pitch,P.Yaw,P.Roll,P.SX);
        }
        for(float Level:F.Level)CHECK(Level>=-.001f&&Level<6.1f);
        CHECK((F.Part[3].Tip(86)-F.Part[4].At).Len()<.001f);
        CHECK((F.Part[4].Tip(72)-F.Part[5].At).Len()<.001f);
        for(int J=0;J<2;++J)
        {
            const float S=J==0?-1.f:1.f;
            CHECK((F.Part[9+J].Place(-8,S*116,0)-F.Part[11+J].At).Len()<.001f);
            CHECK((F.Part[13+J].Tip(75)-F.Part[15+J].At).Len()<.001f);
            CHECK((F.Part[19+J].Tip(76)-F.Part[21+J].At).Len()<.001f);
            CHECK((F.Part[21+J].Tip(82)-F.Part[23+J].At).Len()<.001f);
            CHECK((F.Part[17+J].Tip(22)-F.Port[J]).Len()<.001f);
            CHECK(F.Center[1+J].Y*S>90&&F.Port[J].Z>0);
            CHECK((F.Center[0]-F.Center[1+J]).Len()>103);
        }
        if(!Seq)
        {
            for(V Q:F.Center)std::printf(" %.7g %.7g %.7g",Q.X,Q.Y,Q.Z);
            for(V Q:F.Port)std::printf(" %.7g %.7g %.7g",Q.X,Q.Y,Q.Z);
            std::printf("\n");
        }
    }
    if(argc>1)
    {
        std::fprintf(stderr,"Hull extrema both tiers: min Z %.3f J%d sample %d, max Z %.3f J%d, max R %.3f J%d\n",Floor,LowJoint,Sample,Top,HighJoint,std::sqrt(Widest),WideJoint);
        if(Floor<0||Top>540||std::sqrt(Widest)>370)return 4;
    }
    std::fprintf(stderr,"PASS %d native pose samples. Pivots Z %.3f-%.3f, radial max %.3f\n",Samples,zmin,zmax,radius);
    for(int J=0;J<Count;++J)if(Small[J]<.99f||Large[J]>1.01f)std::fprintf(stderr,"Part %d span %.3f to %.3f\n",J,Small[J],Large[J]);
}
