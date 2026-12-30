#include "../Source/Flux/PressureworksRules.h"
#include "../Source/Flux/EdgeLaw.h"
#include <cstdio>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <limits>

using namespace Pressureworks;
int main()
{
    int checks=0;
    for(auto K:{EKind::Jack,EKind::Bell,EKind::Reel})
        for(int fps:{20,30,60,72,90,120,144,240})for(int f=-fps;f<fps*26;++f){
            const double t=double(f)/fps;
            const auto J=Gear(K,t,false),R=Gear(K,t+2.,false),Q=Gear(K,t,true);
            assert(std::abs(J.Piston)<=2.4&&std::abs(J.Lock)<=4.3);
            assert(std::abs(J.Skirt)<=5.2&&std::abs(J.Clapper)<=6.64&&std::abs(J.Counter)<=11.3);
            assert(std::abs(J.Wheel)<=360.01&&std::abs(J.Hood)<=1.82&&std::abs(J.Rock)<=1.38);
            assert(J.Lamp>=.4499f&&J.Lamp<=.6101f);
            assert(std::abs(J.Piston-R.Piston)<1.e-7&&std::abs(J.Lock-R.Lock)<1.e-7&&
                   std::abs(J.Skirt-R.Skirt)<1.e-7&&std::abs(J.Clapper-R.Clapper)<1.e-7&&
                   std::abs(J.Counter-R.Counter)<1.e-7&&std::abs(J.Hood-R.Hood)<1.e-7&&
                   std::abs(J.Rock-R.Rock)<1.e-7&&std::abs(std::remainder(J.Wheel-R.Wheel,360.))<1.e-7);
            assert(Q.Lamp==.53f&&Q.Piston==0&&Q.Lock==0&&Q.Skirt==0&&Q.Counter==0&&
                   Q.Clapper==0&&Q.Wheel==0&&Q.Hood==0&&Q.Rock==0);
            ++checks;
        }
    std::printf("Running gear PASS %d loops\n",checks);
    int draws=0,layouts=0,contacts=0,cases=0;
    int entries[3][6]={};
    for(unsigned seed=0;seed<65536;++seed){
        const auto v=seed*131071u;
        int first=0,second=0;
        for(int i=0;i<3;++i){
            const auto a=Choice(v,i),b=Choice(v,i+3);
            assert(a!=b);
            first|=1<<int(a);second|=1<<int(b);
            ++entries[int(a)][i];++entries[int(b)][i+3];
            draws+=2;
        }
        assert(first==7&&second==7);
    }
    for(const auto& row:entries)for(int n:row)assert(n>18000&&n<26000);
    for(int mode=-1;mode<=3;++mode)for(int m=0;m<32;++m){
        bool siege=m&1,real=m&2,arena=m&4,trial=m&8;
        int sector=m&16?1:0;
        assert(Enabled(mode,sector,siege,real,arena,trial)==
               (mode>=0&&mode<=2&&sector>0&&siege&&arena&&(real||trial)));
        ++cases;
    }
    for(int x=-7600;x<=7600;x+=25)for(int y=-7600;y<=7600;y+=25){
        const bool place=Site(x,y);
        if(place){
            const auto d=std::hypot(double(x),double(y));
            assert(d>=1040&&d<=7350);
            assert(std::abs(y)>=266||std::abs(x)>=2750);
        }
        ++layouts;
    }
    for(int role=-1;role<=40;++role)for(int i=0;i<16;++i){
        if(CanMove(role,i&1,i&2,i&4,i&8)){
            assert(!i&&role>=0&&role<=19);
            assert(role!=5&&role!=6&&role!=8&&role!=3&&role!=14);
        }
    }
    for(int fps:{20,24,30,45,59,60,72,75,90,100,119,120,144,165,200,240,360}){
        for(auto kind:{EKind::Jack,EKind::Bell,EKind::Reel}){
            for(int cm=0;cm<915;++cm){
                FImpulse t{ThrowDistance(kind,float(cm)),ThrowTime(kind)};
                if(kind==EKind::Bell)assert(t.Span==0||cm-t.Span>=101);
                float travel=0;
                assert(t.Travel(-1)==0&&t.Travel(0)==0);
                assert(t.Travel(std::numeric_limits<float>::quiet_NaN())==0);
                for(int i=0;i<fps;++i){
                    const float speed=t.Speed();
                    auto step=t.Travel((i%2?.55f:1.45f)/fps);
                    assert(step>=-.0002f&&t.Speed()<=speed+.0002f);
                    travel+=step;
                }
                assert(t.Time==t.Seconds&&std::abs(travel-t.Span)<.005);
                assert(t.Speed()==0&&t.Travel(10)==0);
                ++contacts;
            }
        }
        FImpulse piston{ThrowDistance(EKind::Jack,0.f),ThrowTime(EKind::Jack)};
        float pos=965.f;
        for(int i=0;i<fps;++i){
            const float speed=piston.Speed();
            const float distance=piston.Travel(1.f/fps);
            if(pos+distance>=1194.f-BodyRadius){
                assert(WallPower(speed)>45);
                assert(Contact(EKind::Jack,0)+WallPower(speed)>110);break;
            }
            pos+=distance;
        }
        assert(pos>=1080&&pos<=1158);
    }
    int swings=0,heavy=0;
    for(int id=0;id<EdgeLaw::Count;++id)for(int rank=0;rank<4;++rank){
        const auto blade=EdgeLaw::Sheet(id,1200,5,12,4480,rank?2+(rank<<2):0);
        const double cone=std::cos(blade.Degrees*.0174532925199433);
        for(int cm=0;cm<528;++cm)for(int degrees=0;degrees<=180;degrees+=3){
            const double dot=std::cos(degrees*.0174532925199433);
            const bool expected=cm>1&&cm<=blade.Reach+28&&degrees<=27&&degrees<=blade.Degrees;
            assert(InStroke(double(cm),dot,blade.Reach,cone)==expected);
            ++swings;
        }
    }
    for(auto kind:{EKind::Jack,EKind::Reel,EKind::Bell})for(int cm=0;cm<=790;++cm){
        assert(LaunchSpeed(kind,false)==Pace(kind));
        const float base=ThrowDistance(kind,float(cm)),extra=Toss(kind,float(cm),true);
        assert(Toss(kind,float(cm),false)==base&&extra>=base);
        if(kind==EKind::Bell){
            assert(TollRadius(true)==735.&&TollRadius(false)==655.);
            assert((!extra||extra+101<=cm)&&extra<=346);
        }else assert(LaunchSpeed(kind,true)>Pace(kind)&&extra>base);
        ++heavy;
    }
    std::printf("Hammerworks PASS swings=%d launch=%d\n",swings,heavy);
    float speed=Pace(EKind::Reel);
    for(int bounce=0;bounce<MaxBounces;++bounce){
        assert(Reflect(-1,bounce)&&!Reflect(-.01,bounce)&&!Reflect(.5,bounce));
        assert(Attenuate(speed)<speed);speed=Attenuate(speed);
        assert(Contact(EKind::Reel,bounce+1)>Contact(EKind::Reel,bounce));
    }
    assert(!Reflect(-1,MaxBounces)&&WallPower(-3333)==0&&WallPower(1.e7f)<=142.f);
    assert(Loss(-1)==Loss(1)&&Loss(100000000)==Loss(10000));
    std::printf("Pressureworks PASS choices=%d sites=%d impulses=%d routeFlags=%d\n",draws,layouts,contacts,cases);
}
