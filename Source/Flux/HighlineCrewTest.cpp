#include "Hero.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHighlineCrewTest,"Flux.Highline.Crew",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FHighlineCrewTest::RunTest(const FString& Parameters)
{
    UFluxSave* P=NewObject<UFluxSave>();
    P->CampaignSeed=9221;P->Hero=7;P->Shards=8;P->HeroRanks.SetNum(48);
    P->HeroRanks[1]=2;P->HeroRanks[43]=2;P->HeroRanks[45]=1;P->HeroRanks[47]=1;
    const auto Previous=P->HeroRanks;
    P->HeroChoices.Reset();P->Normalize();
    if(!TestTrue(TEXT("Expand both arrays"),P->HeroRanks.Num()==Crew::RankSlots && P->HeroChoices.Num()==Crew::ChoiceSlots))return false;
    for(int32 I=0;I<48;++I)
        if(!TestEqual(TEXT("Old slot retained"),P->HeroRanks[I],Previous[I]))return false;
    for(int32 I=48;I<Crew::RankSlots;++I)TestEqual(TEXT("New ranks neutral"),P->HeroRanks[I],0);
    TestTrue(TEXT("Legacy operator retains active"),P->Hero==7 && FString(Crew::Name(7))==TEXT("IRIS") &&
        Crew::Build(P).Mode==0 && Crew::Rank(P,5)==1 && Crew::Points(P)==5);
    TestFalse(TEXT("Index six cannot bleed into next operator"),Crew::Learn(P,6) || Crew::Rank(P,6)!=0);
    for(int32 H=0;H<Crew::Count;++H)
    {
        P->Hero=H;
        for(int32 Row=0;Row<Crew::Rows;++Row)
        {
            const int32 Node=Row*2;
            P->Shards=Crew::Requires(Row)-1;
            TestFalse(TEXT("One shard too early"),Crew::Select(P,Node));
            ++P->Shards;
            const int32 Before=Crew::Points(P);
            TestTrue(TEXT("Unlocked at threshold"),Crew::Select(P,Node) && !Crew::Select(P,Node));
            TestTrue(TEXT("Replace one side"),Crew::Select(P,Node+1) && Crew::Choice(P,Row)==2);
            TestTrue(TEXT("Restore default"),Crew::ClearChoice(P,Row) && !Crew::Choice(P,Row));
            TestTrue(TEXT("No point tax"),Crew::Select(P,Node+(H%2)) && Crew::Points(P)==Before &&
                P->Shards==Crew::Requires(Row));
        }
        if(H<8)continue;
        for(int32 I=0;I<Crew::Nodes;++I)TestTrue(TEXT("New hero talent"),Crew::Learn(P,I));
        for(int32 I=0;I<3;++I)TestTrue(TEXT("Second rank"),Crew::Learn(P,I));
        TestTrue(TEXT("Nine point limit"),!Crew::Learn(P,4) && Crew::Cooldown(P)==18.f);
    }
    P->Hero=Crew::Briar;
    auto Kite=Crew::Build(P);
    TestTrue(TEXT("Kite locked to cast"),Kite.Hero==Crew::Briar && Kite.Mode==2 && Kite.Pulses()==4 &&
        Crew::Select(P,4) && Kite.Mode==2 && Crew::Build(P).Mode==1);
    Crew::Reset(P);
    TestTrue(TEXT("Reset base only"),Crew::Points(P)==9 && Crew::Build(P).Mode==1);
    P->Hero=Crew::Tern;
    const auto Jump=Crew::Build(P);
    TestTrue(TEXT("Isolated jump build"),Jump.Mode==1 && Jump.Stun==0 && Jump.Mag>.29f && Jump.Mana>=10);
    TArray<uint8> Bytes;
    if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return false;
    auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Round trip"),Q))return false;
    Q->Normalize();
    TestTrue(TEXT("All builds persist"),Q->Hero==Crew::Tern && Q->HeroRanks==P->HeroRanks &&
        Q->HeroChoices==P->HeroChoices && Q->Shards==9);
    // The 1.0 arrays terminate after Cairn. All later slots must begin blank.
    Q->Shards=9;Q->Hero=Crew::Cairn;
    Q->HeroChoices.Init(0,54);Q->HeroChoices[53]=2;
    Q->HeroRanks.Init(0,108);Q->HeroRanks[102]=1;
    Q->HeroPaths.Init(0,18);Q->HeroPaths[17]=1;Q->Level=20;
    Q->Normalize();
    TestTrue(TEXT("1.0 Cairn progress unshifted"),Crew::Rank(Q,0)==1&&Crew::Choice(Q,2)==2&&Q->HeroPaths[17]==1);
    for(const int Id:{Crew::Rill,Crew::Orris}){
        Q->Hero=Id;
        TestTrue(TEXT("new operators start clean"),!Crew::Rank(Q,0)&&!Crew::Choice(Q,2)&&Q->HeroPaths.IsValidIndex(Id)&&!Q->HeroPaths[Id]);
    }
    Q->Hero=77;Q->HeroChoices.Init(2,Crew::ChoiceSlots+1);Q->HeroChoices[0]=77;Q->HeroRanks.Init(77,Crew::RankSlots+3);Q->Shards=3;
    Q->Normalize();
    TestTrue(TEXT("Normalize malformed save"),Q->Hero==Crew::Count-1 && Q->HeroRanks.Num()==Crew::RankSlots &&
        Q->HeroChoices.Num()==Crew::ChoiceSlots && !Q->HeroChoices[0] && Crew::Choice(Q,0)==2 &&
        !Crew::Choice(Q,1) && !Crew::Choice(Q,2) && Crew::Rank(Q,0)<=2);
    return true;
}
#endif
