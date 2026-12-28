#include "MachinedPose.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main()
{
    int count=0;
    for(int i=0;i<Rivet::Families;++i)
    {
        if(!MachinedPose::Handles(i))continue;
        for(int hz:{20,24,30,60,90,120,144,240})
        {
            Rivet::FCycle c;
            int next=4;
            for(int j=0;j<hz*4;++j)
            {
                if(j==next){c.Press(i,.19f);next+=hz/4;}
                c.Step(1.f/hz);
                const auto p=MachinedPose::Resolve(i,c,float(j%hz)/hz);
                assert(std::isfinite(p.Roll)&&p.X>=-12&&p.X<57&&std::abs(p.Y)<9&&p.Z>2&&p.Z<7);
                ++count;
            }
        }
        Rivet::FCycle d;
        for(int f=0;f<90;++f)
        {
            if(f==8||f==42)d.Press(i,.44f);
            d.Step(1.f/60);
            const auto p=MachinedPose::Resolve(i,d,Rivet::Bound((f-54)/34.f));
            std::printf("%d %d %.8g %.8g %.8g %.8g %.8g %.8g\n",i,f,p.X,p.Y,p.Z,p.Pitch,p.Yaw,p.Roll);
        }
    }
    std::fprintf(stderr,"Machined %d poses PASS\n",count);
}
