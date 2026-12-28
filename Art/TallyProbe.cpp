// Native spring/recoil, rank and motion samples. No game objects or profiles.
#include "TallyKinematics.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
using namespace WeatherTally;
static void VerifySeats()
{
    int Seats=0;
    for(int I=0;I<58;++I)
    {
        for(int J=0;J<4;++J)
        {
            const auto* Root=Foot(I,(J&1)!=0,(J&2)!=0);
            assert(Root&&Root->X>-5&&Root->X<24&&Root->Y<=-1.4);
            assert(Root->Travel>1.5&&Root->Travel<=10&&Root->Z>1.5&&Root->Z<9);
            assert(Root->Y-Root->Travel<=-6.49&&Root->Y-Root->Travel>=-13.);
            ++Seats;
        }
    }
    assert(!Foot(-1,false,true)&&!Foot(58,true,false));
    for(int K=-1;K<=3;K++)for(int R=-1;R<=5;R++)
        assert(Bands(K,R)==((K==1||K==2)&&R>=1&&R<=3?R:0));
    std::printf("Support and brand/rank guards passed for %d mounts.\n",Seats);
}
static void Respond()
{
    int Samples=0,High=0,Low=0;
    for(int K=1;K<=2;++K)
    for(int R=1;R<=3;++R)
    for(int M=0;M<4;++M)
    for(int Hz:{24,30,45,60,90,120,144,240})
    {
        HuntBrand::FMeter Meter;
        Meter.Fit(K,R);
        FPendulum Pendulum;
        FSample Input;
        Input.Dim=(M&1)!=0;
        Input.Move=(M&2)==0;
        const double Dt=1./Hz;
        for(int T=0;T<10*Hz;++T)
        {
            const double Time=T*Dt;
            Input.Clock=Time;
            Input.Gravity=120*std::sin(Time*2.4);
            Input.Kick=std::fmod(Time,1.)<.08?1.3:0.;
            Input.Heading=std::remainder(179.+Time*(K==1?-400.:400.),360.);
            Input.Sight=.5+.5*std::sin(Time*6.);
            Meter.Charge=(T/5)%4;
            Input.Flash=std::fmod(Time,.42);
            auto Q=Pendulum.Tick(Meter,Input,T==5?1.1:Dt);
            assert(Q.Swing>=SwingMin&&Q.Swing<=SwingMax);
            assert(Q.Open>=-21.001&&Q.Open<=16.001);
            assert(Q.Face>=0&&Q.Face<=16.001);
            assert(Q.Glow>0&&Q.Glow<4.2);
            if(Input.Dim)assert(Q.Glow<1.5);
            if(!Input.Move)assert(Q.Swing==0);
            if(Q.Swing==SwingMax)++High;
            if(Q.Swing==SwingMin)++Low;
            ++Samples;
        }
        Input={};
        for(int I=0;I<2*Hz;++I)Pendulum.Tick(Meter,Input,Dt);
        assert(std::abs(Pendulum.Rotation)<.00012);
        FPendulum Constant;
        Constant.Rotation=3.;
        Constant.Speed=45.;
        for(int I=0;I<Hz;++I)Constant.Advance(Dt,6.);
        FPendulum Single;
        Single.Rotation=3.;
        Single.Speed=45.;
        Single.Advance(1.,6.);
        assert(std::abs(Single.Rotation-Constant.Rotation)<1.e-10);
        assert(std::abs(Single.Speed-Constant.Speed)<1.e-9);
    }
    assert(High&&Low);
    std::printf("PASS %d steps at 24..240 Hz, including pauses, eye wrapping, ADS and maximum kick. High stop %d, low %d.\n",Samples,High,Low);
}
int main()
{
    VerifySeats();Respond();
    FILE* File=nullptr;
    if(fopen_s(&File,"TallyMotion.csv","w")||!File)return 1;
    int N=0;
    for(int K=1;K<=2;++K)
    {
        HuntBrand::FMeter Meter;
        Meter.Fit(K,3);
        FPendulum Spring;
        double Flash=0;
        int Pulses=0;
        for(int I=0;I<=300;++I)
        {
            FSample In;
            In.Clock=I/60.;
            const float Clock=static_cast<float>(In.Clock);
            In.Gravity=12*std::sin(8*In.Clock);
            In.Heading=-47*std::cos(4*In.Clock);
            Meter.Step(Clock);
            if(I>=36&&I<=108&&I%24==12)
            {
                In.Kick=1.;
                if(Meter.Hit(Clock,K==1,I>36,false))
                {
                    Flash=.42;++Pulses;
                }
            }
            In.Flash=Flash;
            Flash=std::max(0.,Flash-1./60.);
            const auto Q=Spring.Tick(Meter,In,1./60.);
            if(I==(K==1?117:93))assert(Q.Open<0.);
            if(I==181)assert(K==1?Q.Open<-19:Q.Open>15);
            if(I==296)assert(K==1?Q.Open>2.98:Q.Open>15);
            std::fprintf(File,"%d,%d,%.9f,%.9f,%.9f,%.9f\n",K,I,Q.Swing,Spring.Unfurl,Q.Open,Q.Glow);
            ++N;
        }
        assert(Pulses==1);
    }
    std::fclose(File);
    std::printf("%d frame samples driven by actual BrandRules meter.\n",N);
}
