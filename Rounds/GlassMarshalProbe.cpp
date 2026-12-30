#include "../Source/Flux/ConvoyGiantRules.h"
#include "../Source/Flux/SiegeRules.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <initializer_list>
using namespace ConvoyGiants;
using namespace GlassMarshal;
int main()
{
    int routes=0,windows=0,visits=0,marks=0;
    for(int sector=1;sector<=32768;++sector){
        for(int mode=0;mode<=2;++mode){
            ++routes;
            assert(Survey(mode,sector)==(mode==1&&sector%4==3));
            if(!Survey(mode,sector))continue;
            assert(Appointment(mode,sector)<0&&Pick(0,mode,sector)==EKind::None);
            const int total=FluxSiege::Squad(sector,4);
            assert(Seat(4,4,total)&&!Seat(3,4,total)&&!Seat(4,3,total)&&!Seat(4,total-3,total));
            for(int lane=1;lane<=2;++lane)for(int mask=0;mask<4;++mask){
                FVisit v;
                v.Kind=EKind::Marshal;v.Mode=mode;v.Sector=sector;v.Lane=lane;v.Mask=mask;
                assert(!v.Claim(sector,mode,true,true));
                v.Down=true;
                assert(!v.Claim(sector,2,true,true)&&!v.Claim(sector+4,mode,true,true));
                assert(!v.Claim(sector,mode,false,true));
                FVisit trial=v;
                assert(!trial.Claim(sector,mode,true,false)&&trial.Settled);
                assert(!trial.Claim(sector,mode,true,true));
                assert(v.Claim(sector,mode,true,true)&&!v.Claim(sector,mode,true,true));
                const bool both=mask==3;
                assert(v.Improved()==both);
                assert(v.Grant()==(lane==1?(both?27:18):(both?52:34)));
                assert(v.Study()==(lane==1?(both?155:95):(both?245:160)));
                ++visits;
            }
        }
    }
    for(int dx=-164;dx<=164;++dx)for(int dy=-164;dy<=164;++dy)for(int dz:{-43,-42,0,42,43}){
        assert(Aligned(double(dx*dx+dy*dy),dz)==(std::abs(dz)<=42&&dx*dx+dy*dy<=114*114));++marks;
    }
    for(int lane:{1,2})for(int mode=0;mode<8;++mode)for(int band=0;band<3;++band){
        for(int fps:{20,24,30,48,60,75,90,120,144,165,200,240}){
            FSurvey s;
            for(int number=0;number<256;++number){
                s.Begin(lane,band);++windows;
                assert(s.Program==Program(lane,number,band)&&!s.Cut&&!s.Folded);
                assert(!s.Impact(0,true,true)&&!s.Impact(-1,true,true));
                const bool floor=s.Floor(),lens=s.Lens();
                assert(floor||lens);
                assert((lens&&floor)==(band==2));
                if(floor)assert(!s.Impact(.20f,true,true));
                float elapsed=0;
                while(elapsed<Warning(s.Program,band)){
                    if(s.Ready(elapsed)){
                        const bool valid=(mode&1)==0,close=(mode&2)==0;
                        assert(s.Capture(valid,close)==(valid&&close));
                        assert(!s.Capture(true,true)&&!s.Ready(elapsed+.1f));
                        assert(Warning(s.Program,band)-elapsed>1.10f);
                    }
                    elapsed+=1.f/fps;
                }
                assert(s.Locks==(floor?2:0));
                assert(s.ShutterOpen()==lens);
                assert(s.Folded==(floor&&(mode&3)==0));
                if(lens){
                    auto crit=s,primed=s;
                    assert(crit.Impact(.0001f,true,false));
                    assert(primed.Impact(.028f,false,true));
                    assert(!s.Impact(.028f,false,false));
                    if(mode&4)assert(s.Impact(.019f,false,false));
                    assert(s.Cut==bool(mode&4));
                    if(s.Cut)assert(!s.Impact(1,true,true));
                }
                assert(s.Credit()==((floor&&(mode&3)==0?1:0)|(lens&&(mode&4)?2:0)));
            }
        }
    }
    const auto inf=std::numeric_limits<float>::infinity();
    assert(std::isfinite(Weight(1,inf))&&std::isfinite(Weight(1,-inf)));
    assert(Weight(1,0)==3100&&Weight(1,101)==4848);
    std::printf("GlassMarshal PASS routes=%d visits=%d marks=%d windows=%d\n",routes,visits,marks,windows);
}
