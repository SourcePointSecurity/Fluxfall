#include "TandemMotion.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <initializer_list>
#include <cmath>
namespace M=Tandem::Linkage;
void Check(int K,float T,float V,float W,float H,float C)
{
    const auto A=M::Solve(K,T,V,W,H,C);
    const auto B=M::Solve(K,T,V,W,H,C);
    assert(A.Power>0&&A.Power<64&&A.Lamp>=0&&A.Lamp<4);
    if(W>=1.f)assert(A.Part[0].Pitch==0&&A.Part[0].Roll==0&&A.Part[1].X==39.f);
    assert(A.Part[1].X>=26.f&&A.Part[1].X<=39.f);
    for(int i=0;i<M::Count(K);++i)
    {
        assert(M::Parent(K,i)<i&&(!i||M::Parent(K,i)>=0));
        const auto X=A.Part[i],Y=B.Part[i];
        assert(X.X==Y.X&&X.Y==Y.Y&&X.Z==Y.Z&&X.Pitch==Y.Pitch&&X.Roll==Y.Roll&&X.Yaw==Y.Yaw);
        assert(std::fabs(X.Roll)<360&&std::fabs(X.Pitch)<180&&std::fabs(X.Yaw)<=360);
        assert(std::fabs(X.X)<=45&&std::fabs(X.Y)<=55&&std::fabs(X.Z)<=11);
    }
}
void Store(int K,int F,float T,float V,float W,float H,float C)
{
    Check(K,T,V,W,H,C);
    auto Q=M::Solve(K,T,V,W,H,C);
    std::printf("%d %d %d %d %.5g %.5g %.5g %.5g %.5g %.5g",K,F,Q.Lamp,Q.Power,M::Nose(K),T,V,W,H,C);
    for(int i=0;i<M::Count(K);++i)
    {
        const auto A=Q.Part[i];
        std::printf(" %d %.7g %.7g %.7g %.7g %.7g %.7g",M::Parent(K,i),A.X,A.Y,A.Z,A.Pitch,A.Yaw,A.Roll);
    }
    std::puts("");
}
int main()
{
    int Cases=0;
    assert(M::Count(-1)==0&&M::Count(2)==0);
    for(int K:{0,1})
    {
        for(int i=0;i<250000;++i)
        {
            Check(K,i*.01623f,(i%17)/16.f,(i%97)/96.f,(i%21)/20.f,(i%43)/42.f);
            ++Cases;
        }
        for(float f:{-10.f,5.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()})
            Check(K,f,f,f,f,f);
        for(int f=1;f<=180;++f)
        {
            const float t=(f-1)/30.f;
            const float Cruise=M::Smooth((t-.4f)/.5f)*(1-M::Smooth((t-1.f)/.6f));
            const float Work=M::Smooth((t-1.56f)/.87f)*(1-M::Smooth((t-3.05f)/.76f));
            const float Hit=M::Unit(1-std::fabs(t-4.04f)/.24f);
            const float Cheer=M::Smooth((t-4.4f)/.46f)*(1-M::Smooth((t-5.37f)/.52f));
            Store(K,f,t,Cruise,Work,Hit,Cheer);
        }
        for(int i=0;i<256;++i)
        {
            const float t=2.491f*i;
            Store(K,i+181,t,float((i>>1)&1),float(i%16)/15.f,float((i>>5)&1),float((i>>6)&1));
        }
    }
    std::fprintf(stderr,"%d motion checks, 872 pose samples\n",Cases);
}
