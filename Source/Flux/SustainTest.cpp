#include "SustainRate.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSustainTest,"Flux.Launch.Sustain",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxSustainTest::RunTest(const FString&)
{
    auto* P=NewObject<UFluxSave>();
    P->Level=900;
    int Turbine=-1;
    for(int Id=0;Id<P->GunCount();++Id)
        if(FCString::Strcmp(P->Gun(Id).Name,TEXT("Turbine"))==0)Turbine=Id;
    if(!TestTrue(TEXT("Find cyclone"),Turbine>=0 && SustainRate::Automatic(P->Gun(Turbine).Model)))return false;
    P->Owned.AddUnique(Turbine);
    P->Equipped=Turbine;
    P->GunXP[Turbine]=100000;
    auto& R=P->Rolls[Turbine];
    R.Primary=2;R.Secondary=1;R.FirstValue=26;R.Quality=9;R.Frame=2;R.ChipA=2;R.RankA=4;
    const float Hot=P->IntervalFor(Turbine)*.75f;
    TestTrue(TEXT("High RPM example"),Hot>0 && Hot<1.f/30);
    // Native replay begin
    for(float Period : {Hot,Hot*.66f,.01145f,.032f,.103f})
    {
        for(int Hz : {20,30,60,120,240,0})
        {
            float TimeLeft=0.f;
            double Elapsed=0.;
            int Shots=0;
            for(int Frame=0;Elapsed<15.;++Frame)
            {
                const float Pattern[]={.05f,.011f,.0042f,.038f,.013f,.02f};
                const float Dt=Hz?1.f/Hz:Pattern[Frame%6];
                if(Frame)Elapsed+=Dt;
                TimeLeft-=Dt;
                const int Count=SustainRate::Step(TimeLeft,Dt,Frame>0,[](){return true;},[&](){TimeLeft=Period;});
                Shots+=Count;
                if(Count>SustainRate::MaxShots || Shots>Elapsed/Period+1.001 || Shots<Elapsed/Period-.001)
                {
                    TestTrue(TEXT("Bounded cumulative shot rate"),false);
                    return false;
                }
            }
        }
    }
    for(int Fail=0;Fail<6;++Fail)
    {
        int Calls=0;
        float Timer=-.05f;
        auto Allowed=[&](){
            return SustainRate::CanFire(!Calls||Fail!=0,!Calls||Fail!=1,!Calls||Fail!=2,
                Calls&&Fail==3?0:2,Calls&&Fail==4?.1f:0.f,Calls&&Fail==5?.1f:0.f);
        };
        auto Shot=[&](){++Calls;Timer=.012f;};
        SustainRate::Step(Timer,.05f,true,Allowed,Shot);
        TestTrue(TEXT("Blocked during callback"),Calls==1 && Timer==0);
        Timer-=.05f;
        SustainRate::Step(Timer,.05f,true,Allowed,Shot);
        TestTrue(TEXT("Blocked at entry"),Calls==1);
        Timer=-9.f;
        SustainRate::Step(Timer,.05f,false,[](){return true;},Shot);
        TestTrue(TEXT("Fresh press gets one shot"),Calls==2 && Timer>0);
    }
    for(int M : {22,23,24,26,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46})
        TestTrue(TEXT("Bespoke trigger policy preserved"),!SustainRate::Automatic(M));
    // Native replay end
    return true;
}
#endif
