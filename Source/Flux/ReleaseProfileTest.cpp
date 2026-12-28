#if WITH_DEV_AUTOMATION_TESTS
#include "Continuity.h"
#include "Progress.h"
#include "JourneyRules.h"
#include "AuroraBook.h"
#include "CrewRules.h"
#include "Misc/AutomationTest.h"

namespace FluxReleaseTest
{
    // Memory only. A restart has to deserialize the same byte stream a
    // regular journey would use, without access to its storage backend.
    struct FBank final : FFluxStorage
    {
        int32 Mode=0, Writes=0;
        TArray<uint8> Slots[2];
        bool Interrupt=false;
        virtual int32 Journey() const override { return Mode; }
        virtual EFluxRead Read(int32 Index,TArray<uint8>& Out) override
        {
            Out=Slots[Index];
            return Out.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
        }
        virtual bool Write(int32 Index,const TArray<uint8>& In) override
        {
            ++Writes;
            Slots[Index]=In;
            if(Interrupt)Slots[Index].SetNum(In.Num()/2);
            return true;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxAllJourneysRestart,"Flux.Release.ThreeJourneys",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxAllJourneysRestart::RunTest(const FString&)
{
    using namespace FluxJourney;
    using Store=FFluxContinuity;
    FluxReleaseTest::FBank Banks[Count];
    const int32 Guns[Count]={AuroraBook::First,AuroraBook::Sunspoke,AuroraBook::End-1};
    for(int32 I=0; I<Count; ++I)
    {
        auto& Bank=Banks[I];
        Bank.Mode=I;
        auto* P=Store::Load(Bank);
        if(!TestTrue(TEXT("Clean journey initialized"),P && P->JourneyId==I && !P->ReadOnly() &&
            !P->Recovered() && P->GunXP.IsValidIndex(Guns[I]) && P->Rolls.IsValidIndex(Guns[I])))return false;
        P->CampaignSeed=80001+I;
        P->Wave=I==Expedition?5:31+I;
        P->Level=1100;
        P->Hero=I==Expedition?Crew::Juno:I==Swarm?Crew::Cairn:1;
        P->HeroRanks[P->Hero*Crew::Nodes]=1;
        if(I==Expedition)
        {
            if(!TestEqual(TEXT("First dungeon gun"),P->DungeonPay(0,1,false),Guns[I]))return false;
        }
        else
        {
            TestEqual(TEXT("Expedition claim cannot cross modes"),P->DungeonPay(0,1,true),INDEX_NONE);
            P->Owned.AddUnique(Guns[I]);
        }
        if(I==Swarm)P->SwarmBest=P->SwarmPaidWave=P->Wave-1;
        P->Equipped=Guns[I];
        P->GunXP[Guns[I]]=15000+I;
        P->Rolls[Guns[I]].Favorite=true;
        if(!TestTrue(TEXT("Write first revision"),Store::Store(*P,Bank) && P->SaveRevision()==1))return false;
        Bank.Interrupt=true;
        P->XP=17;
        TestFalse(TEXT("Incomplete second revision refused"),Store::Store(*P,Bank));
        Bank.Interrupt=false;
    }
    for(int32 I=Count-1; I>=0; --I)
    {
        auto& Bank=Banks[I];
        auto* R=Store::Load(Bank);
        int32 Other=(I+1)%Count;
        if(!TestTrue(TEXT("Restart restores only the correct journey"),R && R->Recovered() &&
            !R->ReadOnly() && R->SaveRevision()==1 && R->JourneyId==I && R->CampaignSeed==80001+I &&
            R->XP!=17 && R->Equipped==Guns[I] && !R->Owned.Contains(Guns[Other]) &&
            R->GunXP[Guns[I]]==15000+I && R->Roll(Guns[I]).Favorite &&
            R->HeroRanks[R->Hero*Crew::Nodes]==1 && R->SwarmBest==(I==Swarm?32:0)))return false;
        TestFalse(TEXT("Restore cannot write to another journey"),Store::Store(*R,Banks[Other]));
        if(I==Expedition)
        {
            TestEqual(TEXT("Recovered receipt cannot pay twice"),R->DungeonPay(0,1,true),INDEX_NONE);
            TestEqual(TEXT("Repeat victory advances the same weapon"),R->DungeonPay(0,2,true),Guns[I]);
        }
        R->XP=24+I;
        if(!TestTrue(TEXT("Repair resumed profile"),Store::Store(*R,Bank) && Bank.Writes==3))return false;
        auto* Final=Store::Load(Bank);
        if(!TestTrue(TEXT("Reopen both revisions without recovery"),Final && !Final->ReadOnly() &&
            !Final->Recovered() && Final->SaveRevision()==2 && Final->XP==24+I && Final->Equipped==Guns[I] &&
            Final->Roll(Guns[I]).Favorite && (I!=Expedition || Final->DungeonStage(0)==2)))return false;
        FluxReleaseTest::FBank Wrong;
        Wrong.Mode=Other;
        Wrong.Slots[0]=Bank.Slots[0];
        auto* Blocked=Store::Load(Wrong);
        if(!TestTrue(TEXT("Even a copied file from another journey remains untouched"),
            Blocked && Blocked->ReadOnly() && !Store::Store(*Blocked,Wrong) && !Wrong.Writes))return false;
    }
    return true;
}
#endif
