// Build from a VS x64 prompt: cl /std:c++20 /EHsc /O2 /Fo:Saved/ /Fe:Saved/CausewayProbe.exe Rounds/CausewayProbe.cpp
#include "../Source/Flux/CausewayPlots.h"
#include "../Source/Flux/CrossrailPlots.h"
#include <cassert>
#include <cstdio>
#include <climits>
#include <initializer_list>

int main()
{
    int Total=0;
    int Picks[Causeway::Total]={},Choices[Crossrail::Total]={};
    for(unsigned Seed=0;Seed<4096;++Seed)
    {
        const uint32_t Campaign=Seed*0x1b7b17u;
        for(int Pass=0;Pass<4;++Pass)
        {
            bool Seen[Causeway::Count]={};
            int Prior=Pass*Causeway::First;
            int Biomes=0,Count=0,Inner=0,Cross=0,Region=0;
            for(int I=0;I<Causeway::Count;++I)
            {
                const int Wave=Pass*Causeway::Count+I+1;
                const auto Plan=Causeway::Card(Campaign+uint32_t(Wave)*7919u,Wave);
                assert(Plan>=0&&Plan<Causeway::Count&&!Seen[Plan]);
                Seen[Plan]=true;
                if(Wave==1){assert(Plan>=Causeway::First);++Picks[Plan-Causeway::First];}
                if(Wave==2){assert(Plan>=Crossrail::First);++Choices[Plan-Crossrail::First];}
                if(Wave==3)assert(Plan<Causeway::First);
                if(Plan<Crossrail::First)
                {
                    ++Inner;
                    const int W=Pass*Causeway::Interval+Inner;
                    assert(Plan==Causeway::Inner(Campaign+uint32_t(W)*7919u,W));
                }
                if(Plan<Causeway::First)
                {
                    ++Prior;
                    assert(Plan==Zephyr::Card(Campaign+uint32_t(Prior)*7919u,Prior));
                }
                else if(Plan<Crossrail::First)
                {
                    const auto Id=Plan-Causeway::First;
                    assert(Causeway::ValidPlan(Id));
                    Biomes|=1<<(Id/6);++Count;
                }
                else
                {
                    const int Id=Plan-Crossrail::First;
                    assert(Crossrail::ValidPlan(Id));
                    ++Cross;Region|=1<<(Id/4);
                }
                if(Plan<Crossrail::First&&Inner%10==0){assert(Count==1);Count=0;}
                if(Plan<Crossrail::First&&Inner%30==0){assert(Biomes==7);Biomes=0;}
                if(I%16==15){assert(Cross==1);Cross=0;}
                if(I%48==47){assert(Region==7);Region=0;}
                ++Total;
            }
        }
    }
    for(int N:Picks)assert(N>150&&N<300);
    for(int N:Choices)assert(N>250&&N<425);
    int Fields=0,Blocks=0;
    for(int Hz:{20,25,30,50,59,60,90,120,144,165,240,360})
    {
        using namespace Crossrail;
        FRun F;
        assert(!Over(Radius*Radius+1.,55.)&&!Over(0.,293.)&&!Over(-1.,77.)&&Over(Radius*Radius,292.));
        for(int Wave=1;Wave<=150;++Wave)
        {
            const double Start=Wave*27.+1./Hz;
            const int Foot=(Wave%2)?Brake:Screen;
            assert(F.Advance(Wave,Start,Waiting)==Still);
            assert(F.Ready()&&F.Advance(Wave,Start,Foot)==Foot&&F.Live(Foot,Start));
            assert(F.Advance(Wave,Start,3-Foot)==Still&&F.Mode==Foot);
            assert(!F.Block(true,0.,0.,90.,Start)&&!F.Block(false,East+1.,0.,90.,Start));
            assert(F.Pace(true,0.,0.,0.,Start)==1.f&&F.Pace(false,West-1.,0.,0.,Start)==1.f);
            if(Foot==Brake)
            {
                for(int I=0;I<Hz*24;++I)
                {
                    const double Time=Start+I/double(Hz);
                    assert(F.Pace(false,0.,0.,0.,Time)==Drag);
                    assert(!F.Block(false,0.,0.,90.,Time));
                    assert(F.Advance(Wave,Time,Foot)==Still);
                }
                assert(F.Advance(Wave,Start+24.,Foot)==Spent);
            }
            else
            {
                for(int I=0;I<8;++I){assert(F.Block(false,0.,0.,90.,Start));++Blocks;}
                assert(!F.Block(false,0.,0.,90.,Start)&&F.Charges==0);
                assert(F.Advance(Wave,Start+24.,Foot)==Still);
            }
            assert(!F.Ready()&&F.Advance(Wave,Start+25.,Foot)==Still);
            assert(F.Advance(Wave+1,Start+26.,Foot)==Refilled);
            assert(F.Advance(Wave+1,Start+26.1,Foot)==Still&&F.Ready());
            ++Fields;
        }
    }
    std::printf("PASS %d rail choices, %d blocks over 12 rates, no camping or boss interception.\n",Fields,Blocks);
    for(int I=0;I<4096;++I)
    {
        const int Wave=INT_MAX-I;
        const int Id=Causeway::Card(0x37f50172u+uint32_t(Wave)*7919u,Wave);
        assert(Id>=0&&Id<Causeway::Count);
    }
    for(int Next:{1,2})
    {
        Causeway::FRun State;
        for(int N=1;N<=250;++N)
        {
            assert(State.Live(0)&&!State.Live(Next));
            assert(!State.Enter(3,0.,93.,0));
            assert(!State.Enter(0,Causeway::Radius*Causeway::Radius+1.,93.,0));
            assert(!State.Enter(0,0.,291.,0));
            assert(!State.Enter(0,0.,-31.,0));
            assert(!State.Enter(Next,0.,93.,0));
            assert(State.Enter(0,0.,93.,0));
            assert(!State.Enter(0,0.,93.,0));
            assert(State.Enter(Next,0.,93.,0));
            assert(State.Enter(3-Next,0.,93.,N*57));
            assert(State.Paid()==3&&State.Need(N*57)==30);
            assert(!State.Rearm(N*57+29));
            assert(State.Rearm(N*57+30));
        }
    }
    std::printf("PASS %d draws across 4096 campaigns, all opening plans, 4096 near-limit sectors, 500 journeys through the bell circuit.\n",Total);
}
