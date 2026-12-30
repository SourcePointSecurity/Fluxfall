// Run in C++20 with assertions enabled. No engine or player data.
#include "../Source/Flux/ShellBeastRules.h"
#include "../Source/Flux/SiegeRules.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

int main()
{
    using namespace ShellBeasts;
    int routes=0,waves=0,red=0,blue=0,promoted=0,disabled=0;
    // Mirror a no-player, fixed synthetic sequence of reinforcement seats.
    // Only the stock rolls advance the stream. Verify both eligible modes,
    // the Swarm exclusion and rare runs without an eligible regular.
    for(unsigned seed=0;seed<64;++seed)for(int mode=-1;mode<=3;++mode)
    for(int level=1;level<=320;++level){
        int table=0,seen=0;
        for(int round=1;round<=FluxSiege::Waves(level);++round){
            ++waves;
            int kind=Feature(seed,level,mode,round);
            assert(kind==Feature(seed,level,mode,round));
            if(!kind){++disabled;continue;}
            ++table;seen|=1<<kind;
            assert(round==2||round==5||round==8);
            assert(kind==KilnCrab||kind==Needletail);
            (kind==KilnCrab?red:blue)++;
            const int quota=FluxSiege::Squad(level,round);
            unsigned roll=seed+6057u*unsigned(round)+unsigned(level);
            int last=0,seats=0;
            bool available=false;
            for(int left=quota;left>0;--left){
                roll=roll*196314165u+907633515u;
                const int pick=int((roll>>16)%100);
                const int type=pick<16?0:pick<27?1:pick<34?2:pick<42?3:pick<50?4:pick<57?7:pick<64?8:pick<71?9:15;
                const int variant=level>=4&&pick%9==level%9;
                const int overrideId=left%9==2?27:-1;
                bool eligible=!variant&&overrideId<0&&left>1&&left<quota&&(type<3||type==4||type==7||type==9);
                const bool accepted=Seat(type,variant,overrideId,round,last,left,quota);
                assert(accepted==(eligible&&!available));
                if(accepted){last=round;++seats;++promoted;}
                available|=eligible;
            }
            assert(seats==int(available));
        }
        ++routes;
        const bool enabled=mode==0||mode==1;
        assert(table==(enabled?(level<=5?3:1):0));
        if(level<=5&&enabled)assert(seen==6);
    }
    assert(red>18000&&blue>18000&&std::abs(red-blue)<900);
    for(int type:{3,5,6,8,10,13,15,18,19,21,24,27,28,29,30,35})
        assert(!Seat(type,0,-1,5,2,12,23));
    int checks=0;
    for(int kind:{KilnCrab,Needletail})for(int hz:{20,30,45,60,90,120,144,240})
    for(int strike=0;strike<5;++strike){
        FShell unit;unit.Family=kind;
        assert(!unit.Hit(1,true,true,true));
        unit.Begin();
        const float dt=1.f/hz;
        for(int j=0;j<int(Tell(kind)*hz*.78f);j++)unit.Advance(dt);
        bool primed=strike==1||strike==2;
        bool disrupted=strike==3;
        bool crit=strike==4;
        const float hit=strike==0?.116f:primed?.125f:.01f;
        if(strike==0)assert(!unit.Hit(hit,false,false,false));
        assert(unit.Hit(hit,crit,primed,disrupted));
        unit.End(true);
        assert(unit.Cracks==1&&unit.Open>0&&unit.Releases==0&&!unit.Telling);
        assert(!unit.Hit(2,true,true,true));
        int frames=0;
        while(unit.Open>0&&frames<1000){unit.Advance(dt);++frames;}
        assert(std::abs(frames*dt-Exposure)<=dt+.0001f);
        unit.Begin();unit.End(false);unit.Begin();unit.End(true);unit.End(true);
        assert(unit.Denied==1&&unit.Releases==1&&unit.Cracks==1);
        ++checks;
    }
    std::printf("ShellBeastsProbe PASS routes=%d waves=%d disabled=%d crab=%d tail=%d recruited=%d attacks=%d\n",
        routes,waves,disabled,red,blue,promoted,checks);
}
