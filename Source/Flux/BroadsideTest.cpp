#include "BroadsideRules.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "SiegeRules.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBroadsideTest,"Flux.Arena.Broadside",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBroadsideTest::RunTest(const FString&)
{
    using namespace Broadside;
    for(int Mode=0;Mode<FluxJourney::Count;++Mode){
        for(int Sector=1;Sector<=256;++Sector){
            if(!TestTrue(TEXT("Only the opening district boss"),
                Eligible(Sector,Mode,true,false)==(Sector==1)&&
                !Eligible(Sector,Mode,true,true)&&!Eligible(Sector,Mode,false,false)))return false;
        }
    }
    auto* Player=NewObject<UFluxSave>();
    Player->Level=10;
    for(int Mode=0;Mode<FluxJourney::Count;++Mode){
        Player->JourneyId=Mode;
        for(int Id=0;Id<Player->GunCount();++Id){
            const float Output=Player->DPSFor(Id);
            if(!TestTrue(TEXT("Real catalog DPS is finite"),FMath::IsFinite(Output)&&Output>0))return false;
            for(float Base:{6881.8f,10478.4f}){
                const float Total=OpeningHull(Mode,Base,Output);
                if(Mode==FluxJourney::Swarm&&!TestTrue(TEXT("Swarm finale preserves base hull and leaves room for guards"),
                    Total>=Base&&Total<=Hull(Base,Output)+.01f))return false;
                if(!TestTrue(TEXT("Snapshot cap and existing health floor"),
                    Total>=Base&&Total<=Ceiling&&Total<=FMath::Max(Base,Output*RatedSeconds)))return false;
                FDrive State;
                State.Begin(757,26);
                float HP=Total;
                for(int Sec=0;Sec<120&&HP>0;++Sec){
                    HP-=State.Power(.30f*Output,Total,true);
                    State.Advance(1.f,HP/Total,true,0.f);
                }
                if(!TestTrue(TEXT("A stationary, sustained 30 percent output clears in two minutes"),HP<=0))return false;
            }
        }
    }
    FDrive State;
    State.Begin(709,32);
    const int First=State.Side();
    for(int I=0;I<60;++I)State.Advance(1.f/30.f,1.f,true,First*8.f);
    TestEqual(TEXT("Movement alone leaves the flank empty"),State.Shift,0.f);
    State.Power(1.f,10000.f,true);
    State.Advance(.016f,.95f,true,First*900.f);
    State.Advance(.016f,.95f,false,First*10.f);
    State.Advance(.016f,.95f,true,-First*10.f);
    TestEqual(TEXT("No charge for warps, cover or moving away"),State.Shift,0.f);
    for(int I=0;I<33;++I)State.Advance(1.f/30.f,.97f,true,10.f*First);
    TestTrue(TEXT("Moving fire opens the flank"),State.Opened==1&&State.Open>0.f&&State.Power(100.f,10000.f,false)==140.f);
    State.Advance(.15f,.55f,true,0.f);
    TestTrue(TEXT("A band changes direction without consuming the previous opening"),
        State.Side()==-First&&State.Open>0.f&&!State.Spent());
    State.Advance(5.f,.1f,false,0.f);
    TestTrue(TEXT("Normal damage resumes after an opening"),State.Round==2&&!State.Open&&State.Power(100.f,10000.f,true)==100.f);
    TestTrue(TEXT("No minimum duration or per-hit cap"),State.Power(500000.f,10000.f,true)==500000.f);
    State.Begin(55,32);
    for(int I=0;I<600;++I){
        State.Power(1.f,10000.f,false);
        State.Advance(.2f,.8f,true,State.Side()*50.f);
    }
    TestTrue(TEXT("Pet and DoT alone earn neither armor heat nor a flank"),State.Contact==0.f&&State.Shift==0.f);
    for(int I=0;I<36;++I){
        State.Power(1.f,10000.f,true);
        State.Advance(1.f,.7f,true,0.f);
    }
    TestTrue(TEXT("Passive ticks cannot spend a stored vent"),State.Hot()&&State.Power(1.f,10000.f,false)==1.f);
    TestTrue(TEXT("One active hit redeems heat once"),State.Power(1.f,10000.f,true)==126.f&&State.Power(1.f,10000.f,true)==1.f);
    return TestEqual(TEXT("Existing incoming damage curve"),FluxSiege::Strike(1),10.f);
}
#endif
