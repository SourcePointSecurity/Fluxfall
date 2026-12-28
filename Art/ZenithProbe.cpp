#include "ZenithLinkage.h"
#include "BattalionMotion.h"
#include "VigilRules.h"
#include <cstdio>
#include <cassert>
#include <initializer_list>
using namespace ZenithLinkage;
void Check(const FState& S)
{
    assert(S.Brightness>0&&S.Brightness<30);
    assert(S.Exposure>=0&&S.Exposure<=1.0001f);
    for(auto P:S.Blade)
    {
        assert(std::fabs(P.Y)<55 && std::fabs(P.X)<46);
        assert(std::fabs(P.Roll)<70 && P.Z>72 && P.Z<108);
        assert(P.Y*P.Roll>=0);
    }
}
int main()
{
    int Samples=0;
    for(int k=0;k<3;++k)
    {
        for(int hz:{13,24,30,60,90,120,144,240})
        {
            FState S;
            ZenithRun::FPlate Guard;
            Guard.Start(1);
            for(int f=0;f<90*hz;++f)
            {
                if(f==hz)
                {
                    assert(Guard.Strike(true));
                    assert(!Guard.Strike(true));
                }
                const float Dt=1.f/hz;
                Guard.Step(Dt,1,true);
                S.Advance(k,Dt,Guard.Remain/3.6f,Guard.Cracked?1.f:0.f);
                Check(S);
                assert(S.Signal==(Guard.Remain>0?1:Guard.Cracked?2:0));
                if(f==2*hz)assert(S.Exposure>.99f);
                if(f>5*hz)assert(S.Exposure<.01f);
                ++Samples;
            }
        }
        for(int t=0;t<3;++t)
        {
            FState S;
            for(int frame=1;frame<=150;++frame)
            {
                const float T=frame/30.f;
                const bool Hit=frame>=31;
                const float Open=Hit?std::fmax(0.f,1.f-(T-1.f)/3.6f):0.f;
                S.Advance(k,1.f/30.f,Open,float(Hit));
                Check(S);
                const int Type=ZenithRun::Type(k);
                SightlineMotion::FInput I={Type,t,T*7.f,Hit?0.f:.64f,0,T,
                    Hit?0.f:T,T>3.f&&T<3.34f?3.34f-T:0.f,Hit?std::fmax(0.f,1.14f-T):0,
                    Hit?std::fmax(0.f,2.6f-T):0,0,1};
                SightlineMotion::FJoint J[12]{};
                if(k==0)SightlineMotion::Evaluate(I,J);
                else BattalionMotion::Evaluate(I,0,0,J);
                std::printf("%d %d %d %d %d",k,t,frame,S.Signal,S.Brightness);
                for(auto P:S.Blade)std::printf(" %.6g %.6g %.6g %.6g",P.X,P.Y,P.Z,P.Roll);
                for(auto P:J)std::printf(" %.6g %.6g %.6g %.6g %.6g %.6g %.6g",P.X,P.Y,P.Z,P.Pitch,P.Yaw,P.Roll,P.Stretch);
                std::printf("\n");
            }
        }
    }
    std::fprintf(stderr,"%d linkage samples and 1350 host poses\n",Samples);
}
