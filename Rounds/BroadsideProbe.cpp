#include "../Source/Flux/BroadsideRules.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

namespace
{
float Fight(float Base,float Rated,float Output,int Fps,bool Strafe,float FireRate)
{
    Broadside::FDrive D;
    D.Begin(115,26);
    const float Hull=Broadside::Hull(Base,Rated);
    float HP=Hull;
    const float Dt=1.f/Fps;
    int Shot=0;
    const int Gap=std::max(1,int(std::round(Fps/FireRate)));
    for(int I=0;I<=150*Fps;++I){
        if(I%Gap==0){
            ++Shot;
            HP-=D.Power(Output*Rated*Gap*Dt,Hull,true);
        }
        if(HP<=0.f){
            assert(Shot>0&&D.Opened<=3&&D.Contact>0.f);
            return I*Dt;
        }
        const float Offset=Strafe?D.Side()*350.f*Dt:0.f;
        D.Advance(Dt,HP/Hull,true,Offset);
    }
    return 151.f;
}
}

int main()
{
    using namespace Broadside;
    int Gates=0,Directions=0,Runs=0;
    for(int Mode=-3;Mode<=5;++Mode)
    for(int Sector=-1;Sector<=400;++Sector)
    for(int Siege=0;Siege<2;++Siege)
    for(int Keep=0;Keep<2;++Keep){
        const bool Real=Eligible(Sector,Mode,Siege!=0,Keep!=0);
        assert(Real==(Sector==1&&(Mode==0||Mode==1||Mode==2)&&Siege&&!Keep));
        ++Gates;
    }
    assert(Hull(18000,10)==18000&&Hull(5000,std::numeric_limits<float>::quiet_NaN())==5000);
    assert(Band(.95f)==0&&Band(.48f)==1&&Band(.25f)==2);
    for(int Family:{5,6,11,12,13,14,21,22,23,24,25,26,30,31,32}){
        int Right=0;
        for(unsigned Seed=0;Seed<4096;++Seed){
            const int Sign=StartingHand(Seed,Family);
            assert(Sign==1||Sign==-1);
            assert(Sign==StartingHand(Seed,Family));
            Right+=(Sign==1);
            ++Directions;
        }
        assert(Right>1700&&Right<2396);
    }
    for(int Hz:{20,30,45,60,90,120,165,240,360}){
        const float Dt=1.f/Hz;
        FDrive D;
        assert(D.Power(8,15000.f,true)==8&&!D.Advance(Dt,.9f,true,10.f));
        D.Begin(1,23);
        for(int I=0;I<3*Hz;++I){
            assert(!D.Advance(Dt,.99f,true,D.Side()*3.f));
        }
        assert(D.Contact==0.f&&D.Shift==0.f);
        D.Power(1.f,15000.f,true);
        assert(!D.Advance(0,.91f,true,20.f));
        assert(!D.Advance(Dt,.91f,true,D.Side()*980.f)); // teleport
        assert(!D.Advance(Dt,.91f,false,D.Side()*6.f)); // cover
        assert(!D.Advance(Dt,.91f,true,-D.Side()*6.f));
        assert(!D.Advance(Dt,.91f,true,0.f)); // wall
        assert(D.Shift==0.f);
        for(int K=0;K<3;++K){
            const float Fraction=.9f-.36f*K;
            D.Advance(Dt,Fraction,true,0.f);
            assert(D.Side()==(K==1?-D.First:D.First));
            D.Power(1.f,15000.f,true);
            for(int I=0;I<2*Hz&&D.Open<=0;++I)D.Advance(Dt,Fraction,true,D.Side()*305.f*Dt);
            assert(D.Open>0&&D.Opened==K+1&&D.Spent()&&D.Power(100.f,15000.f,false)==140.f);
            for(int I=0;I<6*Hz;++I)assert(!D.Advance(Dt,Fraction,true,D.Side()*460.f*Dt));
            assert(D.Open==0&&D.Power(100.f,15000.f,false)==100.f);
        }
        assert(D.Mask==7);
        D.Begin(9,26);
        assert(D.Contact==0.f&&D.Opened==0&&D.Mask==0&&!D.Open&&!D.Spent());
        for(int I=0;I<130*Hz;++I){
            assert(D.Power(1.f,10000.f,false)==1.f);
            assert(D.Power(0.f,10000.f,true)==0.f);
            assert(!D.Advance(Dt,.9f,true,D.Side()*500.f*Dt));
        }
        assert(!D.Hot()&&!D.Opened&&D.Contact==0.f&&D.Shift==0.f);
        for(int I=0;I<36*Hz;++I){
            assert(D.Power(1.f,10000.f,true)>=1.f);
            D.Advance(Dt,.9f,true,0.f);
        }
        assert(D.Hot());
        for(int I=0;I<90*Hz;++I){
            assert(D.Power(1.f,10000.f,false)==1.f);
            D.Advance(Dt,.9f,true,0.f);
        }
        assert(D.Contact<38.f&&D.Stored<=AfterHit&&D.Stored>1.8f);
        const float Vent=D.Power(100.f,10000.f,true);
        assert(Vent>325.f&&Vent<=337.51f&&D.Stored==0.f);
        for(int J=0;J<16;++J)assert(D.Power(100.f,10000.f,true)==100.f);
        D.Begin(505,26);
        assert(!D.Hot()&&!D.Stored&&!D.Recent&&!D.Open);
    }
    float Slow=0.f,Fast=900.f;
    // 30% of nominal sustained magazine DPS, with no abilities, pets,
    // critical hits or strafe help. This is a damage model, not player AI.
    for(float HullBase:{5200.f,6881.8f,10478.4f,12200.f})
    for(float Rated:{105.f,174.f,280.f,350.f,450.f,610.f,870.f,1200.f,2850.f})
    for(float Fire:{.65f,1.3f,4.f,12.f,25.f})
    for(int Fps:{20,30,60,120,240}){
        const float Slowest=Fight(HullBase,Rated,.30f,Fps,false,Fire);
        const float WithMovement=Fight(HullBase,Rated,.30f,Fps,true,Fire);
        if(Slowest>=120.f||WithMovement>Slowest+.1f)
            std::fprintf(stderr,"Base %.2f Rated %.2f Fire %.2f Hz %d stationary %.2fs moving %.2fs\n",
                HullBase,Rated,Fire,Fps,Slowest,WithMovement);
        assert(Slowest<120.f&&WithMovement<=Slowest+.1f);
        const float Baseline=Fight(HullBase,Rated,1.f,Fps,false,Fire);
        assert(Baseline<=Slowest);
        Slow=std::max(Slow,Slowest);
        Fast=std::min(Fast,Baseline);
        Runs+=3;
    }
    std::printf("Broadside PASS gates=%d directions=%d fights=%d min_nominal=%.2fs max_at_30pct=%.2fs\n",
        Gates,Directions,Runs,Fast,Slow);
}
