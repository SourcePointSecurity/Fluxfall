#include "../Source/Flux/ConvoyGiantRules.h"
#include "../Source/Flux/SiegeRules.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <initializer_list>
using namespace ConvoyGiants;
int main()
{
    int routes=0,interrupts=0,payments=0;
    for(unsigned seed=0;seed<512;++seed)for(int mode=0;mode<3;++mode){
        EKind previous=EKind::None;
        for(int wave=1;wave<=1700;++wave){
            ++routes;
            const bool expected=mode>0&&(wave==2||(wave>=5&&(wave-5)%(mode==1?4:3)==0));
            const auto kind=Pick(seed,mode,wave);
            assert((kind!=EKind::None)==expected);
            if(!expected)continue;
            assert(previous!=kind);
            previous=kind;
            const int total=mode==1?FluxSiege::Squad(wave,7):FluxSiege::Front(wave);
            const int stage=mode==1?7:1;
            assert(Slot(mode,stage,4,total)&&!Slot(mode,stage,3,total)&&!Slot(mode,stage,total-3,total));
            assert(!Slot(mode,stage+1,6,total));
            FVisit v;
            v.Kind=kind;v.Sector=wave;v.Mode=mode;
            assert(!v.Claim(wave,mode,true,true));
            v.Down=true;
            assert(!v.Claim(wave,mode,false,true));
            assert(!v.Claim(wave,3-mode,true,true));
            assert(!v.Claim(wave+1,mode,true,true));
            auto replay=v;
            assert(!replay.Claim(wave,mode,true,false));
            assert(!replay.Claim(wave,mode,true,true));
            assert(v.Claim(wave,mode,true,true));
            assert(!v.Claim(wave,mode,true,true));
            ++payments;
        }
    }
    for(auto k:{EKind::Ferry,EKind::Ray}){
        FVisit visit;visit.Kind=k;
        const int grant=visit.Grant(),study=visit.Study();
        for(int m=0;m<8;++m){
            visit.Mask=m;
            assert(visit.Improved()==(m==3||m==5||m==6||m==7));
            assert(visit.Improved()==(grant<visit.Grant()));
            assert(visit.Improved()==(study<visit.Study()));
        }
        for(int b=0;b<3;++b){
            assert(Tell(k,b)>1.2f&&Rest(k,b)>2.f);
            for(int side:{1,-1}){
                int safe=0;
                for(int i=0;i<Count(b);++i){
                    const auto p=Mark(k,b,side,i);
                    if(p.Safe)++safe;
                    assert(p.Radius>0&&p.Delay>=.79f);
                    if(k==EKind::Ferry&&!p.Safe){
                        const auto gap=Mark(k,b,side,2);
                        assert(std::abs(gap.Across-p.Across)>p.Radius+40);
                    }
                }
                assert(safe==(k==EKind::Ferry?1:0));
            }
        }
        for(int fps:{24,30,45,60,90,120,144,165,240}){
            FDrive d;d.Kind=k;
            for(int b=0;b<3;++b){
                d.Advance(.01f,1.f-.34f*b);
                assert(d.Phase==b);
                for(int time=0;time<fps;++time){
                    d.Start();
                    for(int tick=0;tick<time;++tick)d.Advance(1.f/fps,1.f-.34f*b);
                    assert(!d.Contact(0.f,true,true)&&!d.Contact(-1.f,true,true));
                    assert(!d.Contact(.005f,false,false));
                    assert(d.Contact(.001f,true,false));
                    assert(!d.End()&&!d.Contact(.12f,true,true));
                    assert(Stars(d.Mask)==b+1);
                    for(int tick=0;tick<fps*3;++tick)d.Advance(1.f/fps,1.f);
                    assert(d.Exposed==0&&d.Phase==b);
                    d.Start();assert(d.Contact(.035f,false,true));
                    d.Advance(3.f,1.f);d.Start();
                    assert(!d.Contact(.035f,false,false));
                    assert(d.Contact(.018f,false,false));
                    d.Advance(3.f,1.f);d.Start();
                    assert(d.End()&&!d.End());
                    interrupts+=3;
                }
            }
            assert(d.Mask==7);
        }
        assert(std::isfinite(Hull(k,1.f,std::numeric_limits<float>::infinity(),false)));
        assert(std::isfinite(Hull(k,1.f,std::numeric_limits<float>::quiet_NaN(),false)));
        assert(Hull(k,1.f,125,false)>Hull(k,1.f,125,true));
    }
    std::printf("ConvoyGiants PASS routes=%d awards=%d interrupts=%d\n",routes,payments,interrupts);
}
