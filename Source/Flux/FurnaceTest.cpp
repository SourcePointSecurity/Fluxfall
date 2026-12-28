#include "FurnaceRules.h"
#include "Hero.h"
#include "PathRules.h"
#include "Loadout.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFurnacePilotTest,"Flux.Furnace.Pilots",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFurnacePilotTest::RunTest(const FString&)
{
    using namespace FurnaceLogic;
    auto* P=NewObject<UFluxSave>();
    P->Level=46;P->Shards=P->BossKills=9;P->CampaignSeed=757;
    for(int H=0;H<16;++H)
    {
        P->Hero=H;
        for(int N:{0,1,2,3,4,5,2,3,0})Crew::Learn(P,N);
        for(int Row=0;Row<3;++Row)Crew::Select(P,Row*2+(Row+H)%2);
        P->HeroPaths[H]=H%2?13:26;
    }
    P->Presets[0]=FLoadoutRules::Capture(*P,0);
    P->HeroRanks.SetNum(96);P->HeroChoices.SetNum(48);P->HeroPaths.SetNum(16);
    const auto R=P->HeroRanks,C=P->HeroChoices,T=P->HeroPaths;
    TArray<uint8> Data;
    if(!TestTrue(TEXT("Serialize legacy roster in memory"),UGameplayStatics::SaveGameToMemory(P,Data)))return false;
    auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
    if(!TestNotNull(TEXT("Read legacy roster"),Q))return false;
    Q->Normalize();
    if(!TestTrue(TEXT("Extend all three arrays"),Q->Hero==Crew::Vale&&Q->HeroRanks.Num()==Crew::RankSlots&&
        Q->HeroChoices.Num()==Crew::ChoiceSlots&&Q->HeroPaths.Num()==Crew::Count))return false;
    for(int I=0;I<Crew::RankSlots;++I)TestEqual(TEXT("Talent IDs"),Q->HeroRanks[I],I<96?R[I]:0);
    for(int I=0;I<Crew::ChoiceSlots;++I)TestEqual(TEXT("Choice IDs"),Q->HeroChoices[I],I<48?C[I]:0);
    for(int I=0;I<Crew::Count;++I)TestEqual(TEXT("Path IDs"),Q->HeroPaths[I],I<16?T[I]:0);
    for(int H:{Crew::Juno,Crew::Cairn})
    {
        Q->Hero=H;
        TestTrue(TEXT("Own budget and prerequisites"),Crew::Points(Q)==9&&!Crew::Learn(Q,5));
        for(int N:{0,1,2,3,4,5,0,2,5})TestTrue(TEXT("Nine valid points"),Crew::Learn(Q,N));
        TestFalse(TEXT("No extra spend"),Crew::Learn(Q,4));
        for(int N:{0,3,4})TestTrue(TEXT("Three choices"),Crew::Select(Q,N));
        const auto A=Crew::Build(Q);
        Crew::Select(Q,5);
        const auto B=Crew::Build(Q);
        TestTrue(TEXT("Frozen mode and shared utility"),A.Hero==H&&A.Mode==1&&B.Mode==2&&A.Resource==1&&A.Stance==2&&
            A.Cooldown==18&&A.Radius<B.Radius&&A.Hit>B.Hit);
        if(H==Crew::Juno)
        {
            FSpin Edge;Edge.Start();bool Paid=false;
            for(int N=0;N<40;++N)Edge.Power(B,Paid);
            TestTrue(TEXT("All pellets share one release"),Paid&&Edge.Charge==1&&A.Targets==1&&B.Targets==6);
            Edge.Reached(B);
            float TimeLeft=1.64f;
            Edge.Wait(TimeLeft);
            Paid=false;
            TestTrue(TEXT("No extra return stacks"),TimeLeft>0&&Edge.Pass==EPass::Back&&!Edge.Power(B,Paid)&&
                B.DiscDamage(46,99)==B.DiscDamage(46,B.Capacity)&&!B.MortarDamage(46));
        }
        else
        {
            FFracture Fracture;Fracture.Set(A,0);
            bool Paid=false;
            TestTrue(TEXT("Punch on two distinct shots"),Fracture.Hit(1,Paid)>1.23f&&Fracture.Hit(1,Paid)==1&&Fracture.Remaining==1);
            Paid=false;
            TestTrue(TEXT("Expiry is strict"),Fracture.Hit(A.Mark,Paid)==1&&!Paid);
            Fracture.Set(B,0);
            TestTrue(TEXT("Barrage cannot buff shots"),Fracture.Hit(0,Paid)==1&&!Paid&&B.Stun>0&&A.Stun==0);
            FRack Rack;
            Rack.Commit(B,1,false);
            TestFalse(TEXT("Blocked lane holds rounds and backs off"),Rack.Fired!=0||Rack.CanFire(B,1.02f));
        }
        Q->HeroPaths[H]=13;
        SlipPaths::FWindow W;W.Begin(H,13,18,0,0);
        const auto Event=H==Crew::Juno?SlipPaths::EGoal::Spin:SlipPaths::EGoal::Shell;
        TestTrue(TEXT("Opening needs fresh signal"),W.GoalNow()==Event&&W.Signal(H,1,Event,W.Serial-1)==SlipPaths::ESignal::Idle);
        if(H==Crew::Juno)TestTrue(TEXT("Two real triggers"),W.Signal(H,1,Event,W.Serial)==SlipPaths::ESignal::Idle);
        TestTrue(TEXT("One follow-up, no retrigger"),W.Signal(H,1.1f,Event,W.Serial)==SlipPaths::ESignal::Ready&&
            W.Spend(H,1.2f)&&!W.Spend(H,1.3f));
        Q->Presets[H-15]=FLoadoutRules::Capture(*Q,H-15);
    }
    Data.Reset();
    if(!TestTrue(TEXT("Memory-only career round trip"),UGameplayStatics::SaveGameToMemory(Q,Data)))return false;
    auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
    if(!TestNotNull(TEXT("Restore Pilot careers"),Copy))return false;
    Copy->Normalize();
    TestTrue(TEXT("All ranks, choices, paths"),Q->HeroRanks==Copy->HeroRanks&&Q->HeroChoices==Copy->HeroChoices&&Q->HeroPaths==Copy->HeroPaths);
    FString Why;
    for(int I:{0,2,1})
    {
        const auto Slot=Copy->Presets[I];
        TestTrue(TEXT("Legacy and new presets apply"),FLoadoutRules::Commit(*Copy,Slot,Why)&&Copy->Hero==15+I&&
            Copy->Shards==9&&FLoadoutRules::Same(Slot,FLoadoutRules::Capture(*Copy,I)));
    }
    Copy->Level=1;Copy->Shards=Copy->BossKills=0;
    Copy->HeroRanks.Init(2,151);Copy->HeroChoices.Init(2,150);Copy->HeroPaths.Init(26,75);
    Copy->Normalize();Copy->Normalize();
    for(int H:{Crew::Juno,Crew::Cairn})
    {
        Copy->Hero=H;
        TestTrue(TEXT("Malformed ranks and unearned choices repair"),Crew::Rank(Copy,0)==1&&!Crew::Points(Copy)&&
            !Crew::Build(Copy).Mode&&!Copy->HeroPaths[H]);
    }
    return !HasAnyErrors();
}
#endif
