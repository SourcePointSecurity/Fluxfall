#include "RivetCycle.h"
#include <cstdio>
#include <cassert>
#include <initializer_list>
#include <cmath>

using namespace Rivet;
int main()
{
    int strokes=0,bodies=0,poses=0;
    for(int model=0;model<Families;++model)
    {
        const auto& p=Ports[model];
        assert(p.Y>0&&p.Y<14&&p.Z>1.8f&&p.Z<10.f&&p.Delay>=0.f&&p.Delay<.08f);
        for(int hz : {20,24,30,60,75,120,165,240})
        {
            for(float delay : {.037f,.064f,.132f,.31f,.575f})
            {
                FCycle c;
                const float dt=1.f/hz;
                for(int i=0;i<16;++i)
                {
                    const int steps=int(std::ceil(delay*hz));
                    c.Press(model,delay);
                    int n=0;
                    for(int j=0;j<=steps;++j)
                    {
                        c.Step(dt);
                        const FMechanism s=c.Sample(model,float(j)/steps);
                        assert(c.Heat>=0&&c.Heat<=1&&s.Mist>=0&&s.Mist<=1&&s.Stroke>=0&&s.Stroke<=1);
                        if(Gas(model)&&s.Mist>0)
                        {
                            auto jet=Vent(p.Feed,c.Age,c.Heat,s.Mist);
                            assert(jet.Width>.1f&&jet.Width<2&&jet.Length>.05f&&jet.Length<1.3f);
                            assert(std::isfinite(jet.Twist)&&std::abs(jet.Lift)<9);
                        }
                        assert(s.X<=.0001f&&s.X>=-4.471f&&std::isfinite(s.Pitch));
                        if(c.Due(model)){++n;c.Pending=false;}
                        ++poses;
                    }
                    assert(n==1);++strokes;
                }
                assert(c.Held==(model==7?6:0));
                for(int j=0;j<hz*2;++j)c.Step(dt);
                const auto tail=c.Sample(model,0);
                assert(!tail.Mist&&!tail.Valve&&!tail.Stroke&&!tail.X&&!c.Heat);
                for(int j=0;j<18;++j)
                {
                    FBody item;
                    item.Start(j);
                    const auto motion=Launch(model,j,j%2==0);
                    assert(motion.Side>=110&&motion.Side<=228&&motion.Up>0);
                    float z=155.4f,v=motion.Up,touch=0;
                    const float ideal=(v+std::sqrt(v*v+2*Gravity*z))/Gravity;
                    for(int k=0;k<hz*3&&item.Live();++k)
                    {
                        item.Age+=dt;
                        if(item.Settled)continue;
                        z+=v*dt-Drop(dt);v-=dt*Gravity;
                        if(z<0)
                        {
                            if(!touch)touch=item.Age;
                            z=0;v=item.Rebound(-v,static_cast<EDie>(j%4));
                        }
                        assert(item.Impacts<=Taps&&z>=0&&item.Fade()>=0);
                    }
                    assert(item.Settled&&!item.Live()&&std::abs(touch-ideal)<=dt+.0001f);
                    ++bodies;
                }
            }
        }
    }
    std::fprintf(stderr,"Rivet PASS %d firing intervals, %d poses and %d physical lifetimes\n",strokes,poses,bodies);
    for(int i=5;i<=12;++i)
    {
        FCycle c;
        for(int frame=0;frame<90;++frame)
        {
            if(frame==8||frame==42)c.Press(i,.44f);
            c.Step(1.f/60.f);
            const auto s=c.Sample(i,Bound((frame-54)/34.f));
            const auto& b=Seats[i-5];
            std::printf("%d %d %.8g %.8g %.8g %.8g %.8g %.8g\n",i,frame,
                b.X+(i==7||i==10?0.f:i==11?1.28f:i==5?2.16f:1.86f)+s.X,
                b.Y+(i==7||i==10?-1.15f:-1.1f)+s.Y,b.Z+s.Z,s.Pitch,s.Valve,s.Mist);
        }
    }
}
