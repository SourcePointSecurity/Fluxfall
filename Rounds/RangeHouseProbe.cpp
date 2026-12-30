// Run in a VS x64 prompt: cl /std:c++20 /EHsc /O2 /Fo:Saved/ /Fe:Saved/RangeHouseProbe.exe Rounds/RangeHouseProbe.cpp
#include "../Source/Flux/RangeHouseRules.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main()
{
    using namespace RangeHouse;
    int Checks=0;
    for(int Lane=Reflex;Lane<Lanes;++Lane)
    {
        assert(Total(Lane)>0&&Total(Lane)<=40&&Count(Lane)>=1&&Count(Lane)<=MaxBots);
        for(int N=0;N<Total(Lane);++N)
        {
            const auto W=Window(Lane,N);
            assert(W.Open>=0&&W.Shut>W.Open&&W.Shut<=Duration);
            if(N>0)assert(Window(Lane,N-1).Shut<=W.Shut);
            assert(Exposed(Lane,W.Target,W.Open)==N);
            assert(Exposed(Lane,W.Target,W.Shut)!=N);
            assert(Exposed(Lane,W.Target,W.Open-1.e-6)!=N);
            assert(Exposed(Lane,W.Target,W.Shut-1.e-6)==N);
        }
        assert(!Window(Lane,-1).Live(0.)&&!Window(Lane,Total(Lane)).Live(0.));
        for(int Hz:{20,24,30,47,60,72,90,120,144,165,240,360})
        for(int Distance:{6,14,28})
        {
            FTrack Perfect,Blank,Alternating;
            for(int Tick=0;Tick<Hz*Duration;++Tick)
            {
                const double T=double(Tick)/Hz;
                assert(Perfect.Settle(Lane,T)==-1);
                Blank.Settle(Lane,T);
                Alternating.Settle(Lane,T);
                for(int B=0;B<Count(Lane);++B)
                {
                    const int N=Exposed(Lane,B,T);
                    if(N<0)
                    {
                        assert(Perfect.Score(Lane,B,T,true)<0);
                        continue;
                    }
                    auto P=Location(Lane,B,T,Distance);
                    auto Q=Location(Lane,B,T,Distance);
                    assert(P.X==Q.X&&P.Y==Q.Y);
                    assert(P.X>=200.&&P.X<=3450.&&std::abs(P.Y)<=450.);
                    if(Lane==Close)assert(std::hypot(P.X,P.Y)<=235.);
                    if(Lane==Headshot)assert(Perfect.Score(Lane,B,T,false)<0);
                    const bool Won=Perfect.Won(N);
                    assert(Perfect.Score(Lane,B,T,true)==(Won?-1:N));
                    for(int J=0;J<8;++J)assert(Perfect.Score(Lane,B,T,true)<0);
                    if(N%2==0)Alternating.Score(Lane,B,T,true);
                    ++Checks;
                }
            }
            Perfect.Settle(Lane,Duration);Blank.Settle(Lane,Duration);Alternating.Settle(Lane,Duration);
            assert(Perfect.Perfect(Lane)&&Perfect.Best==Total(Lane)&&Perfect.Missed==0&&Perfect.MeanMs()<=51);
            assert(Blank.Missed==Total(Lane)&&Blank.Points==0);
            assert(Alternating.Points+Alternating.Missed==Total(Lane)&&Alternating.Points==Total(Lane)/2);
            assert(Blank.Settle(Lane,Duration)==-1);
        }
    }
    std::printf("RangeHouse PASS 5 drills, 12 refresh rates, 3 distances, %d exposed samples.\n",Checks);
}
