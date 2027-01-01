// Portable deterministic surface test. Build with C++20 and Source/Flux as include path.
#include <cassert>
#include <cstdint>
#include "Lagoon.h"
#include <cstdio>
int main()
{
    using namespace Breakshore;
    using namespace Breakshore::Lagoon;
    int checks=0,masks=0,visible=0;
    double maxZ=0.;
    for(int kind=Strand;kind<=Delta;++kind)for(int bank=0;bank<30;++bank){
        FSample map[Nodes];
        for(int j=0;j<=Rows;++j)for(int i=0;i<=Columns;++i){
            const int index=j*(Columns+1)+i;
            map[index]=Bake(kind,bank,i,j);
            assert(Along(i)==map[index].X);
            const double v=Bank(kind,Along(i),bank)*Across(j);
            assert(InShallows(Along(i),v,80.,Bank(kind,Along(i),bank)));
        }
        for(int t=0;t<=180;++t){
            const double clock=t*TidePeriod(kind)/180.;
            const FLight light(kind,clock,bank);
            bool bright=false;
            for(auto& item:map){
                const auto full=light.At(item),quiet=light.At(item,.28);
                assert(full.Height>=2.1&&full.Height<=19.&&quiet.Height>=2.1&&quiet.Height<=9.);
                assert(full.Mask>=0.&&full.Mask<=1.&&full.Mask==quiet.Mask);
                if(full.Height>maxZ)maxZ=full.Height;
                if(item.Base==0.)assert(full.Height==2.62);
                if(full.Height>8.){
                    assert(kind==Strand&&CatchTide(kind,light.Phase,item.X,400,400));
                    ++visible;bright=true;
                }
                if(full.Mask>.5)++masks;
                ++checks;
            }
            assert(bright==(kind==Strand));
        }
    }
    assert(visible>180*30&&masks>visible);
    for(int speed=0;speed<4500;speed+=71)for(int arc=0;arc<Arcs;++arc){
        FRipple wake{10.,double(speed)};
        assert(!wake.Alive(9.99)&&wake.Alive(10.)&&!wake.Alive(10.+Lifetime));
        for(int f=1;f<=180;++f){
            const double t=10.+f/180.;
            assert(wake.Width(t,arc)>=0.&&wake.Width(t,arc)<=wake.Width(t-1./180.,arc));
            assert(wake.Radius(t,arc)>=wake.Radius(t-1./180.,arc)&&wake.Radius(t,arc)<198.);
        }
    }
    std::printf("Lagoon PASS points=%d bright=%d foam=%d peak=%.3f cm wakes=128\n",checks,visible,masks,maxZ);
}
