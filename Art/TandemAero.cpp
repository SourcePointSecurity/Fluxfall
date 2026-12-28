#include "TandemFlight.h"
#include <cstdio>
#include <cmath>
#include <initializer_list>
#include <cassert>
int main()
{
    using namespace TandemFlight;
    double Gap=1e9,Low=1e9,High=0,MaxSpeed=0,Court=1e9;
    long long Frames=0;
    for(int Z=0;Z<3;++Z)for(int Offset=0;Offset<3;++Offset)
    for(int Stride:{1,2})for(int Band=0;Band<3;++Band)
    for(int Hz:{20,30,60,120,240})for(int J=0;J<60;++J){
        TandemRun::FRelay R;
        R.Begin(Z,2,757,0);R.Phase=Band;R.Links=Band;R.Offset=Offset;R.Stride=Stride;
        const double Dt=1./Hz;
        const double Begin=J*1.91;
        FPosition Last[2]={};
        for(int K=0;K<=int(Hz*3.5);++K){
            R.Age=float(K*Dt);
            const auto A=Point(R,0,Begin+K*Dt),B=Point(R,1,Begin+K*Dt);
            Gap=std::min(Gap,(A-B).Length());
            for(int Role=0;Role<2;++Role){
                auto P=Role==0?A:B;
                if(K)MaxSpeed=std::max(MaxSpeed,(P-Last[Role]).Length()*Hz);
                Last[Role]=P;
                Low=std::min(Low,P.Z);High=std::max(High,P.Z);
                if(std::hypot(P.X-3200.,P.Y)<1200.)Court=std::min(Court,P.Z);
                assert(P.X>200.&&P.X<6300.&&std::abs(P.Y)<3000.);
            }
            ++Frames;
        }
    }
    std::printf("Frames %lld, min separation %.2f, elevation %.2f..%.2f, court %.2f cm, peak %.2f m/s\n",
        Frames,Gap,Low,High,Court,MaxSpeed*.01);
    std::fflush(stdout);
    assert(Gap>=185.&&Low>=275.&&High<=1400.&&Court>=585.&&MaxSpeed<=4100.);
    std::puts("Aerial rehearsal PASS");
}
