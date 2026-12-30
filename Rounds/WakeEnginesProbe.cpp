#include "../Source/Flux/ConvoyGiantRules.h"
#include "../Source/Flux/SiegeRules.h"
#include "../Source/Flux/EdgeLaw.h"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace WakeEngines;
using ConvoyGiants::EKind;
int main()
{
    int routes=0,schedules=0,visits=0,flights=0,parries=0;
    for(int mode=0;mode<=2;++mode)for(unsigned seed=0;seed<512;++seed){
        EKind last=EKind::None;
        for(int sector=1;sector<=4096;++sector){
            ++routes;
            const auto kind=ConvoyGiants::Watch(seed,mode,sector);
            const bool due=mode>=1&&sector>=18&&(sector-18)%(mode==1?4:3)==0;
            assert(due==(kind!=EKind::None));
            if(!due)continue;
            ++schedules;
            assert(kind!=last);last=kind;
            assert(ConvoyGiants::Appointment(mode,sector)<0&&!ConvoyGiants::Survey(mode,sector));
            if(mode==1)assert(sector%4==2);
            const int round=mode==1?6:0;
            const int total=mode==1?FluxSiege::Squad(sector,round):FluxSiege::Front(sector);
            assert(Seat(mode,round,5,total)&&Seat(mode,round,total-5,total));
            assert(!Seat(mode,round,total-4,total)&&!Seat(mode,round,4,total));
            assert(!Seat(mode,round+1,6,total));
            for(int mask:{0,1,3}){
                ConvoyGiants::FVisit v;
                v.Kind=kind;v.Sector=sector;v.Mode=mode;v.Mask=mask;
                assert(!v.Claim(sector,mode,true,true));v.Down=true;
                assert(!v.Claim(sector,mode,false,true));
                assert(!v.Claim(sector+1,mode,true,true)&&!v.Claim(sector,3-mode,true,true));
                auto trial=v;
                assert(!trial.Claim(sector,mode,true,false)&&trial.Settled&&!trial.Claim(sector,mode,true,true));
                assert(v.Claim(sector,mode,true,true)&&!v.Claim(sector,mode,true,true));
                const bool crane=kind==EKind::Chainwright;
                const bool both=mask==3;
                assert(v.Grant()==(crane?(both?68:45):(both?34:21)));
                assert(v.Study()==(crane?(both?55:32):(both?28:16)));
                if(!crane){v.SpellStudy=true;assert(v.Study()==(both?165:110));}
                ++visits;
            }
        }
    }
    for(bool crane:{true,false})for(int stage=0;stage<3;++stage){
        assert(Wait(crane,stage)>=1.3f&&Rest(crane,stage)>2.2f);
        assert(Count(crane,stage)==(crane?1:1+stage));
        assert(std::isfinite(Weight(crane,1.f,std::numeric_limits<float>::infinity(),false)));
        assert(Weight(crane,1.f,10000.f,false)<=110500.f);
        for(int fps:{15,20,24,30,48,59,60,75,90,120,144,165,240,360}){
            for(int distance=75;distance<2975;distance+=31)for(int pattern=0;pattern<8;++pattern){
                FTravel t;t.Fire(crane,stage,float(distance));
                assert(t.Target==0&&t.Live&&t.Time==0&&!t.Mask&&!t.Lost&&!t.Stopped);
                int good=0,bad=0;
                const int stop=int((t.Deadline()+1.f)*fps*2.f);
                for(int tick=0;tick<stop&&t.Live;++tick){
                    t.Advance((tick%2?.48f:1.52f)/fps);
                    if(t.Target<0)continue;
                    assert(t.Available(t.Target)&&t.Pressure==0);
                    const int index=t.Target;
                    assert(!t.Tap(-1.f,true,true)&&!t.Tap(0.f,false,true));
                    if((pattern&(1<<index))&&t.Progress(index)>.22f){
                        auto burst=t;
                        assert(!burst.Tap(.001f,false,false)&&burst.Tap(.022f,false,true));
                        assert(t.Tap(.0001f,true,false)&&!t.Close(index,true));
                        ++good;
                    }else if(crane?t.Time>=t.Deadline():t.Progress(index)>=1.f){
                        assert(t.Close(index,false)&&!t.Close(index,false));
                        ++bad;
                    }
                }
                assert(!t.Live&&t.Target==-1&&good+bad==t.Total()&&good==t.Stopped&&bad==t.Lost);
                assert(t.Mask==(1<<t.Total())-1&&t.Time<t.Deadline()+.14f);
                assert(!t.Tap(1.f,true,true));
                ++flights;
            }
        }
    }
    for(int item=0;item<EdgeLaw::Count;++item)for(int layout=0;layout<3;++layout){
        const auto blade=EdgeLaw::Sheet(item,35,0,1,0,0);
        assert(EdgeLaw::Action(layout,false,false,layout==0,layout==1,layout==2,false,false,false)==EdgeLaw::Strike);
        for(int distance=0;distance<650;++distance)for(int angle=-90;angle<=90;angle+=15){
            const auto facing=std::cos(angle*.0174532925199433);
            const bool allowed=WithinParry(distance,facing,blade.Reach);
            assert(allowed==(std::abs(angle)<=60&&distance<=blade.Reach+66.));
            ++parries;
        }
    }
    assert(Credit(0)==1&&Credit(1)==3&&Credit(3)==3);
    std::printf("WakeEngines PASS routes=%d schedules=%d awards=%d flights=%d parries=%d\n",routes,schedules,visits,flights,parries);
}
