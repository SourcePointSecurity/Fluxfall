#include "SummitDuel.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <limits>
using namespace SummitDuel;
static void verify(bool ok,int at){if(!ok){printf("Failure at %d\n",at);std::exit(1);}}
#define REQUIRE(x) verify((x),__LINE__)
int main()
{
    long long frames=0,attempts=0,breaks=0,casts=0,patterns=0,probes=0;
    for(int seed=-500;seed<=500;++seed)
    {
        int last=0,seen=0;
        for(int k=0;k<400;k++)
        {
            int first=Roster(seed,k);
            REQUIRE(Boss(first)&&first!=last);
            last=first;seen|=1<<(first-First);
            if(k%3==2){REQUIRE(seen==7);seen=0;}
            const int slot=16+16*k+(Late(seed,k)?11:8);
            REQUIRE(Chapter(slot)==k);
            ++patterns;
        }
    }
    for(int hz:{20,24,30,40,48,50,59,60,72,90,120,144,165,200,240,300,360})
    for(int z=0;z<3;++z)for(int tier=0;tier<3;++tier)for(int phase=0;phase<3;++phase)
    for(int mode=0;mode<8;++mode)
    {
        FClock s;
        s.Start(z,tier);s.Stage=phase;
        REQUIRE(!s.Step(-1,true)&&!s.Step(std::numeric_limits<float>::quiet_NaN(),true));
        int raises=0,major=0,opens=0;
        int lastStop=0;float warning=0;
        int prev=0;
        const float dt=1.f/hz;
        for(int frame=1;frame<hz*245;++frame)
        {
            const float elapsed=dt*frame;
            const bool clear=elapsed>4.f;
            const EPlay before=s.Play;
            const int event=s.Step(dt,clear);
            ++frames;
            REQUIRE(s.Left>0&&s.Left<=s.Length&&s.U()>=0&&s.U()<=1);
            REQUIRE(!(s.Lit()&s.Broken));
            REQUIRE(!s.Cut(0)&&!s.Cut(-1)&&!s.Cut(3)&&!s.Cut(31));
            if(!clear)REQUIRE(!s.Lit()&&!s.Live()&&!s.Strikes);
            if(event==Raise)
            {
                ++raises;++attempts;
                REQUIRE(before==EPlay::Roam&&s.Lit()&&s.Length>1.05f);
                warning=0;prev=s.Move;
                REQUIRE((raises%4==0)==(s.Move==4));
                if(s.Move==4)++major;
            }
            if(event==Release)
            {
                REQUIRE(before==EPlay::Tell&&prev==s.Move&&s.Live()&&!s.Lit());
                REQUIRE(warning>=TellTime(z,prev,phase,tier)-.051f);
                ++casts;
            }
            if(event==Reveal)
            {
                REQUIRE(prev==4&&!s.CutOpen&&s.Open()>1);
                ++opens;
            }
            if(s.Lit())
            {
                warning+=dt;
                for(int bit:{1,2})
                {
                    if(!(mode&bit))continue;
                    if(s.U()<(mode>=4?.83f:.18f))continue;
                    const bool expected=(s.Lit()&bit)!=0;
                    REQUIRE(s.Cut(bit)==expected);
                    REQUIRE(!s.Cut(bit));
                    if(expected)++breaks;
                }
                if(s.Stops>lastStop){REQUIRE(s.CutOpen&&s.Open()>2);++lastStop;++opens;}
            }
            REQUIRE(s.Strikes+s.Stops<=raises);
            if(raises==24&&event==Recover)break;
        }
        REQUIRE(raises==24&&major==6&&opens>=6&&s.Strikes+s.Stops==24&&lastStop==s.Stops);
        if((mode&3)==3)REQUIRE(s.Stops==24&&s.Strikes==0);
        if((mode&3)==0)REQUIRE(!s.Stops&&s.Strikes==24);
    }
    for(float max:{1.f,87.2f,1403.8f,1900474.5f,1.6e8f})
    {
        FClock boss;boss.Start(1,0);
        float hp=max;
        for(int stage=1;stage<=2;++stage)
        {
            hp-=Damage(hp,max,max*3);
            REQUIRE(hp>0&&boss.Change(hp,max)&&!boss.Change(hp,max)&&boss.Stage==stage);
            REQUIRE(!boss.Lit()&&!boss.Open()&&boss.Play==EPlay::Shift);
        }
        hp-=Damage(hp,max,max*3);
        REQUIRE(!hp&&!boss.Change(hp,max));
    }
    for(int zone=0;zone<3;++zone)for(int hz:{20,30,40,60,144,240})
    for(int side=1;side<=2;++side)for(int damage=0;damage<4;++damage)
    for(int quadrant=0;quadrant<36;++quadrant)
    {
        const float T=quadrant*3.14159265f/18.f;
        const float X=2000.f*std::cos(T),Y=2000.f*std::sin(T);
        bool hit=false;
        const int live=3&~damage;
        for(int i=1;i<=hz*3;++i)
        {
            const float a=float(i-1)/(hz*3),b=float(i)/(hz*3);
            ++probes;
            if(zone==0){
                hit|=Salt(X,Y,0,a,b,damage,4);
                REQUIRE(!Salt(X,Y,90,a,b,damage,4));
            }else if(zone==1){
                hit|=HammerHit(SlamX(0),20,0,0,live);
                REQUIRE(!HammerHit(SlamX(1),0,130,1,live));
            }else{
                hit|=Shuttle(X,Y,0,a,b,side,live);
                REQUIRE(!Shuttle(X,Y,300,a,b,side,live));
            }
        }
        if(zone==0)REQUIRE(hit==(damage!=3&&std::abs(Delta(Angle(X,Y),Gate(damage,4)))>Gap(damage)));
        if(zone==1)REQUIRE(hit==bool(live&1));
        if(zone==2){
            if(!(live&side)||X<=0)REQUIRE(!hit);
            if((live&side)&&quadrant==0)REQUIRE(hit);
        }
    }
    printf("Summit native PASS frames %lld  tells %lld  casts %lld  cuts %lld  roster %lld  contacts %lld\n",frames,attempts,casts,breaks,patterns,probes);
}
