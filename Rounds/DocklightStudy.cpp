#include "Docklight.h"
#include "WeatherlineMarks.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Outland::Docklight;
    unsigned cases=0;
    for(int lamp=0;lamp<3;++lamp)
    for(int motion=0;motion<2;++motion)
    for(int current=0;current<4;++current)
    for(int speed:{24,30,45,60,90,120,144,240})
    {
        const double span=current==0?2.25:current==1?8.:current==2?1.4:.18;
        double Last=0;
        for(int i=0;i<=std::ceil(speed*span)+6;++i)
        {
            const double dt=double(i)/speed;
            const bool done=dt>=span;
            const auto p=Pose(314+dt,done?0.:dt/span,done,!motion,lamp);
            assert(p.Lift>=181.&&p.Lift>=Last&&p.Lift<=195.);
            assert(std::abs(p.Rock)<=6);
            if(!motion)assert(p.Rock==0.);
            assert(p.Intensity>=.34&&p.Intensity<=1.);
            if(done)assert(p.Lift==195.&&p.Intensity==1.);
            Last=p.Lift;
            double Previous=4000.;
            for(int dist=0;dist<=900;dist+=17)
            {
                auto e=Energy(dist,p.Intensity,132.);
                assert(e<=Previous&&e>=0.&&(! (dist>=725)||e==0.)&&Energy(dist,p.Intensity,0)==0.);
                Previous=e;
                ++cases;
            }
        }
    }
    // Prove the reappearance distance is outside the cutaway distance for
    // each of lens, actor, shoulder boom and first-person lens==boom.
    for(int i=0;i<4;++i)
    for(int rate:{1,3,5,9})
    {
        bool prior=false;
        int cuts=0;
        for(int t=-160;t<=160;t+=rate)
        {
            double a=double(t*t),b=500.*500.;
            bool hide=Screened(i==0||i==3?a:b,i==1?a:b,i>=2?a:b,prior);
            if(prior!=hide)++cuts;
            if(std::abs(t)<43)assert(hide);
            prior=hide;
            ++cases;
        }
        assert(!prior&&cuts==2);
    }
    // No imprint should alter surface type, promote dry sand to an active
    // splash, duplicate an impact, or spend more than a single stride.
    using namespace Weatherline;
    for(int species=0;species<=Species;++species)
    for(int pair=0;pair<2;++pair)
    for(int hz:{24,30,60,90,120,144,240})
    {
        FSole carry;
        FStamp stamp;
        stamp.Bed=EBed::Wet;
        stamp.At=4.;
        stamp.Pet=species;
        carry.Contact(stamp,true);
        assert(stamp.Salt==0&&carry.Wetness==1.);
        stamp.Bed=EBed::Dry;
        stamp.Event=pair?EContact::Land:EContact::Walk;
        double last=1.;
        for(int i=0;i<11;++i)
        {
            stamp.At+=std::ceil(hz*.14)/hz;
            stamp.Base.X+=52.;
            stamp.Life=.7;
            carry.Contact(stamp,false);
            assert(stamp.Salt<=last&&stamp.Bed==EBed::Dry&&stamp.Radius==0);
            assert(stamp.Life==.7+(species?.85:1.56)*stamp.Salt);
            if(pair)
            {
                auto mate=stamp;
                mate.Quiet=true;
                mate.Life=.7;
                mate.Base.Y+=22.;
                const auto remaining=carry.Wetness;
                carry.Contact(mate,false);
                assert(mate.Salt==stamp.Salt&&mate.Life==stamp.Life);
                assert(remaining==carry.Wetness);
            }
            last=stamp.Salt;
            ++cases;
        }
        assert(!last);
    }
    std::printf("Docklight PASS cases=%u ages=8 jobs=4 distances=4 paired=1 species=20\n",cases);
}
