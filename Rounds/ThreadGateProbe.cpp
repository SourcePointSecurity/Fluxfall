#include "../Source/Flux/ThreadGateRules.h"
#include "../Source/Flux/SiegeRules.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

int main()
{
    using namespace ThreadGate;
    int gate=0,runs=0,rays=0,moves=0;
    for(int mode=-1;mode<=4;++mode)for(int bits=0;bits<32;++bits){
        const bool offer=Offered(mode,(bits&1)!=0,(bits&2)!=0,(bits&4)!=0,(bits&8)!=0,(bits&16)!=0);
        assert(offer==(mode==1&&bits==15));++gate;
    }
    for(int sector:{1,10,11,20,21,50,300,5001})
    for(int completed=0;completed<8;++completed)
    for(int stock:{0,1,994,997,998,999,1000,1001})
    for(int live:{0,1}){
        ++runs;
        FRun state;
        int count=0;
        int original=0;
        for(int round=1;round<=FluxSiege::Waves(sector);++round){
            assert(state.Move(round));
            assert(!state.Move(round-1));
            assert(!state.Move(round));
            if(round>1)original+=FluxSiege::Squad(sector,round);
            const float now=round*45.f;
            if(round!=3&&round!=6&&round!=8){
                assert(state.Need()==EStep::Rest&&!state.Accept(EStep::Hit,now));
                continue;
            }
            const int bit=round==3?1:round==6?2:4;
            if(!(completed&bit))continue;
            if(round==8){
                assert(!state.Accept(EStep::Hit,now));
                assert(state.Accept(EStep::Cross,now));
            }
            assert(!state.Accept(EStep::Cross,now));
            assert(state.Accept(EStep::Hit,now));
            assert(!state.Accept(EStep::Hit,now));
            assert(!state.Accept(EStep::Hit,now+.125f));
            assert(state.Accept(round==6?EStep::Cross:EStep::Hit,now+.2f));
            assert(!state.Accept(EStep::Hit,now+7.f));
            assert(state.Need()==EStep::Done&&state.Count()==++count);
        }
        assert(original>=192&&state.Wins==completed&&state.Count()==count);
        const int credit=count==1?3:count==2?7:count==3?12:0;
        assert(state.Bank()==credit);
        assert(!state.Settle(false,true,stock,1000)&&!state.Settled);
        const int reward=state.Settle(true,live!=0,stock,1000);
        assert(reward==(!live||stock>=1000?0:stock+credit>1000?1000-stock:credit));
        assert(!state.Settle(true,true,stock,1000)&&state.Settled);
        assert(!state.Move(14));
    }
    for(double width:{94.,134.,184.})
    for(int cm=-300;cm<=300;++cm)
    for(int height=-8;height<300;height+=3){
        FPoint start{-410.,double(cm),double(height)},end{700.,double(cm),double(height)};
        const bool hit=std::abs(cm)<=width-5.&&height>=2&&height<=244;
        assert(Pass(start,end,width,false)==hit);
        assert(Pass(end,start,width,false)==hit);
        assert(!Pass(start,end,width,true));
        assert(!Pass(start,start,width,false));
        assert(!Pass(start,end,45.,false));++rays;
    }
    for(int hz:{15,24,30,45,60,90,120,144,240})
    for(int speed:{190,410,650,1100,1900})
    for(int dir:{-1,1}){
        ++moves;
        FPoint p{-dir*402.,0,92};
        int crosses=0;
        for(int j=0;j<hz*6;++j){
            const FPoint q{p.X+dir*double(speed)/hz,0,92};
            crosses+=Pass(p,q,94.,true);p=q;
        }
        assert(crosses==1);
    }
    std::printf("ThreadGateProbe PASS offers=%d runs=%d rays=%d movement=%d\n",gate,runs,rays,moves);
}

