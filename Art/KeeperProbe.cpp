#include "KeeperMotion.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace AuroraBook;
using namespace AuroraMotion;
int main()
{
    int count=0;
    for(int id=0;id<End;++id)
    {
        const int m=KeeperMotion::Family(id);
        if(m<0) continue;
        assert(m==Fanlight+Family(id));
        int n=0;
        for(int hz : {24,30,60,90,120,144,240})for(int k=0;k<9;++k)
        {
            FDrive d;
            for(int j=0;j<k;++j)d.Fire(m,.32f,.99f,true);
            for(int j=0;j<=hz;++j)
            {
                const float t=float(j)/hz;
                d.Advance(1.f/hz,t,t,t);
                const auto stock=d.Solve(m,j%2!=0,true,t);
                auto r=stock;
                KeeperMotion::Articulate(m,d,r,t);
                assert(r.Cradle==stock.Cradle && r.Stroke==stock.Stroke && r.Motion[3].Pitch==0);
                const auto& a=r.Motion[4];
                assert(std::isfinite(a.Roll));
                if(m==Tapper)assert(a.Shift.Z>=0.f && a.Shift.Z<=2.0f && r.Motion[0].Shift.X==stock.Cradle);
                if(m==Longspur)assert(a.Shift.X==53 && a.Pitch==-13);
                if(m==Tine)assert(a.Shift.X>=-1.8f && a.Shift.X<=0.f && r.Motion[0].Yaw<=0 && r.Motion[0].Yaw>=-25.f && r.Motion[1].Yaw<=25.f);
                ++n;
            }
        }
        count+=n;
        FDrive d;
        for(int f=0;f<=120;++f)
        {
            const float reload=Clamp((f-61)/59.f);
            if(f==10||f==33)d.Fire(m,.39f,1.f,true);
            d.Advance(1.f/60,f>=14&&f<=29?1.f:0.f,0,0);
            auto r=d.Solve(m,true,true,reload);
            KeeperMotion::Articulate(m,d,r,reload);
            r.Motion[3]=Trigger(r.Kick);
            std::printf("%d %d %.8g %.8g",id,f,reload,r.Stroke);
            for(auto a:r.Motion)std::printf(" %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g",a.Pivot.X,a.Pivot.Y,a.Pivot.Z,a.Shift.X,a.Shift.Y,a.Shift.Z,a.Pitch,a.Yaw,a.Roll);
            std::puts("");
        }
    }
    assert(count==3*9*(24+30+60+90+120+144+240+7));
    std::fprintf(stderr,"KeeperMotion PASS %d poses and %d animation rows\n",count,3*121);
}
