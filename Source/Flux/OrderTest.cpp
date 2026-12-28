#include "FieldOrdersRules.h"
#include "Tactics.h"
#include <cmath>

namespace FieldOrders
{
    // These policies run under UE automation and in the portable test binary.
    int Check()
    {
        for(int I=0;I<32;++I){
            if((Gun(I)||Front(I))&&(FluxTactics::Profiles[I].Role==FluxTactics::ERole::Warden||
               I==10||I==3||I==8||I==17||I==20||I>=27))return 1;
            if(Officer(I)&&!(Gun(I)||Front(I)))return 2;
        }
        if(Allowed(4,false,false,false,false,false)||Allowed(11,true,false,false,false,false)||
           Allowed(9,false,true,false,false,false)||Allowed(8,false,false,false,true,false)||
           Allowed(7,false,false,false,false,true)||!Allowed(5,false,true,true,false,false))return 3;
        const FPressure Calm;
        FPressure Alarm;
        Alarm.Health=.59f;if(Alarm.Ready(5)||!Alarm.Ready(15))return 4;
        Alarm.Health=.3f;if(Alarm.Ready(30)||!Alarm.Retreat())return 5;
        Alarm.Health=1;Alarm.SinceHit=1;if(Alarm.Ready(12))return 6;
        Alarm.SinceHit=2;Alarm.Threat=true;if(Alarm.Ready(8))return 7;
        Alarm.Threat=false;Alarm.Busy=2;if(Alarm.Ready(5)||!Alarm.Ready(12))return 8;
        Alarm.Busy=0;Alarm.Nearby=2;if(Alarm.Ready(29))return 9;
        Alarm.Nearby=0;Alarm.Trapped=true;if(!Alarm.Retreat()||Alarm.Ready(11))return 10;
        if(Bonus(0,100)!=18||Bonus(99,100)!=1||Bonus(108,100)!=0)return 11;
        FCandidate Pair[]={{1,950,1,1,true,true},{9,885,.9f,.91f,true,true},{1,1300,.78f,.9f,true,true}};
        auto Near=[](int,int){return 598.f;};
        if(Draft(Pair,3,0,5,Near).Count!=2||Draft(Pair,3,1,14,Near).Count!=3||
            Draft(Pair,3,1,14,Near).Play!=EPlay::Relay||Draft(Pair,3,0,14,Near).Play!=EPlay::Crossfire)return 12;
        if(Draft(Pair,3,0,14,[](int,int){return 1862.f;}).Count!=0)return 13;
        Pair[0].Seen=Pair[1].Seen=Pair[2].Seen=false;
        if(Draft(Pair,3,0,14,Near).Count)return 14;
        Pair[0].Seen=true;Pair[0].Forward=.39f;
        if(Draft(Pair,3,0,14,Near).Count)return 15;
        Pair[0].Forward=.95f;Pair[1].Type=0;Pair[2].Type=10;
        const auto Line=Draft(Pair,3,0,15,Near);
        if(Line.Count!=2||Line.Id[0]!=0||Line.Id[1]!=1||Line.Play!=EPlay::Screen)return 16;
        FMachine M;
        M.Reset(757,5);
        if(M.Begin(FLine{})||!M.Begin(Line)||M.Begin(Line)||M.Reserve(0))return 17;
        if(M.Step(0,Calm,0,false,true,false)!=EEvent::None||M.Time>0)return 18;
        M.Step(.8f,Calm,2,true,false,false);
        M.Step(.01f,Calm,2,true,false,true);
        if(!M.Calling()||M.Unseen>0)return 19;
        M.Step(.86f,Calm,2,true,false,false);
        if(M.Result!=EResult::Hidden||!Breaks(M.Result)||M.Finish(EResult::Leader)!=EEvent::None)return 20;
        M.Step(2,Calm,0,false,false,false);
        if(M.Assigned()||M.Begin(Line))return 21;
        for(int Case=0;Case<5;++Case){
            M.Reset(757,24);M.Begin(Line);
            FPressure P;
            if(Case==3)P.Boss=true;
            if(Case==4)P.Health=.2f;
            if(M.Step(.1f,P,Case==2?1:2,Case!=0,Case==1,true)!=EEvent::Finish||
               Breaks(M.Result)!=(Case<3)||M.Reserve(0))return 22;
        }
        constexpr int Rates[]={15,24,30,60,90,120,144,240};
        for(int Rate:Rates)for(int Plan=0;Plan<3;++Plan)for(int Count=2;Count<=3;++Count){
            FLine L=Line;L.Count=Count;L.Play=EPlay(Plan);
            M.Reset(127,27);M.Begin(L);
            float Last=-1;
            int Events=0,Calls=0;
            const float Dt=1.f/Rate;
            for(int Frame=0;Frame<Rate*10;++Frame){
                if(M.Step(Dt,Calm,Count,true,false,true)==EEvent::Contact)++Events;
                for(int K=0;K<Count;++K){
                    if(!M.Reserve(K))continue;
                    if(M.Phase!=EPhase::Move||M.Time-Last+.0001f<Gap(M.Wave)||M.Reserve(K))return 23;
                    ++Calls;Last=M.Time;
                }
            }
            if(Calls!=Count||Events!=1||M.Result!=EResult::Done||M.Assigned())return 24;
        }
        if(Choice(99,17,0)!=Choice(99,17,0)||Choice(99,17,0)==Choice(99,18,0)||
           Choice(99,17,0)==Choice(99,17,1))return 25;
        if(!Post(ETask::Bound,1,945).Shade||Post(ETask::Peek,1,945).Shade||
           Post(ETask::Flank,-1,812).Right>=0||Post(ETask::Flank,1,812).Right<=0)return 26;
        for(EPlay Play:{EPlay::Screen,EPlay::Crossfire,EPlay::Relay}){
            FLine L=Line;L.Play=Play;
            M.Reset(757,24);
            if(M.NextArrival(.5f)!=.5f||!M.Begin(L))return 27;
            for(int I=0;I<6;++I){
                const float Expected=Play==EPlay::Screen?(I?0.f:.75f):
                    Play==EPlay::Relay?.25f:(I%2?.56f:0.f);
                if(M.NextArrival(.5f)!=.5f+Expected)return 28;
            }
            M.Finish(EResult::Leader);
            if(M.NextArrival(.5f)!=.5f)return 29;
        }
        return 0;
    }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOrderPolicy,"Flux.Longreach.FieldOrders.Policy",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOrderPolicy::RunTest(const FString& Parameters)
{
    return TestEqual(TEXT("Eligibility, formations, cover, counters and pressure windows"),FieldOrders::Check(),0);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOrderTiming,"Flux.Longreach.FieldOrders.Pressure",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOrderTiming::RunTest(const FString& Parameters)
{
    using namespace FieldOrders;
    for(int32 Wave:{5,8,9,11,21,22,88,10000})for(int32 Seed=1;Seed<=128;++Seed){
        FMachine A,B;
        A.Reset(unsigned(Seed),Wave);B.Reset(unsigned(Seed),Wave);
        FPressure Threat;
        Threat.Threat=true;
        for(int32 K=0;K<45;++K){
            if(A.Step(.1f,Threat,3,true,false,true)!=EEvent::None)return false;
        }
        FLine Line;
        Line.Count=Wave<9?2:3;
        for(int32 I=0;I<Maximum(Wave);++I){
            if(A.Key()!=B.Key()||!A.Begin(Line)||!B.Begin(Line))return false;
            for(int32 K=0;K<10;++K){
                A.Step(.1f,Threat,Line.Count,true,false,true);
                B.Step(.1f,Threat,Line.Count,true,false,true);
                if(A.CanTell(0)||B.CanTell(1))return false;
            }
            if(A.Finish(EResult::Shock)!=EEvent::Finish||B.Finish(EResult::Hidden)!=EEvent::Finish)return false;
            A.Step(Recovery+.01f,Threat,0,false,true,false);
            B.Step(Recovery+.01f,Threat,0,false,true,false);
        }
        if(A.Begin(Line)||B.Begin(Line))return false;
    }
    return true;
}
#endif
