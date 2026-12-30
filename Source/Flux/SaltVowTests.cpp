#include "SaltVow.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "SaltVowProof.h"
#include "Progress.h"
#include "ShellBeastRules.h"
#include "GlasswingRules.h"
#include "ConvoyGiantRules.h"
#include "StrongholdRules.h"
#include "SiegeRules.h"
#include "StandardRules.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxSaltVowStudy,"Flux.Encounter.SaltVow",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxSaltVowStudy::RunTest(const FString&)
{
    const auto R=SaltVow::Study();
    if(!R)
    {
        AddError(FString::Printf(TEXT("Salt Vow portable proof failed at line %d"),R.Failed));
        return false;
    }
    TestEqual(TEXT("Campaign and Expedition sectors up to 1200"),R.Rooms,2095);
    TestEqual(TEXT("Signatures and seeds"),R.Passes,514);
    TestEqual(TEXT("Forms and constrained variants"),R.Calls,32);
    TestEqual(TEXT("Matched damage and warning contour"),R.Contours,5808);
    TestEqual(TEXT("Joint frames"),R.Poses,484);
    constexpr int Stage=SaltVow::Round;
    // Shell and giant slots stay open. Captains have a separate mask and
    // always enter before this appointment when their director is active.
    for(int Mode=0;Mode<2;++Mode)for(int Sector=1;Sector<=1200;++Sector)
    {
        const unsigned Seed=2015433u+Sector;
        const int Id=SaltVow::Guest(Seed,Mode,Sector);
        if(!Id)continue;
        const int Total=FluxSiege::Squad(Sector,Stage);
        if(Stage>=FluxSiege::Waves(Sector)||!FluxStandards::Chosen(Stage,false)||
            ShellBeasts::Feature(Seed,Sector,Mode,Stage)||Glasswing::Appointment(Seed,Sector,Mode,Stage))
            return TestTrue(TEXT("Independent slot for the cast"),false);
        for(int Seat=0;Seat<Total;++Seat)
        {
            if(!SaltVow::Seat(Stage,Seat,Total))continue;
            if(!ShellBeasts::Seat(1,0,-1,Stage,0,Total-Seat,Total)||WakeEngines::Seat(Mode,Stage,Seat,Total)||
                ConvoyGiants::Slot(Mode,Stage,Seat,Total)||ShellBeasts::Seat(1,0,-1,Stage,Stage,Total-Seat,Total))
                return TestTrue(TEXT("One eligible ordinary seat"),false);
        }
        if(ShellBeasts::Pace(Id)!=SaltVow::Style(Id).Speed||ShellBeasts::Range(Id)!=SaltVow::Style(Id).Reach||
            ShellBeasts::Tell(Id)!=SaltVow::Style(Id).Wind||ShellBeasts::Parts(Id)!=SaltVow::PartCount)
            return TestTrue(TEXT("Live movement contract"),false);
        for(int Rate:{10,15,24,30,60,120,144,240})for(int Rear=0;Rear<2;++Rear)
        {
            const float Dt=1.f/Rate,Time=SaltVow::Style(Id).Wind+.16f*Rear;
            SaltVow::FContest Wind;
            Wind.Begin(Id,Rate%2,Sector%2!=0,true,Time);
            for(float Left=Time;Left>0.f;Left-=Dt)Wind.Advance(Dt);
            if(!Wind.Release(true)||Wind.Release(true))return TestTrue(TEXT("One full warning over all frame rates"),false);
        }
    }
    for(int Lane=0;Lane<=2;++Lane)for(int Bonus=0;Bonus<=1;++Bonus)
    {
        // Use only new, in-memory USaveGame objects, never any slot on disk.
        auto* P=NewObject<UFluxSave>();
        P->JourneyId=Lane?1:0;P->Wave=Lane?5:3;P->CampaignSeed=183536+Lane;
        P->Edges.Repair();P->Alloy=381;P->Equipped=0;
        P->Owned.AddUnique(0);
        P->TrekLane=Lane;P->TrekGun=Lane?0:-1;P->TrekPaid=0;
        P->TrekHall=Lane?Driftbound::Hall(P->Wave):0;
        P->TrekFreshOpening=P->TrekForecast=!!Lane;
        const int Blade=EdgeLaw::Variants*4;
        P->Edges.XP[4]=11;
        const SaltVow::FPass Pass{P->JourneyId,P->Wave,P->CampaignSeed,Lane,P->TrekGun};
        SaltVow::FVisit Arrival;
        if(!TestTrue(TEXT("Appointment precedes the knockout"),
            P->Edges.Equip(Blade)&&Arrival.Appointment(Pass,P->Edges.Worn())&&
            Arrival.Defeat(Arrival.Id,Bonus)&&P->Edges.Equip(0)))return false;
        auto TestOnly=Arrival;
        SaltVow::Settle(*P,TestOnly,true,false);
        SaltVow::Settle(*P,TestOnly,true,true);
        SaltVow::Settle(*P,Arrival,false,true);
        TestTrue(TEXT("Dead run and dry checks give no permanent reward"),
            TestOnly.Settled&&!Arrival.Settled&&SaltVow::Receipt(TestOnly).IsEmpty()&&P->Alloy==381&&P->Edges.Marks(4)==11);
        auto Trial=Arrival;
        P->Bench.Loan=true;
        SaltVow::Settle(*P,Trial,true,true);
        P->Bench.Loan=false;
        if(Lane)
        {
            auto Old=Arrival;
            P->TrekForecast=false;
            SaltVow::Settle(*P,Old,true,true);
            P->TrekForecast=true;
            auto Wrong=Arrival;
            ++P->TrekGun;
            SaltVow::Settle(*P,Wrong,true,true);
            --P->TrekGun;
            TestTrue(TEXT("Old or stale contract cannot collect"),!Wrong.Settled&&SaltVow::Receipt(Old).IsEmpty());
        }
        TestTrue(TEXT("No loan, unsigned or retargeted payment"),P->Alloy==381&&P->Edges.Marks(4)==11);
        const bool Point=SaltVow::Settle(*P,Arrival,true,true);
        SaltVow::Settle(*P,Arrival,true,true);
        const int Metal=7+5*Bonus,XP=3+5*Bonus;
        TestTrue(TEXT("One exact, item-stable payment and skill point"),
            Point&&Arrival.Settled&&P->Alloy==381+Metal&&P->Edges.Marks(4)==11+XP&&P->Edges.Marks(0)==0&&
            Arrival.Alloy==Metal&&Arrival.Study==XP&&P->SaveRevision()==0&&P->TrekPaid==0);
        TestTrue(TEXT("The receipt states the actual award"),SaltVow::Receipt(Arrival).Contains(SaltVow::Name(Arrival.Id))&&
            SaltVow::Receipt(Arrival).Contains(TEXT("Twin spear XP"))&&
            SaltVow::Receipt(Arrival).Contains(TEXT("BREAK"))==!!Bonus);
        TArray<uint8> Bytes;
        if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return TestTrue(TEXT("Serialize in memory"),false);
        const auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        TestTrue(TEXT("Rewards and equipment persist through the normal save codec"),
            Copy&&Copy->Edges.Worn()==0&&Copy->Edges.Marks(4)==11+XP&&Copy->Alloy==381+Metal);
        auto Capped=SaltVow::FVisit{};
        P->Alloy=MAX_int32-2;P->Edges.XP[4]=EdgeLaw::MaxXP-1;
        Capped.Appointment(Pass,Blade);Capped.Defeat(Capped.Id,1);
        SaltVow::Settle(*P,Capped,true,true);
        TestTrue(TEXT("Report actual change at currency limits"),P->Alloy==MAX_int32&&Capped.Alloy==2&&Capped.Study==1&&
            P->Edges.Marks(4)==EdgeLaw::MaxXP);
    }
    return true;
}
#endif
