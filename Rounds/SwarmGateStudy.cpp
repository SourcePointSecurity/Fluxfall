// Run with a C++20 compiler, /UNDEBUG and Source/Flux on the include path.
// Exercise both the first district cadence and endgame cap pressure.
#include "SwarmFlow.h"
#include "SiegeSimulation.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <cmath>
#include <initializer_list>

static int Count=0,Warnings=0,Refused=0,Accepted=0,Groups=0,Cancelled=0;
static float Longest=0.f,Shortest=10000.f;
static void District(int D,int Rate,unsigned Seed,bool Warden)
{
    using namespace SwarmFlow;
    const float Step=1.f/Rate;
    const int Reserve=Endless::Escort(D,Warden);
    const int Block=Rank(D);
    assert(FluxSiege::ExerciseSwarm(D,Warden));
    assert(FluxSiege::ExerciseDistrict(D,Warden));
    int Left=9*Block;
    float Seconds=0.f;
    for(int Side=0;Side<3;++Side)
    {
        const int Kind=Endless::Front(Seed,D,Side);
        const int Cap=Endless::Cap(D,Side,false);
        int Done=0;
        const int Expect=3*Block-(Side==2?Reserve:0);
        int Loops=0;
        while(Done<Expect)
        {
            assert(++Loops<500);
            const auto Next=Endless::Shuffle(Seed^unsigned(Loops+1217*Side));
            const int Alive=Seed%3==0?0:int(Next%unsigned(Cap));
            const int Want=Request(Seed,Kind,D,Side,Done,Left,Cap,Alive,Reserve);
            assert(!Request(Seed,Kind,D,Side,Done,Left,Cap,Cap,Reserve));
            assert(!Request(Seed,Kind,D,Side,Done,Left,Cap,Cap+10,Reserve));
            assert(Want>=1&&Want<=Width&&Want<=Expect-Done&&Want<=Cap-Alive);
            assert((Done+Want-1)/Block==Done/Block);
            assert(Want<=Left-(Side==2?Reserve:0));
            ++Groups;
            FWave Clock;
            Clock.Begin(Want);
            assert(!Clock.Tick(0)&&!Clock.Tick(-Step));
            float Prev=0.f;
            int Wait=0;
            const int Start=Done;
            while(Clock.Pending())
            {
                assert(++Wait<Rate*4);
                if(!Clock.Tick(Step))continue;
                assert(Clock.Age>=Warning);
                ++Warnings;
                bool Valid=!(Seed%3&&((Next+Clock.Next)%7u==2));
                if(Valid)
                {
                    assert(Prev==0||Clock.Age-Prev>=Spacing(Kind)-1.e-5f);
                    Prev=Clock.Age;
                    ++Accepted;
                    ++Done;
                    --Left;
                }
                else ++Refused;
                Clock.Advance(Valid,Kind);
                assert(Clock.Left()==Want-Clock.Next);
            }
            assert(!Clock.Tick(1.f));
            Clock.Advance(true,Kind);
            assert(Clock.Next==Want&&Clock.Accepted==Done-Start);
            const float Till=Interval(D,Kind,Clock.Accepted,Done%Block==0);
            assert(Till>.42f&&Till<=6.);
            if(!Clock.Accepted)++Cancelled;
            Seconds+=Clock.Age+std::max(0.f,Till-Warning);
        }
        assert(Done==Expect);
        assert(!BeforeBreak(D,Side,Done,Left,Reserve));
    }
    assert(Left==Reserve);
    if(Seed%3==0)
    {
        Longest=std::max(Longest,Seconds);
        Shortest=std::min(Shortest,Seconds);
    }
    ++Count;
}
int main()
{
    using SwarmFlow::LineStrength;
    static_assert(LineStrength(0,1,1)==LineStrength(0,1,12));
    static_assert(LineStrength(2,1,23)==LineStrength(2,1,100000000));
    static_assert(LineStrength(0,1,1)>1.1f&&LineStrength(2,1,100000000)<1.48f);
    static_assert(LineStrength(2,2,100)==LineStrength(2,2,1));
    static_assert(FluxSiege::Front(1)*3==270&&FluxSiege::Front(304)*3==306);
    for(int D=1;D<=138;++D)
    for(int Rate:{20,24,30,45,60,90,120,144,240})
    for(unsigned Seed:{0u,1u,4u,758u,37281u,452164u,2189302210u,4294967295u})
    for(bool Warden:{false,true})District(D,Rate,Seed,Warden);
    for(int D:{100000,10000000,2147483647})District(D,30,757u,false);
    std::printf("Swarm gate study PASS districts=%d groups=%d warnings=%d admitted=%d refused=%d entirely blocked=%d pace=%.1f..%.1f s before boss\n",
        Count,Groups,Warnings,Accepted,Refused,Cancelled,Shortest,Longest);
    return Warnings==Accepted+Refused&&Refused>100&&Cancelled>50&&Shortest>=260.&&Longest<440.?0:1;
}
