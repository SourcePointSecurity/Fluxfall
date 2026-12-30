#include "CanticleRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

namespace Canticles
{
static bool OrderedPairs()
{
    int Count=0;
    for(int A=0;A<Schools;++A)for(int B=0;B<Schools;++B)
    {
        if(A==B)continue;
        ++Count;
        for(int R:{1,2,3,5,6,20})for(int S:{1,5,6,18})
        {
            FClock C;
            if(C.Power(A,B,0)||C.Paid(A,B,0,A,R).Live()||!C.Open()||C.Ready)return false;
            C.Advance(5.89);
            if(!C.Power(B,A,0)||C.Left!=Window||!C.Ready)return false;
            C.Advance(.63);
            const double Remaining=C.Left;
            if(C.Power(A,B,0)||C.Left!=Remaining)return false;
            const auto V=C.Paid(B,A,0,B,S);
            if(!V.Live()||V.Lead!=A||V.Finish!=B||V.Bonus!=(R>=3)||V.Master!=(S>=6)||C.Open())return false;
            if(V.Count()<1||V.Life()<=V.At(V.Count()-1))return false;
            if(V.Mirrors()!=(B==5?(S>=6?5:3):0))return false;
            const bool Damage=R>=3&&A==1;
            if((V.Scale(false)>Cards[B].Power)!=Damage||(V.Scale(true)>V.Scale(false))!=(R>=3&&A==7))return false;
            if(C.Paid(A,B,0,A,R).Live()||C.Paid(A,B,0,B,S).Live())return false;
        }
    }
    return Count==56;
}
static bool Interruptions()
{
    FClock C;
    if(C.Paid(0,0,0,0,6).Live()||C.Open())return false;
    if(C.Paid(0,1,0,2,6).Live()||C.Open())return false;
    if(C.Paid(0,1,0,1,0).Live()||C.Open())return false;
    C.Paid(0,1,0,0,6);
    if(C.Power(0,1,1)||C.Open())return false;
    C.Paid(0,1,0,0,6);
    C.Power(0,1,0);
    C.Check(0,2,0);
    if(C.Open()||C.Paid(0,2,0,2,6).Live())return false;
    C.Power(0,2,0);
    if(C.Paid(0,2,0,2,6).Live()||C.Ready||C.Lead!=2)return false;
    C.Advance(6.01);
    if(C.Open()||C.Power(0,2,0))return false;
    C.Paid(7,1,2,1,2);
    C.Power(7,1,2);
    C.Advance(0.);
    C.Advance(-1.);
    if(C.Left!=Window)return false;
    C.Advance(6.1);
    if(C.Open()||C.Paid(7,1,2,7,6).Live())return false;
    C.Reset();
    return !C.Open()&&!C.Ready&&C.Hero==-1;
}
static bool Cadence()
{
    for(int Rate:{20,24,30,60,90,120,144,240})
    {
        const float Dt=1.f/Rate;
        FClock C;
        C.Paid(0,1,5,0,4);
        for(int Frame=0;Frame<6*Rate-1;++Frame)C.Advance(Dt);
        if(!C.Open()||!C.Power(0,1,5))return false;
        for(int Frame=0;Frame<6*Rate;++Frame)C.Advance(Dt);
        if(C.Open()||C.Ready)return false;
        for(int Id=0;Id<Schools;++Id)for(int R=0;R<2;++R)
        {
            FVerse V{(Id+1)%Schools,Id,true,R!=0};
            int N=0;
            double T=0.;
            while(T<V.Life()&&T<5.)
            {
                T+=Dt;
                while(N<V.Count()&&T+Epsilon>=V.At(N))++N;
            }
            if(N!=V.Count()||T>=5.)return false;
        }
    }
    return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArcCanticles,"Flux.Arcanum.Canticles",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxArcCanticles::RunTest(const FString&)
{
    TestTrue(TEXT("56 school orders with separate mastery gates"),Canticles::OrderedPairs());
    TestTrue(TEXT("power, expiry, swaps and stale input"),Canticles::Interruptions());
    TestTrue(TEXT("all release patterns at 20 to 240 frames per second"),Canticles::Cadence());
    return true;
}
#endif
