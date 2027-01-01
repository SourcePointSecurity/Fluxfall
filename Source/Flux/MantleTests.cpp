#include "Field.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING && defined(FLUX_VICTORY_MANTLES)
#include "Misc/AutomationTest.h"
#include "Continuity.h"
#include "Loadout.h"
#include "IsleRules.h"

namespace MantleChecks
{
struct FMemory final:FFluxStorage
{
    TArray<uint8> Banks[2];
    int32 Mode=0;
    int32 Journey()const override{return Mode;}
    int32 ProfileIndex()const override{return 9;}
    EFluxRead Read(int32 Index,TArray<uint8>& Bytes)override
    {
        Bytes=Banks[Index];
        return Bytes.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
    }
    bool Write(int32 Index,const TArray<uint8>& Bytes)override{Banks[Index]=Bytes;return true;}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxMantleHistory,"Flux.Armor.Mantles.Entitlements",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxMantleHistory::RunTest(const FString&)
{
    namespace V=VictoryMantles;
    static_assert(V::Styles==5&&FluxAttire::Body==14&&FluxAttire::Fingers==10&&FluxAttire::Count==320);
    constexpr int32 Gates[]={1,3,6,10,18};
    TSet<FString> Looks,Moves;
    TSet<int32> Sounds;
    for(int32 Id=1;Id<=V::Styles;++Id){
        const auto& Card=V::Spec(Id);
        Looks.Add(ANSI_TO_TCHAR(Card.Name));Moves.Add(ANSI_TO_TCHAR(Card.Technique));
        for(int32 I=0;I<3;++I)Sounds.Add(V::Cue(Id,I));
        if(!TestTrue(TEXT("Threshold earns exactly once"),
            Card.Wins==Gates[Id-1]&&Card.From!=Card.To&&Card.Expert>Card.Value&&
            V::NewlyEarned(V::History(Card.Wins-1,0,0,0,0),V::History(Card.Wins,0,0,0,0))==(1<<(Id-1))))return false;
    }
    if(!TestTrue(TEXT("Five looks, five actions and sixteen cues"),
        Looks.Num()==5&&Moves.Num()==5&&Sounds.Num()==15&&!Sounds.Contains(V::Cue(0,0))&&V::Cue(0,0)==1567))return false;
    for(int32 Seen=0;Seen<4096;++Seen){
        int32 Families=0,Captures=0;
        for(int32 I=0;I<BrassIsles::Charts;++I)if(Seen&(1<<I)){
            Families|=1<<BrassIsles::King(I);++Captures;
        }
        const auto Chart=V::History(0,1,46,Captures,Seen);
        if(Chart.Guardians!=Families||Chart.Earned(1)||
            Chart.Earned(2)!=bool(Families&1)||Chart.Earned(3)!=bool(Families&2)||
            Chart.Earned(4)!=bool(Families&4)||Chart.Earned(5)!=(Families==7)||
            V::NewlyEarned(Chart,Chart)||V::History(0,1,0,Captures,Seen).Count()||
            V::History(0,1,46,Captures-1,Seen).Count()||V::History(0,1,46,20,4096|Seen).Count()||
            V::History(0,0,46,Captures,Seen).Count()||V::History(0,2,46,Captures,Seen).Count())
            return TestTrue(*FString::Printf(TEXT("Guardian chart mask %d"),Seen),false);
    }
    V::FRelay Relay;
    const auto Before=V::History(0,1,5,2,0x11),After=V::History(0,1,6,3,0x111);
    Relay.Begin(Before);
    const auto Prize=Relay.Earned(After);
    return TestTrue(TEXT("Double completion, no repeated prizes, no borrowed ownership"),
        V::NewlyEarned(Before,After)==24&&Prize.Contains(TEXT("Rainkite + Starwarden"))&&
        Relay.Earned(Before).IsEmpty()&&Relay.Earned(V::History(0,1,6,3,0x111,true)).IsEmpty()&&
        !V::History(-1,1,-1,-1,-1).Count()&&!V::History(20,1,6,3,0x111).Allowed(-9));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxMantleActions,"Flux.Armor.Mantles.Techniques",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxMantleActions::RunTest(const FString&)
{
    namespace V=VictoryMantles;
    namespace A=FluxAttire;
    FFluxAttire Gear;
    Gear.Repair(0);Gear.Range();
    for(int32 I=0;I<A::Fingers;++I)
        if(!TestTrue(TEXT("Ten rings remain compatible"),Gear.Set(A::Body+I,A::FirstRing+I,0,0)))return false;
    if(!TestTrue(TEXT("Jewelry cannot prime the body requirement"),V::WornPower(Gear).Rank()==0))return false;
    for(int32 I=0;I<A::Body;++I){
        const int32 Id=A::Item(I,I%A::Cuts);
        Gear.Earned[Id]=269;
        if(!TestTrue(TEXT("Any cut may count"),Gear.Set(I,Id,0,0)&&V::WornPower(Gear).Rank()==int(I>=2)))return false;
    }
    for(int32 I=0;I<6;++I){
        Gear.Earned[Gear.At(I)]=270;
        if(!TestTrue(TEXT("Rank two requires six level-four pieces"),V::WornPower(Gear).Rank()==(I==5?2:1)))return false;
    }
    for(int32 Id=1;Id<=V::Styles;++Id){
        const auto& Card=V::Spec(Id);
        const int32 Next=Id%V::Styles+1;
        V::FLink Link;
        if(!TestTrue(TEXT("Opener required, repeat does not extend"),
            Link.Step(Id,Card.To,2,0.f)==V::EResult::Idle&&Link.Step(Id,Card.From,2,1.f)==V::EResult::Ready&&
            Link.Step(Id,Card.From,2,5.9f)==V::EResult::Idle&&Link.FinishAt==6.f))return false;
        auto Dropped=Link,Expired=Link,Changed=Link;
        if(!TestTrue(TEXT("No stale activation after expiry, removal or change"),
            Dropped.Step(Id,Card.To,0,5.f)==V::EResult::Idle&&!Dropped.Pending&&
            Expired.Step(Id,Card.To,2,6.05f)==V::EResult::Idle&&!Expired.Pending&&
            Changed.Step(Next,V::Spec(Next).To,2,5.95f)==V::EResult::Idle&&!Changed.Pending))return false;
        if(!TestTrue(TEXT("Window end is inclusive, second hit cannot pay twice"),
            Link.Step(Id,Card.To,2,6.f)==V::EResult::Spend&&Link.Step(Id,Card.To,2,6.f)==V::EResult::Idle))return false;
        Link.Paid(6.f);Link.Cancel();
        if(!TestTrue(TEXT("Swapping cannot refresh shared cooldown"),
            Link.Step(Next,V::Spec(Next).From,1,15.99f)==V::EResult::Idle&&
            Link.Step(Next,V::Spec(Next).From,1,16.f)==V::EResult::Ready))return false;
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxMantlePersistence,"Flux.Armor.Mantles.Continuity",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxMantlePersistence::RunTest(const FString&)
{
    namespace V=VictoryMantles;
    namespace A=FluxAttire;
    FFluxAttire Legacy;
    Legacy.Mantle=4;Legacy.MantleMove=3;Legacy.Repair(0);
    if(!TestTrue(TEXT("Absent inventory leaves every existing item optional"),
        !Legacy.Mantle&&!Legacy.MantleMove&&Legacy.Count()==18&&!Legacy.Current.Worn))return false;
    Legacy.Mantle=999;Legacy.MantleMove=-2;Legacy.Repair(0);
    if(!TestTrue(TEXT("Unknown selectors return to original"),!Legacy.Mantle&&!Legacy.MantleMove))return false;
    for(int32 Mode=0;Mode<3;++Mode){
        MantleChecks::FMemory Pair;Pair.Mode=Mode;
        auto* P=FFluxContinuity::Load(Pair);
        if(!TestTrue(TEXT("Isolated new character"),P&&!P->ReadOnly()&&P->Attire.Current.Worn==0&&
            !P->Attire.Mantle&&!P->Attire.MantleMove&&!V::Ledger(*P).Count()))return false;
        auto& Gear=P->Attire;
        Gear.Mantle=Gear.MantleMove=5;
        if(!TestTrue(TEXT("Stale ownership cannot bypass paid victories"),
            !FluxDressing::Figure(*P).Mantle&&!V::Ledger(*P).Allowed(Gear.MantleMove)))return false;
        P->CampaignSeed=757;P->Wave=201;P->Level=100;P->BossKills=18;
        Gear.Range();
        for(int32 Slot=0;Slot<A::Places;++Slot){
            const int32 Id=Slot<A::Body?A::Item(Slot,Slot%A::Cuts):A::FirstRing+Slot-A::Body;
            if(!TestTrue(TEXT("Full loadout with free dye and upgrade trees"),Gear.Set(Slot,Id,Slot%A::Dyes,15)))return false;
        }
        Gear.Mantle=1+Mode;Gear.MantleMove=5-Mode;
        TArray<int32> Expected;
        Gear.Export(Expected);
        P->Presets[2]=FLoadoutRules::Capture(*P,4);
        if(!TestTrue(TEXT("Original 24 slot encoding independent of selectors"),
            Expected.Num()==A::Places&&P->Presets[2].Outfit==Expected&&FLoadoutRules::Valid(P->Presets[2])&&
            FFluxContinuity::Store(*P,Pair)))return false;
        auto* Q=FFluxContinuity::Load(Pair);
        if(!TestTrue(TEXT("Mode and selected appearance survive both save banks"),
            Q&&!Q->ReadOnly()&&Q->JourneyId==Mode&&Q->ProfileSlot==9&&Q->Attire.Mantle==1+Mode&&
            Q->Attire.MantleMove==5-Mode&&FluxDressing::Figure(*Q).Mantle==1+Mode&&
            Q->Presets[2].Outfit==Expected&&Q->Attire.Count()==A::Count&&V::WornPower(Q->Attire).Rank()==2))return false;
        TArray<int32> Actual;
        Q->Attire.Export(Actual);
        if(!TestTrue(TEXT("No slot, color, tree or rarity change"),Actual==Expected&&
            Q->Attire.Stock==Gear.Stock&&Q->Attire.Earned==Gear.Earned))return false;
        Q->Attire.Mantle=0;
        if(!TestTrue(TEXT("An old preset does not silently equip a cosmetic or replace the technique"),
            Q->Attire.Apply(Q->Presets[2].Outfit)&&!Q->Attire.Mantle&&Q->Attire.MantleMove==5-Mode&&
            FFluxContinuity::Store(*Q,Pair)))return false;
        auto* R=FFluxContinuity::Load(Pair);
        if(!TestTrue(TEXT("Clearing one field persists without clearing the other"),R&&
            !R->Attire.Mantle&&R->Attire.MantleMove==5-Mode&&!R->Bench.Loan))return false;
    }
    return true;
}
#endif
