#include "OutlandsPicket.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
#include <cstdio>

int main()
{
    using namespace Outland;
    using namespace Picket;
    unsigned CrewsSeen=0,Types=0,Orders=0,Timed=0,Returns=0,Gains=0;
    for(int Site=0;Site<Sites;++Site)
    for(int Epoch:{0,1,10,9999})
    for(int Rate:{20,24,30,60,90,120,144,240})
    {
        const int D=Risk(Site);
        assert(Ranks(D)+Relief(D)<=Capacity(D)&&Ranks(D)>=4&&Ranks(D)<=6);
        assert(Return(D,true)>Return(D,false)&&Return(D,true)<=.14f);
        const float Dt=1.f/Rate;
        FCall P;
        assert(!P.Ring(3,-1,Epoch)&&!P.Ring(3,Sites,Epoch)&&P.Available());
        unsigned StyleMask=0;
        for(int I=0;I<Crews;++I)
        {
            assert(P.Ring(17,Site,Epoch)&&P.Live()&&!P.Ring(9,Site,Epoch)&&!P.Available());
            assert(P.Crew>=0&&P.Crew<Crews);
            StyleMask|=1u<<P.Crew;
            assert(Seat(P.Crew,0)==1||Seat(P.Crew,0)==7);
            for(int J=0;J<9;++J)
            {
                const int Type=Seat(P.Crew,J);
                assert((Type>=0&&Type<=4)||(Type>=7&&Type<=10)||(Type>=15&&Type<=20));
                Types|=1u<<Type;
            }
            ++Orders;
            for(int J=0;J<5;++J)
            {
                auto Q=P;
                if(J>0)Q.Block();
                const auto Expected=J==0?EAnswer::Kill:J<3?EAnswer::Turn:EAnswer::Disband;
                assert(Q.Step(Dt,J<3,J==1||J==4)==Expected);
                assert(!Q.Live()&&!Q.Blocked);
                for(int K=0;K<Rate;++K)
                {
                    Q.Block();assert(Q.Step(Dt,true,true)==EAnswer::Quiet&&!Q.Blocked&&!Q.Available());
                }
                assert(!Q.Ring(14,Site,Epoch));
                ++Returns;
            }
            double Elapsed=0;
            while(P.Live())
            {
                auto Before=P.Fraction();
                assert(Before>0&&Before<=1);
                assert(P.Step(0,false,false)==EAnswer::Quiet&&P.Fraction()==Before);
                auto Parry=P;
                Parry.Block();
                assert(Parry.Step(Dt,true,true)==EAnswer::Turn);
                const auto R=P.Step(Dt,true,true);
                Elapsed+=Dt;
                assert(P.Fraction()<Before&&Elapsed<8);
                assert(R==(P.Live()?EAnswer::Quiet:EAnswer::Reinforce));
                ++Timed;
            }
            assert(std::abs(Elapsed-P.Limit)<=Dt+.0003f);
            for(int J=0;J<Rate*19;++J)assert(P.Step(Dt,false,false)==EAnswer::Quiet);
            assert(P.Available());
            ++Gains;
        }
        assert(StyleMask==(1u<<Crews)-1);
        CrewsSeen|=StyleMask;
    }
    assert(Types==0x1F879F&&CrewsSeen==63);
    std::printf("PicketStudy PASS orders=%u counterframes=%u returns=%u renewed=%u sites=%d rates=8\n",Orders,Timed,Returns,Gains,Sites);
}
