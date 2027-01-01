#include "BreakshoreCounter.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreakshoreFamilies,"Flux.Breakshore.Families",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBreakshoreFamilies::RunTest(const FString&)
{
    namespace H=Highcourt;
    int Totals[H::Schools]{},Field=15,Summit=3;
    for(int Id=0;Id<H::Count;++Id){
        ++(H::Peak(Id)?Summit:Field);
        if(H::Rival(Id))++Totals[H::School(Id)];
    }
    if(!TestTrue(TEXT("Four encounters per original chassis"),Field==60&&Summit==12&&H::Encounters==72))return false;
    for(int V:Totals)if(V!=3)return TestTrue(TEXT("Three applications of every counter"),false);
    for(int Seed:{0,1,19,128,757,9658,2147483647}){
        for(int I=0;I<H::OriginalCount;++I){
            const int Host=H::Original[I];
            int Fresh=0,Prior=0;
            for(int Lap=0;Lap<4;++Lap){
                const int Wave=I<15?1+Lap*15:17+Lap*48;
                const int New=H::Identity(Host,Seed,Wave),Old=H::PriorIdentity(Host,Seed,Wave);
                if(H::Rival(Old))return TestTrue(TEXT("Retry preserves an original face"),false);
                for(int Face=0;Face<H::Variants;++Face){
                    if(H::Ticket(Host,Face)==New)Fresh|=1<<Face;
                    if(Lap<3&&H::Ticket(Host,Face)==Old)Prior|=1<<Face;
                }
            }
            if(Fresh!=15||Prior!=7)return TestTrue(TEXT("Every four new and every three classic cycles"),false);
        }
    }
    for(int K=0;K<3;++K)for(int Tier=0;Tier<3;++Tier)for(int Id=-1;Id<=H::Count;++Id){
        const auto Accepted=H::SignedSummit(K,Tier,Id+1);
        const bool Matches=Id>=0&&((Tier==1&&Id==30+K)||(Tier==2&&(Id==33+K||Id==51+K)));
        if(Accepted!=(Matches?Id:-1))return TestTrue(TEXT("Reject forged threat and summit stamps"),false);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreakshoreDrills,"Flux.Breakshore.Drills",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBreakshoreDrills::RunTest(const FString&)
{
    namespace H=Highcourt;
    int Lessons=0;
    for(int Id=H::PriorCount;Id<H::Count;++Id)for(int Pass=0;Pass<3;++Pass)
    for(int Beat=0;Beat<6;++Beat)for(int Rate:{12,30,60,144,240}){
        H::FClock S;
        S.Start(Id);S.Pass=Pass;S.Cast=S.Turns=Beat;S.Left=0;
        const float Dt=1.f/Rate;
        if(S.Advance(Dt,Pass,true,false,false,false,false,0.)!=H::ESignal::Prime)
            return TestTrue(TEXT("Visible warning before every strike"),false);
        const auto Mark=H::Draw(S.Call,Pass,(Id+S.Turns)%2?-1:1);
        const auto Locked=H::Sweep(Id,Pass,S.Turns,.6);
        const auto Final=H::Sweep(Id,Pass,S.Turns,1.);
        if(Locked.Yaw!=Final.Yaw||Locked.Scale!=Final.Scale)
            return TestTrue(TEXT("Read the final facing for the last 40 percent"),false);
        Breakshore::FMove Previous;
        for(int Frame=0;Frame<Rate*4&&S.Live();++Frame){
            const auto Progress=1.-S.Fraction();
            const auto Goal=Breakshore::Demonstrate(Id,Pass,S.Turns,Progress,Mark);
            const auto Shape=H::Sweep(Id,Pass,S.Turns,Progress).Move(Mark);
            const double Speed=std::hypot(Goal.X-Previous.X,Goal.Y-Previous.Y)/Dt;
            if(Speed>=1060.)return TestTrue(TEXT("Demonstrated movement stays attainable"),false);
            if(Goal.Shoot&&!Previous.Shoot)S.Wound(2.f,100.f,false);
            S.Advance(Dt,Pass,true,false,Shape.In(Goal.X,Goal.Y),false,false,
                Goal.X*Goal.X+Goal.Y*Goal.Y,Goal.X,Goal.Y,Speed);
            Previous=Goal;
        }
        if(!S.Open()||S.Counters!=1||S.Hurts)return TestTrue(TEXT("The demonstrated route always interrupts"),false);
        ++Lessons;
    }
    return TestEqual(TEXT("Every new face, phase, beat and sample rate"),Lessons,1620);
}
#endif
