#include "Blindside.h"
#include "Tactics.h"

namespace Blindside
{
// Shared by the native simulation and Flux.Arena.Blindside.
int CheckPolicy()
{
    for(int Mask=0;Mask<8;++Mask)
        if(Eligible(Mask&1,Mask&2,Mask&4)!=(Mask==1))return 1;
    for(int Type=0;Type<36;++Type){
        const bool Rush=Type==0||Type==4;
        if(Candidate(Type,-1,false)!=Rush||Candidate(Type,0,false)||Candidate(Type,1,false)||
           Candidate(Type,-1,true))return 2;
        if(!Rush)continue;
        FWindow Gate;
        if(Gate.Allows(true,.79f)||!Gate.Allows(true,.80f)||!Gate.Allows(false,0))return 3;
        const float Wind=Gate.Start(Type,FluxTactics::Warning(Type));
        if(Wind!=(Type==4?.75f:.56f)||Gate.Start(Type,1.2f)!=1.2f||
           Gate.Allows(true,3.f)||!Gate.Allows(false,0))return 4;
        for(int I=0;I<100;++I){
            const float Left=Wind*(1.f-I*.01f);
            const float T=Progress(true,-1,Left,Wind,0);
            if(T<I*.01f-.0001f||T>I*.01f+.0001f||
               Progress(true,1,Left,Wind,0)>=0||Progress(true,-1,Left,Wind,.01f)>=0||
               Progress(false,-1,Left,Wind,0)>=0)return 5;
            for(int K=0;K<2;++K){
                int Lines=0;
                bool Fit=true;
                Chevron(T,K==1,[&](float R,float X,float S,float Y,float Width,int Ink){
                    ++Lines;
                    const float RR=R*R+X*X,SS=S*S+Y*Y;
                    Fit&=RR<=93*93&&SS<=93*93&&R>=77&&S>=77&&Width>=2&&Width<=6&&Ink>=0&&Ink<3;
                });
                if(!Fit||Lines!=8)return 6;
            }
        }
    }
    for(int Mask=0;Mask<8;++Mask){
        FWindow Gate;
        Gate.Observe(Mask&1,(Mask&2)?.10f:0.f,(Mask&4)?.20f:0.f);
        if(Gate.Busy!=bool((Mask&1)&&(Mask&6)))return 7;
    }
    if(Progress(true,-1,0,.56f,0)>=0||Progress(true,-1,.2f,0,0)>=0)return 8;
    return 0;
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBlindsidePolicy,"Flux.Arena.Blindside",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBlindsidePolicy::RunTest(const FString&)
{
    return TestEqual(TEXT("Rear rush admission, commitment and radar geometry"),Blindside::CheckPolicy(),0);
}
#endif
